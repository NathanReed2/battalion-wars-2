// Joint: the joint core base class (Joint.cpp). Three bases: Constraint at the start, the NvJoint interface
// after it, and the joint's own table behind an empty first base.
// Methods without a known name are called slot<N> after their table position; the named ones follow the
// NxJoint / NxRevoluteJoint / NxD6Joint wrappers that forward to them.
#ifndef PHYSX_JOINT_H
#define PHYSX_JOINT_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxQuat.h"

struct NxJointLimitPairDesc;   // limits description (setLimits / getLimits)
struct NxMotorDesc;   // motor description
struct NxSpringDesc;   // spring description

class NpJoint;     // the Np joints' common base (NpJoint.h)
class Body;     // the body
class Shape;     // the core shape (Shape.h)
class Scene;             // Scene.h
struct sJointLimitPlane; // Joint.cpp
struct NvJointPrismaticDesc;
struct NvJointCylindricalDesc;
struct NvJointPointOnLineDesc;
struct NvJointPointOnPlaneDesc;
struct NvJointFixedDesc;
struct NvJointRevoluteDesc;
struct NvJointSphereicalDesc;
struct NvJointDistanceDesc;
struct NvJointPulleyDesc;
struct NvJointD6Desc;

// The description the joint constructor and loadFromDesc read (the derived joints' constructors take it
// together with their own description).
struct NvJointDesc {
  NxQuat frameQ[2];          // per body: the joint frame's rotation in world space
  NxVec3 frameP[2];          // per body: the joint frame's origin in world space
  Body* body[2];    // null: the world
  NpJoint* npJoint;    // Joint::setNpJoint's member
  f32 maxForce;              // Joint::setBreakForce's pair
  f32 maxTorque;
  u32 publicFlags;           // to setPublicFlags
  u32 type;                  // getType returns it
};

// a by-value result of six words
struct NvJointLimitPairDesc {
    f32 lowValue;
    f32 lowRestitution;
    f32 lowHardness;
    f32 highValue;
    f32 highRestitution;
    f32 highHardness;
};

// three f32; caches cos(value), the Joint default returns (0, 0, 1)
struct NvJointLimitDesc {
    f32 value;
    f32 restitution;
    f32 hardness;
};

// three f32 read as separate scalars (targetValue subtracted, spring / damper passed to AxisConstraint::implicitSpring)
struct NvSpringDesc {
    f32 spring;
    f32 damper;
    f32 targetValue;
};

// per-component accessor of a vector; the D6 joint's solver reads its drive targets through it
extern "C" f32* __vc__6NxVec3Fi(NxVec3*, int);

// the D6 joint's soft limit description; the constructor stores the zeros the D6 joint's loadFromDesc writes
// into its description
struct NxJointLimitSoftDesc {
    NxJointLimitSoftDesc()
        : value(0.0f), restitution(0.0f), spring(0.0f), damping(0.0f)
    {
    }
    f32 value;
    f32 restitution;
    f32 spring;
    f32 damping;
};

// the D6 joint's soft limit pair: two soft limit descriptions (saveToDesc copies them as word pairs)
struct NxJointLimitSoftPairDesc {
    NxJointLimitSoftDesc low;
    NxJointLimitSoftDesc high;
};

// the D6 joint's drive description (a word, then three floats); the constructor stores the floats
// (0, 0, FLT_MAX), then the word
struct NxJointDriveDesc {
    NxJointDriveDesc()
    {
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

class JointEmptyBase {};   // no data, no virtual: it only moves the joint's own table pointer behind the Constraint and NvJoint bases

// The first base of Joint and of FrictionPatch; slots 2 / 3 are empty inlines.
// Slots 4 / 5 are declared pure.
class Constraint {
public:
    virtual void solve() {}
    virtual void zeroBias() {}
    virtual void notifyMaxForceExceeded(void*, f32) = 0;
    virtual void applyImpulse(NxVec3&, f32, f32) = 0;
};

// A friction patch: the contact points of a shape pair kept from step to step
// (created by NearPhasePairCache::findFrictionPatchForGUID).
class FrictionPatch : public Constraint {
public:
    virtual void notifyMaxForceExceeded(void*, f32) {}
    virtual void applyImpulse(NxVec3&, f32, f32);

  NxVec3 mPoints[2][2];  // the patch's points [point][body] in the bodies' spaces
  NxVec3 mLocalNormal[2];   // the contact normal in each body's space
  NxVec3 mNormal;   // the contact normal in world space
  NxVec3 mFrictionImpulse;  // applyImpulse adds the impulse's linear part scaled by the step; zeroed with the patch
  f32 mNormalImpulse;
  u32 mMaterials;   // the two material indices
  Shape* mpShapes[2];   // the two core shapes
  void* mpPairCache;   // the pair cache that made the patch
  u8 mNumPoints;     // points kept in mPoints
  u8 mFrictionMode;     // processContacts' friction mode for the patch
  u8 mTouchState;     // 2: the patch is not kept to the next step; 1 once processContacts uses it
};

// NvJoint: the joint core interface. The loadFromDesc overloads are empty, one per description type, and the rest
// are pure; every derived joint overrides release and the loadFromDesc overload of its description type.
class NvJoint {
public:
    virtual void loadFromDesc(const NvJointDesc&, const NvJointPrismaticDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointCylindricalDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointPointOnLineDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointPointOnPlaneDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointFixedDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointRevoluteDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointSphereicalDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointDistanceDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointPulleyDesc&) {}
    virtual void loadFromDesc(const NvJointDesc&, const NvJointD6Desc&) {}
    virtual void release() = 0;  // every override deletes the joint through its destructor
    virtual Scene* getScene() = 0;  // setScene's member
    virtual void setNpJoint(int) = 0;
    virtual NpJoint* getNpJoint() = 0;  // the Np joint; the scene's destructor deletes it through its virtual destructor
    virtual NxVec3 getFrameP(unsigned int) = 0;
    virtual NxQuat getFrameQ(unsigned int) = 0;
    virtual void setFrameP(unsigned int, const NxVec3&) = 0;
    virtual void setFrameQ(unsigned int, const NxQuat&) = 0;
    virtual void setFrame(unsigned int, const NxVec3&, const NxQuat&) = 0;
    virtual void getBreakable(f32&, f32&) = 0;
    virtual void setBreakForce(f32, f32) = 0;
    virtual void breakJoint() = 0;
    virtual int getState() = 0;
    virtual void* getBody(int) = 0;
    virtual int getType() = 0;
    virtual void setPublicFlags(u32) = 0;
    virtual int getPublicFlags() = 0;
    virtual void setProjectionMode(int) = 0;
    virtual int getProjectionMode() = 0;
    virtual NvJoint* getNextInScene() = 0;
    virtual void setLimitPoint(NxVec3&, int) = 0;
    virtual bool getLimitPoint(NxVec3&) = 0;
    virtual bool addLimitPlane(const NxVec3&, NxVec3&) = 0;
    virtual void purgeLimitPlanes() = 0;
    virtual void resetLimitPlaneIterator() = 0;
    virtual bool hasMoreLimitPlanes() = 0;
    virtual bool getNextLimitPlane(NxVec3&, f32&) = 0;
    virtual void setMaxDistance(f32) = 0;
    virtual void setMinDistance(f32) = 0;
    virtual void setDistanceFlags(int) = 0;
    virtual f32 getMaxDistance() = 0;
    virtual f32 getMinDistance() = 0;
    virtual int getDistanceFlags() = 0;
    virtual void setPulley(int, NxVec3&) = 0;  // subtracts the stored value
    virtual void setTargetDistance(f32) = 0;
    virtual void setStiffness(f32) = 0;
    virtual void setRatio(f32) = 0;
    virtual NxVec3 getPulley(int) = 0;
    virtual f32 getTargetDistance() = 0;
    virtual f32 getStiffness() = 0;
    virtual f32 getRatio() = 0;
    virtual void setLimits(const NxJointLimitPairDesc&) = 0;
    virtual bool getLimits(NxJointLimitPairDesc&) = 0;
    virtual void setMotor(const NxMotorDesc&) = 0;
    virtual bool getMotor(NxMotorDesc&) = 0;
    virtual void setSpring(NxSpringDesc&) = 0;
    virtual bool getSpring(NxSpringDesc&) = 0;
    virtual void setProjection(f32, f32) = 0;
    virtual void getProjection(f32&, f32&) = 0;
    virtual f32 getAngle() = 0;
    virtual void setSphereTwistLimit(void*) = 0;
    virtual NvJointLimitPairDesc getSphereTwistLimit() = 0;
    virtual void setSwingLimit(NvJointLimitDesc&) = 0;
    virtual NvJointLimitDesc getSwingLimit() = 0;
    virtual void setFlags(int) = 0;
    virtual int getFlags() = 0;
    virtual void setTwistSpring(NvSpringDesc&) = 0;
    virtual void setSwingSpring(NvSpringDesc&) = 0;
    virtual void setJointSpring(NvSpringDesc&) = 0;
    virtual NvSpringDesc getTwistSpring() = 0;
    virtual NvSpringDesc getSwingSpring() = 0;
    virtual NvSpringDesc getJointSpring() = 0;
    virtual void setSwingAxis(NxVec3&) = 0;  // rotates it by the frame axes
    virtual NxVec3 getSwingAxis() = 0;
    virtual void setProjectionDistance(f32) = 0;
    virtual f32 getProjectionDistance() = 0;
    virtual int getLinMotion(int) = 0;
    virtual int getAngMotion(int) = 0;
    virtual NxJointLimitSoftDesc getLinearLimit() = 0;
    virtual NxJointLimitSoftDesc getSwing1Limit() = 0;
    virtual NxJointLimitSoftDesc getSwing2Limit() = 0;
    virtual NxJointLimitSoftPairDesc getTwistLimit() = 0;
    virtual NxJointDriveDesc getLinDrive(int) = 0;
    virtual NxJointDriveDesc getSwingDrive() = 0;
    virtual NxJointDriveDesc getTwistDrive() = 0;
    virtual NxJointDriveDesc getSlerpDrive() = 0;
    virtual void getDrivePQ(NxVec3&, NxQuat&) = 0;  // the D6 joint's drive position and orientation
    virtual void getDriveVel(NxVec3&, NxVec3&) = 0;  // the D6 joint's drive linear and angular velocity
    virtual void getProjectionParams(f32&, f32&) = 0;
    virtual void setDrivePosition(NxVec3&) = 0;  // the solver reads it per axis
    virtual void setDriveOrientation(NxQuat&) = 0;  // the solver negates it if w < 0
    virtual void setDriveLinearVelocity(NxVec3&) = 0;  // the solver reads it per axis
    virtual void setDriveAngularVelocity(NxVec3&) = 0;  // the solver uses it as the vector part of a quaternion
    virtual f32 getGearRatio() = 0;
};

class Joint : public JointEmptyBase, public Constraint, public NvJoint {
public:
    virtual void* getBody(int);
    virtual void visualize();
    virtual NxVec3 getFrameP(unsigned int i);  // mGlobalFrameP[i]
    virtual NxQuat getFrameQ(unsigned int i);
    virtual void setFrameP(unsigned int i, const NxVec3& p);
    virtual void setFrameQ(unsigned int i, const NxQuat& q);
    virtual void setFrame(unsigned int i, const NxVec3& p, const NxQuat& q);
    virtual void loadFromDesc(const NvJointDesc&);  // FixedJoint::loadFromDesc calls it
    virtual void setMaxDistance(f32);
    virtual void setMinDistance(f32);
    virtual void setDistanceFlags(int);
    virtual f32 getMaxDistance();
    virtual f32 getMinDistance();
    virtual int getDistanceFlags();
    virtual void getBreakable(f32&, f32&);
    virtual void setBreakForce(f32, f32);
    virtual void setPulley(int, NxVec3&);
    virtual void setTargetDistance(f32);
    virtual void setStiffness(f32);
    virtual void setRatio(f32);
    virtual NxVec3 getPulley(int);
    virtual f32 getTargetDistance();
    virtual f32 getStiffness();
    virtual f32 getRatio();
    virtual void setLimits(const NxJointLimitPairDesc&);
    virtual bool getLimits(NxJointLimitPairDesc&);
    virtual void setMotor(const NxMotorDesc&);
    virtual bool getMotor(NxMotorDesc&);
    virtual void setSpring(NxSpringDesc&);
    virtual bool getSpring(NxSpringDesc&);
    virtual void setProjection(f32, f32);
    virtual void getProjection(f32&, f32&);
    virtual f32 getAngle();
    virtual void setSphereTwistLimit(void*);
    virtual NvJointLimitPairDesc getSphereTwistLimit();
    virtual void setSwingLimit(NvJointLimitDesc&);
    virtual NvJointLimitDesc getSwingLimit();
    virtual void setTwistSpring(NvSpringDesc&);
    virtual void setSwingSpring(NvSpringDesc&);
    virtual void setJointSpring(NvSpringDesc&);
    virtual NvSpringDesc getTwistSpring();
    virtual NvSpringDesc getSwingSpring();
    virtual NvSpringDesc getJointSpring();
    virtual void setSwingAxis(NxVec3&);
    virtual NxVec3 getSwingAxis();
    virtual void setProjectionDistance(f32);
    virtual f32 getProjectionDistance();
    virtual void setLinMotion(int, void*);
    virtual int getLinMotion(int);
    virtual void setAngMotion(int, void*);
    virtual int getAngMotion(int);
    virtual void setLinearLimit(void*);
    virtual void setSwing1Limit(void*);
    virtual void setSwing2Limit(void*);
    virtual void setTwistLimit(void*);
    virtual NxJointLimitSoftDesc getLinearLimit();
    virtual NxJointLimitSoftDesc getSwing1Limit();
    virtual NxJointLimitSoftDesc getSwing2Limit();
    virtual NxJointLimitSoftPairDesc getTwistLimit();
    virtual void setLinDrive(int, NxJointDriveDesc&);
    virtual NxJointDriveDesc getLinDrive(int);
    virtual void setSwingDrive(NxJointDriveDesc&);
    virtual NxJointDriveDesc getSwingDrive();
    virtual void setTwistDrive(NxJointDriveDesc&);
    virtual NxJointDriveDesc getTwistDrive();
    virtual void setSlerpDrive(NxJointDriveDesc&);
    virtual NxJointDriveDesc getSlerpDrive();
    virtual void setFlags(int);
    virtual int getFlags();
    virtual void setDrivePQ(NxVec3&, NxQuat&);
    virtual void getDrivePQ(NxVec3&, NxQuat&);
    virtual void setDriveVel(NxVec3&, NxVec3&);
    virtual void getDriveVel(NxVec3&, NxVec3&);
    virtual void setProjectionParams(f32, f32);
    virtual void getProjectionParams(f32&, f32&);
    virtual void setDrivePosition(NxVec3&);
    virtual void setDriveOrientation(NxQuat&);
    virtual void setDriveLinearVelocity(NxVec3&);
    virtual void setDriveAngularVelocity(NxVec3&);
    virtual void setGearRatio(f32);
    virtual f32 getGearRatio();
    virtual int getState();
    virtual void setLimitPoint(NxVec3&, int);
    virtual bool getLimitPoint(NxVec3&);
    virtual bool addLimitPlane(const NxVec3&, NxVec3&);
    virtual void purgeLimitPlanes();
    virtual void resetLimitPlaneIterator();
    virtual bool hasMoreLimitPlanes();
    virtual bool getNextLimitPlane(NxVec3&, f32&);
    virtual int getType();
    virtual NvJoint* getNextInScene();
    virtual void notifyMaxForceExceeded(void*, f32);
    Joint(u32 typeMask, const NvJointDesc& desc);
    void setScene(Scene* scene);
    static void operator delete(void* block);  // frees through the SDK allocator; defined inline in Joint.cpp

    virtual ~Joint();  // derived joints have implicit destructors
    virtual void processToAxisConstraints(void*, f32);  // the row container goes on to processLimitsToAxisConstraints
    virtual void processLimitsToAxisConstraints(void*, f32);  // the row container jointAddRow grows
    virtual void projectPose(void*);  // param 1: a body
    virtual void comShiftUpdate();  // the overrides return nothing
    virtual void applyImpulse(NxVec3&, f32, f32);
    virtual void breakJoint();  // state 2, out of the scene's list
    virtual void setPublicFlags(u32);
    virtual int getPublicFlags();
    virtual Scene* getScene();
    virtual void setNpJoint(int);
    virtual NpJoint* getNpJoint();
    virtual void setProjectionMode(int);
    virtual int getProjectionMode();

  u32 mTypeMask;                  // set by the derived constructor
  Body* mBody[2];
  u32 mpNextInScene;                  // next in the scene's list
  NxVec3 mLimitPoint;          // setLimitPoint: in mLimitPointBody's space
  sJointLimitPlane* mLimitPlanes;  // addLimitPlane pushes, purgeLimitPlanes frees
  Body* mLimitPointBody;  // one body, by bit 1 of mFlags
  Body* mLimitPlaneBody;  // the other: the planes are in its space
  u32 mFlags;                  // bit 0 cleared by setScene(0); bit 1 limit point on body 0; bits 3-4 getState; 0x100 public flag
  Scene* mScene;
  Joint* mpNextJointOfBody0;  // next joint of body 0's list
  Joint* mpNextJointOfBody1;  // next joint of body 1's list
  f32 mMaxForce;               // setBreakForce
  f32 mMaxTorque;
  u32 mProjectionMode;
  NpJoint* mNpJoint;     // setNpJoint
  NxVec3 mGlobalFrameP[2];     // NvJointDesc::frameP
  NxQuat mGlobalFrameQ[2];     // NvJointDesc::frameQ
  NxVec3 mFrameAxis0[2];       // column 0 of the frame rotation, in the body's space
  NxVec3 mFrameAxis1[2];       // minus column 1
  NxVec3 mFrameAxis2[2];       // column 2
  NxVec3 mFrameP[2];           // the frame origin in the body's space
  NxQuat mFrameQ[2];           // the frame rotation in the body's space
  u32 mPoseStamp[2];          // the body's pose stamp when last updated; -1 forces an update
  NxVec3 mImpulseAccumulator;  // applyImpulse adds the impulse scaled by the step; processLimitsToAxisConstraints zeroes it
  void* mpRows;   // the row container of processLimitsToAxisConstraints
  u32 mFirstRow;   // jointAddRow: the index of the first record
  u32 mRowCount;   // jointAddRow: a count
  u32 mType;                  // NvJointDesc::type; getType
};

#endif
