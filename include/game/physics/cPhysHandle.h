#ifndef GAME_PHYSICS_CPHYSHANDLE_H
#define GAME_PHYSICS_CPHYSHANDLE_H
// The wrapper layer over the physics engine (strings "Out of physics memory", "OdeMemHeap"):
// description records (setToDefault / isValid), the wrapper objects around the engine's joints, shapes and actors,
// and the factory that creates them. Engine objects are reached through virtual calls.
#include "game/sVector3.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/cDistanceFade.h"
#include "game/sU8Color.h"
#include "game/sU8ColorInit.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/cFreelist.h"
#include "game/cLog.h"
#include "game/cAgeiaBody.h"
#include "game/cAgeiaActorInterface.h"
#include "game/msl_math_calls.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/cJoint.h"
#include "game/sTerrainParticleCells.h"
#include "game/cAnimatedModel.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/sNodeTagQuery.h"
#include "game/physics_calls.h"
#include "game/cPhysicsEngine.h"
#include "game/physics_scene_calls.h"
#include "game/sNewActorDesc.h"
#include "game/cAgeiaEngine.h"
#include "game/sTexture.h"
#include "game/sSprite.h"
#include "game/sprite_unit_calls.h"
#include "game/cProbeHit.h"
#include "game/gx_fifo.h"
#include "revolution/OS.h"
#include "game/cWorldChunk.h"
#include "game/sHeapArena.h"
#include "game/sFreelistSlot.h"
#include "game/cViewer.h"
#include "game/engine_core_calls.h"
#include "game/fastcast.h"
#include "revolution/MTX.h"

#include "game/physics/cEngineInterfaces.h"

// What the joint wrappers read of the two objects they join: the factory and the engine actor
struct sJointEnd {
  u8 pad_00[4];
  cAgeiaScene* mpOwner;
  u8 pad_08[4];
  cEngineActor* mpActor;
};

// Parts of the joint description (layout of PhysX 2 NxJointLimitSoftDesc / NxJointDriveDesc)
struct sJointLimit {
    sJointLimit() {
        value = 0.0f;
        restitution = 0.0f;
        spring = 0.0f;
        damping = 0.0f;
    }
  f32 value;
  f32 restitution;
  f32 spring;
  f32 damping;
};

struct sJointDrive {
    sJointDrive() {
        spring = 0.0f;
        damping = 0.0f;
        forceLimit = 3.402823466e+38f;
        driveType = 0;
    }
  s32 driveType;
  f32 spring;
  f32 damping;
  f32 forceLimit;
};

// Joint description records: setToDefault sets the defaults, isValid checks them.
class NxJointDesc {
public:
  s32 mType;
  cEngineActor* actor[2];
  sVector3 localNormal[2];
  sVector3 localAxis[2];
  sVector3 localAnchor[2];
  f32 maxForce;
  f32 maxTorque;
  s32 userData;
  s32 name;
  s32 jointFlags;

    NxJointDesc(int type) : mType(type) {
        setToDefault();
    }
    virtual ~NxJointDesc() {}
    virtual void setToDefault();
    virtual int isValid() const;

    inline void initDefaults();
    inline int baseValid() const;
};

// per actor: no actor, axis z, normal x, anchor 0
inline void NxJointDesc::initDefaults() {
    for (u32 i = 0; i < 2; i++) {
        actor[i] = 0;
        set3(localAxis[i], 0.0f, 0.0f, 1.0f);
        set3(localNormal[i], 1.0f, 0.0f, 0.0f);
        zero(localAnchor[i]);
    }
    maxForce = 3.402823466e+38f;
    maxTorque = 3.402823466e+38f;
    userData = 0;
    name = 0;
    jointFlags = 2;
}

inline f32 dot3(const sVector3& a, const sVector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// the checks every description shares: both actors usable, a type below 10, orthonormal-enough axes, positive limits
inline int NxJointDesc::baseValid() const {
    if (actor[0] == 0 && actor[1] == 0) {
        return 0;
    }
    if (actor[0] != 0 && actor[0]->isDynamic() == 0) {
        return 0;
    }
    if (actor[1] != 0 && actor[1]->isDynamic() == 0) {
        return 0;
    }
    if (mType >= 10) {
        return 0;
    }
    for (u32 i = 0; i < 2; i++) {
        if (dot3(localAxis[i], localAxis[i]) < 0.9f) {
            return 0;
        }
        if (dot3(localNormal[i], localNormal[i]) < 0.9f) {
            return 0;
        }
        if ((f32)__fabs(dot3(localAxis[i], localNormal[i])) > 0.1f) {
            return 0;
        }
    }
    if (maxForce <= 0.0f) {
        return 0;
    }
    if (maxTorque <= 0.0f) {
        return 0;
    }
    return 1;
}

// setToDefault is the base's
class NxRevoluteJointDesc : public NxJointDesc {
public:
  f32 limitLowValue;
  f32 limitLowRestitution;
  f32 limitLowHardness;
  f32 limitHighValue;
  f32 limitHighRestitution;
  f32 limitHighHardness;
  f32 motorVelTarget;
  f32 motorMaxForce;
  s32 motorFreeSpin;
  f32 springSpring;
  f32 springDamper;
  f32 springTargetValue;
  f32 projectionDistance;
    f32 projectionAngle;
    s32 flags;
    s32 projectionMode;

    NxRevoluteJointDesc() : NxJointDesc(1) {
        limitLowValue = 0.0f;
        limitLowRestitution = 0.0f;
        limitLowHardness = 1.0f;
        limitHighValue = 0.0f;
        limitHighRestitution = 0.0f;
        limitHighHardness = 1.0f;
        motorVelTarget = 3.402823466e+38f;
        motorMaxForce = 0.0f;
        motorFreeSpin = 0;
        springSpring = 0.0f;
        springDamper = 0.0f;
        springTargetValue = 0.0f;
        initDefaults();
        projectionDistance = 1.0f;
        projectionAngle = 0.0872f;
        flags = 0;
        projectionMode = 0;
    }
    virtual ~NxRevoluteJointDesc() {}
    virtual int isValid() const;
};

// Layout of PhysX 2 NxD6JointDesc
class NxD6JointDesc : public NxJointDesc {
public:
  s32 xMotion;
  s32 yMotion;
  s32 zMotion;
  s32 swing1Motion;
  s32 swing2Motion;
  s32 twistMotion;
  sJointLimit linearLimit;
  sJointLimit swing1Limit;
    sJointLimit swing2Limit;
    sJointLimit twistLimitLow;
    sJointLimit twistLimitHigh;
    sJointDrive xDrive;
    sJointDrive yDrive;
    sJointDrive zDrive;
  sJointDrive swingDrive;
  sJointDrive twistDrive;
  sJointDrive slerpDrive;
  f32 drivePositionX;
  f32 drivePositionY;
  f32 drivePositionZ;
  f32 driveOrientationX;
  f32 driveOrientationY;
  f32 driveOrientationZ;
  f32 driveOrientationW;
  f32 driveLinearVelocityX;
  f32 driveLinearVelocityY;
  f32 driveLinearVelocityZ;
  f32 driveAngularVelocityX;
  f32 driveAngularVelocityY;
  f32 driveAngularVelocityZ;
  s32 projectionMode;
  f32 projectionDistance;
  f32 projectionAngle;
  f32 gearRatio;
  u32 flags;

    NxD6JointDesc() : NxJointDesc(9) {
        setToDefault();
    }
    virtual ~NxD6JointDesc() {}
    virtual void setToDefault();
    virtual int isValid() const;
};

// Base of the wrapper objects around the engine's joints; most virtuals are pure here.
class cPhysicsD6Joint {
public:
    cPhysicsD6Joint(cAgeiaScene* owner);
    virtual void release();
    virtual ~cPhysicsD6Joint();
    virtual void createJoint(sJointEnd* a, sJointEnd* b) = 0;
    virtual void setAnchor(const sVector3* v) = 0;
    virtual void setAnchorXYZ(f32 x, f32 y, f32 z) = 0;
    virtual void setSecondaryAxis(const sVector4* v) = 0;
    virtual void setAxis(const sVector4* v) = 0;
    virtual void setParameter(int index, f32 value) = 0;
    virtual void enableMotor() = 0;
    virtual void setChildPosition(const sVector4* v) = 0;
    virtual void setChildPositionXYZ(f32 x, f32 y, f32 z) = 0;
    virtual void setChildVelocity(const sVector4* v) = 0;
    virtual void setChildMatrix(const cMatrix4x4* matrix) = 0;
    virtual cWrapChild* getChild() = 0;
    virtual void applyAxisTorques(f32 a, f32 b) = 0;
    virtual f32 getSecondaryAngle() = 0;
    virtual f32 getSteeringAngle() = 0;
    virtual f32 getRelativeAngularVelocity() = 0;
    static void operator delete(void* object);

  cAgeiaScene* mpOwner;
};

// Wrapper of a joint; mpJoint is the engine's joint, mpSecondaryJoint a second object, mpChild a child
class cAgeiaD6Joint : public cPhysicsD6Joint {
public:
    cAgeiaD6Joint(cAgeiaScene* owner, u8 flag);
    static void* operator new(u32 size);
    static void operator delete(void* object);

    virtual void release();                       // gives the joint back to its scene
    virtual ~cAgeiaD6Joint();
    virtual void createJoint(sJointEnd* a, sJointEnd* b);
    virtual void setAnchor(const sVector3* v);
    virtual void setAnchorXYZ(f32 x, f32 y, f32 z);
    virtual void setSecondaryAxis(const sVector4* v);
    virtual void setAxis(const sVector4* v);
    virtual void setParameter(int index, f32 value);
    virtual void enableMotor();
    virtual void setChildPosition(const sVector4* v);
    virtual void setChildPositionXYZ(f32 x, f32 y, f32 z);
    virtual void setChildVelocity(const sVector4* v);     // the child's setLinearVelocityVec4
    virtual void setChildMatrix(const cMatrix4x4* matrix);   // the child's setOrientationMatrix
    virtual cWrapChild* getChild();
    virtual void applyAxisTorques(f32 a, f32 b);
    virtual f32 getSecondaryAngle();
    virtual f32 getSteeringAngle();
    virtual f32 getRelativeAngularVelocity();

    bool hasJoint() const;

  cEngineJoint* mpJoint;
  cEngineJoint* mpSecondaryJoint;
  cWrapChild* mpChild;
  sVector3 mAnchor;
  f32 mSecondaryAxis[4];
  f32 mAxis[4];
  f32 mLimitLowValue;
  f32 mLimitLowRestitution;
  f32 mLimitLowHardness;
  f32 mLimitHighValue;
  f32 mLimitHighRestitution;
  f32 mLimitHighHardness;
  f32 mMotorVelTarget;
  f32 mMotorMaxForce;
  s32 mMotorFreeSpin;
  f32 mSteerLimitLowValue;
  f32 mSteerLimitLowRestitution;
  f32 mSteerLimitLowHardness;
  f32 mSteerLimitHighValue;
  f32 mSteerLimitHighRestitution;
  f32 mSteerLimitHighHardness;
  f32 mTwistDriveVelocity;
  f32 mTwistDriveForceLimit;
  s32 mTwistDriveType;
  f32 mMotorForceOverride;
  u8 mLimitsSet;
  u8 mMotorSet;
  u8 mSteerLimitsSet;
  u8 mTwistDriveSet;
  u8 mSteering;
  u8 mbSecondaryMotorOff;
  u8 pad_92[6];
};

// Base of the wrappers around the engine's actors; most virtuals are pure here
class cPhysicsRevoluteJoint {
public:
    cPhysicsRevoluteJoint(cAgeiaScene* owner);
    virtual void release();
    virtual ~cPhysicsRevoluteJoint();
    virtual void createJoint(sJointEnd* a, sJointEnd* b) = 0;
    virtual void setAnchor(const sVector4* v) = 0;
    virtual void setAnchorXYZ(f32 x, f32 y, f32 z) = 0;
    virtual void setAxis(const sVector4* v) = 0;
    virtual f32 getAngle() = 0;
    virtual void setParameter(int index, f32 value) = 0;
    virtual void enableMotor() = 0;
    static void operator delete(void* object);

  cAgeiaScene* mpOwner;
};

class cAgeiaRevoluteJoint : public cPhysicsRevoluteJoint {
public:
    cAgeiaRevoluteJoint(cAgeiaScene* owner);
    static void* operator new(u32 size);
    static void operator delete(void* object);

    virtual void release();
    virtual ~cAgeiaRevoluteJoint();
    virtual void createJoint(sJointEnd* a, sJointEnd* b);
    virtual void setAnchor(const sVector4* v);
    virtual void setAnchorXYZ(f32 x, f32 y, f32 z);
    virtual void setAxis(const sVector4* v);
    virtual f32 getAngle();
    virtual void setParameter(int index, f32 value);
    virtual void enableMotor();

  cEngineJoint* mpJoint;
  sVector3 mAnchor;
  sVector3 mAxis;
  f32 mLimitLowValue;
  f32 mLimitLowRestitution;
  f32 mLimitLowHardness;
  f32 mLimitHighValue;
  f32 mLimitHighRestitution;
  f32 mLimitHighHardness;
  f32 mMotorVelTarget;
  f32 mMotorMaxForce;
  s32 mMotorFreeSpin;
  u8 mMotorSet;
  u8 mLimitsSet;
};

#include "game/physics/cAgeiaShapeDescs.h"

#include "game/cPhysicsHeightTile.h"

// One sample of the 4x4 grid in the height field's storage: the height in 1/20 units and two material numbers
struct sHeightSample {
    s16 mHeight : 16;
    u8 mMaterialA : 7;
    u8 mFlagA : 1;
    u8 mMaterialB : 7;
    u8 mFlagB : 1;
};

// What the engine takes to make the world
struct sWorldDesc {
    sWorldDesc() {
        mGravity.x = mGravity.y = mGravity.z = 0.0f;
        mUserNotify = 0;
        mUserTriggerReport = 0;
        mUserContactReport = 0;
        mMaxTimestep = 0.016666668f;
        mMaxIter = 8;
        mTimeStepMethod = 0;
        mMaxBounds = 0;
        mLimits = 0;
        mSimType = 0;
        mHwSceneType = 0;
        mPipelineSpec = 1;
        mGroundPlane = 0;
        mBoundsPlanes = 0;
        mUserData = 0;
        mInternalThreadCount = 0;
        mBackgroundThreadCount = 0;
        mCustomScheduler = 0;
        mThreadMask = 0x55555554;
        mBackgroundThreadMask = 0x55555554;
        mSceneFlags = 0;
    }

  sVector3 mGravity;
  s32 mUserNotify;
  s32 mUserTriggerReport;
  s32 mUserContactReport;
  f32 mMaxTimestep;
  s32 mMaxIter;
  s32 mTimeStepMethod;
  s32 mMaxBounds;
  s32 mLimits;
  s32 mSimType;
  s32 mHwSceneType;
  s32 mPipelineSpec;
  u8 mGroundPlane;
  u8 mBoundsPlanes;
  s32 mSceneFlags;
  s32 mInternalThreadCount;
  s32 mBackgroundThreadCount;
  s32 mCustomScheduler;
  u32 mThreadMask;
  u32 mBackgroundThreadMask;
  s32 mUserData;
};

// What the engine takes to make a height field: a 4 x 4 grid of samples. The SDK's NxHeightFieldDesc (rows,
// columns, format, stride, samples, vertical extent, convex edge threshold, flags) with its constructor.
struct sHeightFieldDesc {
    sHeightFieldDesc() { setToDefault(); }
    void setToDefault() {
        mColumns = 0;
        mRows = 0;
        mFormat = 1;
        mStride = 0;
        mpSamples = 0;
        mVerticalExtent = 0.0f;
        mConvexEdgeThreshold = 0.0f;
        mFlags = 1;
    }
  s32 mRows;
  s32 mColumns;
  s32 mFormat;
  s32 mStride;
  const sHeightSample* mpSamples;
  f32 mVerticalExtent;
  f32 mConvexEdgeThreshold;
  s32 mFlags;
};

class cAgeiaHeightTile : public cPhysicsHeightTile {
public:
    cAgeiaHeightTile();
    static void* operator new(u32 size);
    static void operator delete(void* object);

    virtual void release();
    virtual ~cAgeiaHeightTile();
    virtual void setOwner(int arg);
    virtual void reset();
    virtual int buildFromWorld(cWorld* world, f32* position);
    virtual int buildFlatForBox(const f32* matrix, const f32* box);

    cEngineLinkA* mpActor;
    cEngineShape* mpShape;       // the actor's first shape
    cEngineHeightField* mpHeightField;
    sHeightSample mSamples[16];
};

class NxHeightFieldShapeDesc : public NxShapeDesc {
public:
    NxHeightFieldShapeDesc() : NxShapeDesc(7) {
        setToDefault();
    }
    inline virtual ~NxHeightFieldShapeDesc();
    virtual void setToDefault();
    virtual bool isValid() const;

  cEngineHeightField* heightField;
  f32 heightScale;
  f32 rowScale;
  f32 columnScale;
  u16 materialIndexHighBits;
  u16 holeMaterial;
  s32 meshFlags;
};

extern "C" {
void heightGridPoolInit(struct sHeightTilePool* self, class cPhysicsStepper*, u8 flag);
}

#include "game/cAgeiaScene.h"
#include "game/sHeightTilePool.h"

extern "C" {
void bodyTrackerClearVectors(struct sBodyTracker* self);
void bodyTrackerStep(struct sBodyTracker* self, f32 value);
void physHandleReleaseContainers(class cPhysHandle* self);
}

struct sPhysSet;

// The physics description
struct sPhysDesc {
  u8 pad_00[4];
  f32 mMass[3];                    // one per slot container
  sVector4 mPosition;
  sVector4 mSize;
  f32 mFriction;
  u8 pad_34[8];
  f32 mGroundFriction;
  s32 mTeam;
  s32 mRevision;
  s32 mUseExtents;
  f32 mForceScale;
  s32 mSolverIterationCount;
};

// The vehicle description (cVehiclePhysHandle)
struct sVehiclePhysDesc {
  u8 pad_00[4];
  f32 mMass[3];
  f32 mWheelMass;                      // scaled by the push scale for the body
  u8 mHasSteering;                 // 1 gives the first two items steering
  u8 pad_15[3];
  f32 mSuspensionSpring;                      // handed to the joint with the other spring values
  f32 mSuspensionDamping;
  f32 mSuspensionTravel;
  f32 mSuspensionRestitution;
  f32 mWheelYOffset;
  u8 pad_2C[4];
  sVector4 mPosition;
  sVector4 mSize;
  f32 mFriction;
  f32 mLongSlip;
  f32 mLatSlip;
  f32 mPushScale;
  f32 mRammingResistance;
  s32 mTeam;
  s32 mRevision;
  s32 mUseExtents;                 // size the containers by the computed extents
  s32 mMaterialIndex;                      // the material index of the shape (-1 for none)
  s32 mSolverIterationCount;                      // handed to the bodies and the items
  f32 mLateralDamping;
};

// Arguments of cAgeiaContactReport::onContactNotify: the two actors and a stream of contact groups
struct sStreamArgs {
  cAgeiaActorInterface* mpActorA;
  cAgeiaActorInterface* mpActorB;
  const u32* mpStream;
};

// Class of the object made by cAgeiaScene's factory
class cAgeiaContactReport {
public:
    static void* operator new(u32 size);

    virtual void onContactNotify(sStreamArgs* args);
};

struct sShapeRef;
class cEngineHit;
typedef void (*tPushFunc)(s32 a, s32 b, sVector4* push);

// Object of the pool of 200
class cPhysPushItem {
public:
    cPhysPushItem();
    static void* operator new(u32 size);

    virtual void release();
    virtual void startCapsule(f32 a, f32 b, f32 c, cEngineHit* world, int arg, u32 flags);
    virtual void startSphere(f32 a, f32 b, cEngineHit* world, int arg, u32 flags);
    virtual void startBox(f32 a, cEngineHit* world, const f32* position, int arg, u32 flags);
    virtual void reset();

    void setPushCallback(tPushFunc func, s32 b, s32 c);
    void forwardToChild(const u8* colour);

  s32 mPoolIndex;
  s32 mKey;
  f32 mStartTime;
  cWrapChild* mpShape;
  cEngineBody* mpBody;
  f32 mMass;
  s32 mRefKind;
  void* mpRefItem;                    // the object itself
  f32 mContactTime;
  tPushFunc mpPushFunc;                // calls it with the next two values and a push vector
  s32 mPushArgA;
  s32 mPushArgB;
  sShapeRef* mpContactRef;
  f32 mPushScale;
  s32 pad_3C;
  sBodyTracker mTracker;
  s32 mOwner;
  s32 pad_6C;
};

// The pool of 200 cPhysPushItem
struct sPhysObjectPool {
  cPhysPushItem* mItems[200];
  s32 mActiveCount;
};

#include "game/cShapePoseEntry.h"

#include "game/sPhysShapeGroup.h"

// A wheel of a vehicle handle: its body, shape and joint.
struct sWheelJointBounds;
struct sTrackCommand;
struct sMatrix;
class cPhysWheel {
public:
    cPhysWheel();
    virtual ~cPhysWheel();
    static void* operator new(u32 size);
    static void operator delete(void* block);

    virtual void initFromBounds(int id, sWheelJointBounds* bounds);                      // the joint's id, radius and offset
    virtual int build(cEngineHit* world, cEngineBody* other, const sVehiclePhysDesc* desc, f32 x, f32 y, f32 z,
                      int count, int side, int steering);                           // body, shape and joint
    virtual void release();
    virtual void attachRecord(f32 value);
    virtual void addToSideSum(int which, f32* sumA, f32* sumB);
    virtual f32 getSideAmount();                                                    // what addToSideSum added
    virtual void steerAndDrive(const sTrackCommand* command, int side, int steering, int count, f32 length,
                               f32 width);
    virtual int enable();
    virtual void disable();
    virtual void setMatrix(const cMatrix4x4* matrix);
    virtual void setVelocity(const sVector4* v);
    virtual void setPositionFromMatrix(const cMatrix4x4* matrix);
    virtual void setPositionFromMatrixOffset(const cMatrix4x4* matrix, f32 x, f32 y, f32 z);
    virtual int hasId(u32 id);
    virtual cEngineBody* getBodyById(u32 id);
    virtual void drawShape(const u8* colour);
    virtual void setOwner(cPhysHandle* owner);
    virtual int writeMatrixForId(void*, const sMatrix* parent, u32 id, sMatrix* out, int) const;
    virtual sVector4* getOffset();
    virtual void setContact(u8 contact) { mbContact = contact; }
    inline virtual int hasContact();                                                // defined in cPhysWheel.cpp
    virtual void forwardToBodies(int value);                                        // the bodies' setSolverIterationCount
    virtual cPhysHandle* getOwner() { return mpOwner; }

  cEngineBody* mpBody;
  cWrapChild* mpWrap;
  cAgeiaD6Joint* mpGauge;
  f32 mRadius;                      // the radius (half the box's height)
  f32 mSideAmount;
  sVector4 mOffset;
  s32 mJointId;                      // the joint id
  cPhysHandle* mpOwner;
  sShapeUserData mRec;
  u8 mbContact;                    // set in water and on contact, cleared each step
  u8 pad_51[7];
};

// The body object of a slot container
class cEngineBody;

extern "C" {
}

// Allocation state of the physics allocator
class cEngineAllocator {
public:
    virtual void s0();
    virtual void* alloc(u32 size);
    virtual void release(void* block, int zero);
};

// the buffer and the heap in it (destroyed by sAllocState's member destruction)
struct sAllocHeap {
    sAllocHeap() : mpBuffer(0) {}
  void* mpBuffer;
  cFxMemoryHeapDougLea mAllocator;
};

struct sAllocState {
    sAllocState(u32 size);
    ~sAllocState();
    static void* operator new(u32 size);
    static void operator delete(void* block);
    void* alloc(u32 size) { return mHeap.mAllocator.alloc(size); }
    void* realloc(void* block, u32 size) { return mHeap.mAllocator.realloc(block, 0, size); }

  s32 mStatus;
  s32 mCount;
  s32 mTotal;
  s32 mbOwnsHeap;
  sAllocHeap mHeap;
};

// ---- scene and linking records

class cPhysicsObject;
class cSurfaceVehiclePhysics;
struct sActorDescRec {
  s32 mKind;
  u8 pad_04[0x4C];
  f32 mFriction;
  f32 mLongSlip;
  f32 mLatSlip;
};
struct sMatrix;
struct sPose;
struct sActorDesc;

extern "C" {
void physAllocatorCreate(u32 size);
void physAllocatorDestroy();
void physAllocatorPrepare();
void physicsEngineDestroy();
}
struct sPhysicsSceneDesc;
extern "C" void physicsEngineCreate(const sPhysicsSceneDesc* desc);

// the engine wrapper's pool of pushable items
static inline sPhysObjectPool* poolOf(cAgeiaEngine* engine) {
    return (sPhysObjectPool*)engine->mpObjectPool;
}

// A node of the scene's linking lists: a key, a stamp and the best partner so far
struct sLinkNode {
  s32 mKey;
  u8 pad_04[4];
  f32 mStamp;
  u8 pad_0C[0xC];
  sLinkNode* mpBest;
};

inline sPhysicsScene* getScene() {
    return (sPhysicsScene*)gPhysicsScene;
}

// The record the scene fills and consumes
struct sShapeRef {
  s32 mKind;                       // 1 to 6
  cPhysWheel* mpItem;
};

struct sContactPair {
  u8 mFlags[5];
  u8 pad_05[3];
  sShapeRef* mpFirst;
  sShapeRef* mpSecond;
  cPhysWheel* mpItem;
  cPhysHandle* mpC;
  cPhysHandle* mpD;
};

// the first int argument of the shape makers
enum eShapeMode { kShapeMode0 = 0, kShapeMode4 = 4 };

class cEngineHit {
public:
    virtual cEngineBody* createBody(int kind);               // makes a body of the kind
    virtual void s1();
    virtual cEngineMotor* createRevoluteJoint();                                  // makes a motor
    virtual void s3();
    virtual cAgeiaD6Joint* createD6Joint(int flag);                          // makes a joint (the gauge of an item)
    virtual void s5();
    // the shape makers take the floats first
    virtual cWrapChild* createBoxShape(f32 x, f32 y, f32 z, int a, int b);   // makes a shape
    virtual cWrapChild* createSphereShape(f32 x, int a, int b);
    virtual cWrapChild* createCapsuleShape(f32 x, f32 y, int a, int b);
  s32 mKind;
};

extern u8 kColourByteGreen[4];                      // green (0, 255, 0, 255), set up in engineConstants
extern cLog* gActiveLog;              // the active log

extern sU8ColorInit kColourByteRed;               // red (255, 0, 0, 255), set up in engineConstants
extern const f32 kHeightSampleSpacingPair[2];
extern "C" {
int physAddMaterial(struct cAgeiaScene* self, const f32* v, f32 value);
void physLinkNodePair(sLinkNode* a, sLinkNode* b);
void physKeepContact(cPhysHandle* self, cPhysHandle* other, sVector4* normal, int type);
int physBuildContainersFromDesc(cPhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sPhysDesc* desc);
int physContainerBuildEngineObjects(sPhysShapeGroup* self, cEngineHit* world, const sVector3* size, const sVector3* position, int a);
int physBuildVehicleContainersFromDesc(cVehiclePhysHandle* self, f32 x, f32 y, f32 z, cEngineHit* world, const sVehiclePhysDesc* desc);
int physIsInWater(cPhysHandle* self);
void vec3ScaleToLength(sVector3* v, f32 length);
void physClassifyShapePair(sShapeRef*, sShapeRef*, cPhysHandle*, cPhysHandle*, sContactPair*);
void physGiveContactVector(sContactPair*, sVector4);
void physCacheHeightCellsAroundBody(cPhysHandle* self, cWorld* world, u32 stamp);
int heightGridPoolFindForMatrix(sHeightTilePool* pool, u32 stamp, const f32* matrix, const f32* box);
int heightGridPoolFindForCell(sHeightTilePool* pool, int x, int z, cWorld* world, u32 stamp);
void heightGridSetCell(cPhysicsHeightTile* self, int a, int b, int c);
void heightGridSetMatrix(cPhysicsHeightTile* self, const f32* matrix, u32 stamp);
f32 heightGridGetHeight(cPhysicsHeightTile* self, int row, int column);
int heightGridGetMaterial(cPhysicsHeightTile* self, int row, int column);
}

#include "game/cWorld.h"

extern sVector4 gZeroVector4;

struct sWheelJointBox {
  u8 pad_00[0x24];
  f32 mMinY;
  u8 pad_28[0xC];
  f32 mMaxY;
};
struct sWheelJointBounds {
  u8 pad_00[0x10];
  sWheelJointBox* mpBox;
  u8 pad_14[0x54];
  sVector4 mWheelOffset;
};

extern "C" {
void heightGridDrawLines(cPhysicsHeightTile* item, const u8* colour, int flag);
int heightGridPoolEnsureCells(sHeightTilePool* pool, const f32* box, cWorld* world, u32 stamp);
f32 physGetMassScale(cPhysHandle* self);
void physCallDrawHook(f32* matrix, f32 radius, const u8* colour);
sPose* physCopyBodyCPose(const cPhysHandle* self, sPose* out);
sPose* physGetBodyBPose(const cPhysHandle* handle, sPose* out);
}

// ---- module loader, terrain particles

#include "game/net/cRsoLoader.h"
#include "game/gamefile_calls.h"

struct sTexture;
struct sSpriteBasetype;
class cVirt1 {
public:
    virtual void s0();
    virtual void getClassName();
    virtual void s2();
    virtual void s3();
    virtual void setParams();
};
extern void* __vt__21sTerrainParticleCells[];                    // vtable of the terrain particle generator data

// The parameter block of a terrain particle generator (after the generator's vptr): floats copied as floats,
// arrays as words
struct sTerrainGenParams {
  f32 mfSizeX;                      // base width of a particle
  f32 mfSizeY;                      // base height
  f32 mfSizeVariationX;                      // random range of the width
  f32 mfSizeVariationY;                      // random range of the height
  f32 mfPosVariation;                      // random range of the position
  f32 mfSlopeAngleRangeBegin;                      // first cone angle in degrees
  f32 mfSlopeAngleRangeEnd;                      // second cone angle in degrees
  f32 mfSlopeCosMin;                      // the smaller cosine of the two angles
  f32 mfSlopeCosMax;                      // the larger one: a surface needs a normal y between them
  f32 mfDensity;                      // probability of a particle
  sTexture* mpTerrainTexture;
  sTexture* mpTexture;
  sSprite* mpSprite;               // made from mpTexture
  s32 meMaterialAlphaMode;
  s32 meTextureFrameFormat;                      // 1: weighted choice of the variant, 2: random
  f32 mWeights[4];
  f32 mfTextureFrameWeightTotal;                      // their sum
  f32 mfTextureFrameSkewSize2X2[4];                   // random range of the lean, by variant
  f32 mfTextureFrameSizeVariation2X2[4];
  u32 miBlendOverlapRange;                      // width of the band of the colour value where both terrains mix
  f32 mfBlendSizeScaleMin;                      // smallest scale of the colour value
  s32 miFlags;                      // flags: 1 not under water, 2 scale by the colour, 4 mirror, 8 and 16 sizes
  f32 mfAspectX;                      // aspect of the texture
  f32 mfAspectY;
  s32 meAnimationType;                      // animation mode
  f32 mfAnimationStrength;                      // animation speed
};

class cTerrainObj {
public:
    virtual int getTypeTag();                        // the type tag ('TPAR' for a terrain particle generator)
    virtual void getClassName();
    virtual void onTextureReleased();
  sTerrainGenParams mParams;
};

// A particle of a cell: position in 1/16 units from the cell's corner (w = 16: 1.0), sizes in 1/16 units
struct sTerrainParticle {
  s16 mX;
  s16 mY;
  s16 mZ;
  u16 mW;
  u8 mSizeX;
  u8 mSizeY;                       // height
  u8 mVariant : 5;
  u8 mUnused : 2;
  u8 mWet : 1;
  s8 mLean;                        // sideways lean of the top, along the camera's right, in 1/16 units
  u32 mColour;                     // r, g, b, then the alpha byte
};

// The range of a cell's particles that one generator made
struct sParticleGroup {
  s32 mFirst;
  s32 mCount;
  s32 mDry;                        // of them, above the water level
  s32 mWet;
  cTerrainObj* mpGenerator;
};

// The scratch values read from the locked cache: the camera's right, up and view rows and the table of 400 phases
struct sParticleDrawCache {
  f32 mRight[4];
  f32 mUp[4];
  f32 mView[4];
  u8 pad_030[0x120];
  f32 mPhase[400];
};

#include "revolution/GX.h"

// one vertex of the particle quads: position, colour, texture coordinate index
static inline void writeVertex(f32 x, f32 y, f32 z, u32 colour, u16 uv) {
    gGxFifo.f = x;
    gGxFifo.f = y;
    gGxFifo.f = z;
    gGxFifo.ui = colour;
    gGxFifo.us = uv;
}

// A cell's particle holder (freelist "TerrainParticlePatch")
struct sParticleCell {
  sParticleGroup mGroups[2];
  sTerrainParticle mParticles[400];
  f32 mPos[2];
  sVector4 mBoundsMin;
  sVector4 mBoundsMax;
  s32 mRandomSeed;
  u32 mActive : 1;
  u32 mWet : 1;                  // a particle lies under water
  u32 mRest : 30;
};

// The grid of 4x4 cells
class cTerrainParticleGrid {
public:
  f32 mX;
  f32 mY;
  sParticleCell* mCells[4][4];
};

#include "game/cTerrainParticleAnimation.h"
#include "revolution/IPC.h"
#include "game/gtypes.h"
#include "game/cSkydome.h"
#include "game/cCompoundFileLoader.h"
class cWorldChunk;
class cTerrainPatch;
class sAnimChannel;
class cAnimBlend;
struct sAnimState;
class cFrustum;
class cMatrix4x4;
class cJoint;
class cModelInstance;
struct sLight;
class cAnimatedModel;
class cNodeHierarchy;

class cPhysHandle;
struct sVector4;

struct sSymbolEntry {
  const char* mpName;
  void** mpDest;
};

struct sRsoFile {
  u8 pad_00[0x1C];
  u32 mBssSize;
};

extern u8 gFreelistSlots[];                       // table of freelist records
extern u32 gCurrentMemoryFrame;
extern f32 gParticleSineTable[512];
extern f32 gParticleSineSumBuffer[400];
// GX_VA_TEX0's array in the particle pass: 3 layouts of 32 quads; a particle's layout comes from its params, its quad is its variant
extern sVec2 particleTexCoords[3][32][4];
extern sVector4 gParticleViewPlane;
extern sVector4 gParticleFadePlane;
extern sVector4 gAxisW;
extern cTerrainParticleAnimation gTerrainParticleAnimation;
extern u16 gSpriteFlagMask;                         // the mask of the sprite flags

struct sTerrainOwner {
  u8 pad_00[0x74];
  cTerrainObj* mpOwner;
};

struct sRecord108 {
  u8 pad_00[4];
  struct sTerrainOwner* mpA;
  u8 pad_08[8];
  struct sTerrainOwner* mpB;
};
struct sRecordTop {
  u8 pad_000[0x108];
  sRecord108* mpSprite;
};

extern "C" {
void slistUnlinkAll(void* object, int flag);
void bucketSetQueuePair(void* a, void* b, void* c, u32 d);
void particleCellDrawGroup(sParticleCell* cell, int group, int wet);
u8* particleCellWriteRecords(sParticleCell* self, void* a, u8* buffer, int kind);
void textureSetOwner(sTexture* object, void* argument);
f32 mathSine(f32 x);
int particleCellPopulate(sParticleCell* cell, f32* pos);
void particleParamsSetLeadingDefaults(sVector4* v);
sParticleParams* particleParamsSetDefaults(sParticleParams* params);
void particleParamsFillSineSumBuffer(cTerrainParticleAnimation* object, f32* buffer, u32 count);
void particleParamsAdvancePositions(cTerrainParticleAnimation* object);
void sineTableFill();
void particleGridDeactivateAll(void* object);
void particleGridDeactivateMatchingCells(cTerrainParticleGrid* self, void* filter);
void particleGridDelete(void* object);
sParticleCell* particleCellInit(sParticleCell* cell);
void* particleCellAlloc(u32 size);
void particleCellFree(void* object);
void particleTexCoordsInit();
void gxSetVtxDescCached(int, int, int, int, int, int);
void gxResetMaterialColor();
int tevExchangeColourScale(int);
void particleObjectLoadViewAndStart(u8* self);
void particleClearActiveFlag(u8*);
void particlePassGlobalParams(void* a);
void particleGlobalsClear();
void particleTablesInit();
void* gameFileLoadAligned(const char* path, int heap, int kind);
void* dllModuleInit(void*, void*, void*, void*, void*, const char*);
int dllModuleCheckImports(const void* module, int flag);
void dllModuleRunStart(void* module);
void* dllModuleAlloc(u32 size);
void dllModuleCreateFreelist(u32 count);
void* dllModuleFindExport(void* module, const char* name, int flag);
sParticleCell* particleCellDestroy(sParticleCell* cell, int flag);
int particleCellHasGenerator(sParticleCell* cell, void* filter);
void particleCellDeactivate(sParticleCell* cell);
void particleGridDeactivateCallback(void* item, void* filter);
sParticleCell* particleCellInit(sParticleCell* cell);
// include/revolution/rso.h declares these (BOOL = int there; the header cannot be included from game code)
struct RSOObjectHeader;
int RSOListInit(void*);
int RSOLinkList(void*, void*);
int RSOIsImportSymbolResolvedAll(const RSOObjectHeader*);
int RSOGetJumpCodeSize(const RSOObjectHeader*);
void RSOMakeJumpCode(const RSOObjectHeader*, void*);
void* RSOFindExportSymbolAddr(const RSOObjectHeader*, const char*);
int RSOLinkJump(RSOObjectHeader*, const RSOObjectHeader*, void*);
char* strncpy(char*, const char*, u32);
void* memcpy(void*, const void*, u32);
}
extern s32 gFogMode;                        // fog mode last set
extern cViewer* gCurrentView;              // the current view

extern "C" {
sVector4* physGetTrackerVelocity(cPhysHandle* self);  // (cPhysHandle)
}
#endif
