// The physics handles: the base and the plain and vehicle handles the scene holds
// in its member arrays.
#ifndef GAME_CPHYSHANDLE_H
#define GAME_CPHYSHANDLE_H

#include "game/gtypes.h"
#include "game/sVector3.h"
#include "game/sVector4.h"
#include "game/cPhysicsHeightTile.h"
#include "game/sPhysShapeGroup.h"

class cEngineBody;
class cEngineMotor;
class cPhysWheel;
class cEngineHit;
class cAnimatedModel;
class cMatrix4x4;

// A body and two vectors, kept by cPhysPushItem and the handles
struct sBodyTracker {
    sBodyTracker();

  cEngineBody* mpBody;
  s32 pad_04;
  sVector4 mVecA;
  sVector4 mVecB;
};

class cPhysHandle;

// One contact of the handle's contact list; mType 4 and 5 are contacts with another vehicle
struct sHandleContact {
  cPhysHandle* mpOther;
  s32 pad_04;
  sVector4 mNormal;
  s32 mType;
  s32 pad_1C;
};

// Parts of a physics handle: sizes and positions of the (up to 8) shapes of one slot container
struct sPhysPart {
  sVector3 mSize[8];
  sVector3 mPosition[8];
};

// The three slot containers of a handle and their counts.
struct sPhysContainers {
    sPhysContainers() : mCountA(0), mCountB(0), mCountC(0) {}
    ~sPhysContainers() {}

  s32 mCountA;
  s32 mCountB;
  s32 mCountC;
  s32 pad_00C;
  sPhysShapeGroup mA;
  s32 pad_33C;
  sPhysShapeGroup mB;
  s32 pad_66C;
  sPhysShapeGroup mC;
  s32 pad_99C;
};

// The containers and two motors of a physics handle
struct sPhysSet : public sPhysContainers {
    sPhysSet() : mpMotorB(0), mpMotorC(0) {}
    ~sPhysSet() {}

  cEngineMotor* mpMotorB;
  cEngineMotor* mpMotorC;
};

// The physics handle: the base of the plain and vehicle handles. The vehicle controllers
// (cSurfaceVehiclePhysics.h) hold one as mpHandle.
class cPhysHandle {
public:
    cPhysHandle();
    ~cPhysHandle() {}

    virtual int isPlain() = 0;                                                      // 1 for the plain handle
    virtual void setPoseFromMatrix(const cMatrix4x4* matrix, f32 angleB, f32 angleC) = 0;
    virtual u32 readContainersFromModel(cAnimatedModel* model) = 0;                 // the boxes from the model
    virtual u8 enable() = 0;
    virtual void disable() = 0;
    virtual void release() = 0;                                                     // lets go of the bodies
    virtual void updateBodyState() = 0;
    virtual void doNothing(int);                                                    // empty in every class
    virtual void applyFireImpulse(f32 strength);                                    // back along the pose's z row
    virtual void applyLocalTorque(sVector4* torque);                                // body A's addLocalTorque
    virtual void applyTorque(sVector4* torque);                                     // body A's addTorque
    virtual void applyForceAtPoint(const sVector4* position, const sVector4* direction, f32 strength);
    virtual void applyForce(const sVector4* force, f32 strength);                   // body A's addForce
    virtual void setVelocity(const sVector4* v);

    // the controllers' accessors
    void setInWater(u8 value);
    f32 getMass();
    u8 getByte3A8();
    u8 getByte3A9();
    int getContactCount();
    void clearContacts();
    sHandleContact* getContacts();
    f32 getFloat430();
    f32 getFloat434();
    unsigned int getTeam();
    int hasTurret();
    int hasBarrel();
    sVector4* getVec120();

  f32 mVelocityBlend;                     // set by the vehicle step, counts down by 0.1
  sBodyTracker mTracker;          // follows the body of container A
  sShapeUserData mRecs[2];
  u8 mEnabled;
  u8 mValid;
  u8 mbContainersRead;
  u8 pad_073[5];
  f32 mMatrix[16];
  u8 mInWater;                    // set by the controller near the water level
  u8 pad_0B9[3];
    f32 mMass;                       // the three bodies' masses times the engine's mass scale
  sVector4 mPosition;
  f32 mSizeX;
  f32 mSizeY;
  f32 mSizeZ;
    f32 mSizeW;
  f32 mMaxAngularVelocity;
  f32 mLinearDamping;                     // copies of the description's values
  f32 mAngularDamping;
    u8 pad_0EC[4];
  sVector4 mBodyPosition;
  sVector4 mLinearVelocity;
  sVector4 mRotationAngles;               // the actor's rotation angles (w = 1)
  sVector4 mAngularVelocity;
  sVector4 mBodyForce;
  sVector4 mBodyTorque;
  sPhysSet* mpSet;
  sPhysPart mParts[3];             // one per slot container
  u8 pad_394[4];
  sVector3 mExtents;
  f32 mExtentScale;                    // 1.0 from the constructor
  u8 mbTerrainContact;
  u8 mbObjectContact;
    u8 pad_3AA[2];
    s32 mContactCount;
  sHandleContact mContacts[4];
  f32 mPushScale;                    // scales the push by it
  f32 mPushResistance;
  s32 mTeam;                       // the controllers compare it with the unit's getTeam
  void* mpHeightTilePool;
  f32 mForceScale;
  f32 mLateralDamping;                    // the sideways part of the push taken out
  cEngineHit* mpStepper;
  s32 mCollisionGroup;
  bool mbCacheHeightCells;                   // the constructor clears it; the water controller sets it
};

// The plain handle: fifty in the scene (physicsSceneAddPlainHandle)
class cPlainPhysHandle : public cPhysHandle {
public:
    cPlainPhysHandle();
    ~cPlainPhysHandle();
    static void operator delete(void* object);

    virtual int isPlain();
    virtual void setPoseFromMatrix(const cMatrix4x4* matrix, f32 angleB, f32 angleC);
    virtual u32 readContainersFromModel(cAnimatedModel* model);
    virtual u8 enable();
    virtual void disable();
    virtual void release();
    virtual void updateBodyState();                                                 // clamps the bodies' velocities
    virtual void doNothing(int);

    int getByteE00();

  u8 pad_451[7];
  sPhysSet mSet;
    u8 mbGroundContact;
    u8 pad_E01[3];
    f32 mBuoyancy;
};

// The vehicle handle: ten in the scene (physicsSceneAddVehicle); the force functions also
// set mbForceApplied
class cVehiclePhysHandle : public cPhysHandle {
public:
    cVehiclePhysHandle();
    ~cVehiclePhysHandle();
    static void operator delete(void* object);

    virtual int isPlain();
    virtual void setPoseFromMatrix(const cMatrix4x4* matrix, f32 angleB, f32 angleC);
    virtual u32 readContainersFromModel(cAnimatedModel* model);
    virtual u8 enable();
    virtual void disable();
    virtual void release();
    virtual void updateBodyState();
    virtual void doNothing(int);
    virtual void applyFireImpulse(f32 strength);
    virtual void applyLocalTorque(sVector4* torque);
    virtual void applyTorque(sVector4* torque);
    virtual void applyForceAtPoint(const sVector4* position, const sVector4* direction, f32 strength);
    virtual void applyForce(const sVector4* force, f32 strength);
    virtual void setVelocity(const sVector4* v);

    bool isTipped();

  u8 mbGrounded;
  u8 mbForceApplied;
  u8 pad_453;
  f32 mWheelSpanZ;
  f32 mWheelSpanX;
  f32 mSteerScale;
  u8 mbSlowCommand;
  u8 mbCanSteer;
  u8 mbAmphibious;
  u8 mbAtRest;
  u8 pad_464[4];
  sPhysSet mSet;
    s32 mCount;
    cPhysWheel* mpItems[12];
    u8 pad_E44[4];
    u8 mbAllWheelsInContact;
    u8 pad_E49[3];
    s32 mAngularDampFrames;
    bool mTipped;                    // set by the surface controller while the unit is tipped over and being righted
    u8 pad_E51[7];
};

#endif
