// Physics controller of a surface vehicle (cGroundVehiclePhysics, cWaterVehiclePhysics).
// The unit it controls is mpUnit; mpParams are the movement parameters it was created with.
#ifndef GAME_CSURFACEVEHICLEPHYSICS_H
#define GAME_CSURFACEVEHICLEPHYSICS_H

#include "game/cEntity.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/sVector4.h"
#include "game/cPhysicsObject.h"
#include "game/cPhysHandle.h"

class cClassDescriptor;
class cPhysicsGlobalParamSet;
struct sPhysicsScene;
struct sPlayerManager;
struct sVector4;

class cPhysicsObject;

// The record of a body in the contact tree: its box (minimum, maximum) and its kind.
struct sContactLink;

// A record of a body: jointTreeSubmit / jointSubmit pick one by the query's index.
struct sBodyRecord {
  u8 pad_00[0x32];
  u8 mEnabled;
  u8 pad_33[5];
};

struct sPoseTrack;

struct sContactInfo {
  sContactInfo* mpSibling;        // the chain that contactChainFindFirst follows from mpNext
  sContactInfo* mpNext;           // the body's next record
  u8 pad_08[0x18];
  sBounds mBox;
  u8 pad_40[0xC];
  f32 mSphereRadius;
  u8 mBlockA[0x10];
  sVector4 mOffset;               // centre of the body relative to its matrix
  sBodyRecord mRecords[4];
  u16 mKind;                     // 1, 0x96 (static), 0x97 (dynamic), 0x1F take part
  u16 mAnimFlags;                // bit 2: steps the joint's key stream; bit 0: calls the callback instead of queueing the joint; bit 6: draws the model without the queue
  u8 pad_154[4];
  u8 mTrackCount;                    // zero makes the plain joint class, else an animated one; the number of key tracks
  u8 pad_159;
  u8 mQueryFlags;                    // bit 0: skips the body when the query's flag is set
  u8 pad_15B[1];
  sPoseTrack** mpTracks;         // pointers to the key tracks
  u8 pad_160[8];
  sContactLink* mpLink;          // contactInfoGetLinkedInfo
  u8 pad_16C[4];
};

struct sContactLink {
  u8 pad_00[0x34];
  sContactInfo* mpInfo;           // the record whose kind contactInfoGetLinkedInfo reports
};

// A node of the contact tree a blast walks.
struct sContactNode {
    sContactNode() {
        mpFirst = 0;
        mpSecond = 0;
    }

  sContactNode* mpFirst;          // the next joint (cJoint reads it as cJoint::next())
  sContactNode* mpSecond;         // the first child joint
  u32 mSerial;                     // a running number
  u8 mJointType;
  u8 mFlags;                      // bit 0: hidden
  u8 mUserIndex;
  u8 pad_0F;
  sContactInfo* mpInfo;
  u8 pad_14[4];
  sMatrix mTransform;
  f32 mRotationX;                     // a rotation (x, y, z, w), reset to identity and multiplied by a wheel's spin and steer
  f32 mRotationY;
  f32 mRotationZ;
  f32 mRotationW;
  sVector4 mLocalPosition;
  sVector4 mSphere;               // bounding sphere in world space, radius in w; a joint's weight is the w
};

class cSurfaceVehiclePhysics;
bool contactCallback(sVector4* hitSphere, void* user);
bool shapeHitCallback(cPhysicsObject* target, cPhysicsObject* unit);
void walkContactTree(int engine, sContactNode* node, sContactNode* skip, u32 flags, cSurfaceVehiclePhysics* other, f32 strength);

// A pose as the actor hands it out: four rows of four floats.
struct sPose {
    sVec4Member mRow[4];
};

// What the physics engine is given to build the vehicle's actor (read from the unit's rigid-body parameters).
struct sActorDesc {
  int mHandle;
  f32 mChassisMass;
  f32 mTurretMass;
  f32 mBarrelMass;
  f32 mWheelMass;
  u8 mHasSteering;
  u8 pad_15[3];
  f32 mSuspensionStiffness;
  f32 mSuspensionDamping;
  f32 mSuspensionTravel;
  f32 mSuspensionStopBounce;
  f32 mTrackThickness;
  u8 pad_2C[4];
  sVec4Member mCMOffset;
  sVec4Member mInertiaBox;
  f32 mFriction;
  f32 mLongSlip;
  f32 mLatSlip;
  f32 mStat90;
  f32 mStat94;
  int mTeam;
  int mRevision;
  int mUseGeomInertia;
  int mMaterial;
  int mSolverAccuracy;
  f32 mSideSlideGrip;
};

// Four floats copied from a position.
struct sVector4Copy {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    sVector4Copy& operator=(const sVector4& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
        return *this;
    }
};

class cSurfaceVehiclePhysics : public cEntity, public cVehicleCollisionResponse {
public:
    cSurfaceVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle);
    virtual ~cSurfaceVehiclePhysics();

    // New virtuals; four of them implement the interface.
    virtual void updateState();
    virtual f32 getTotalMass();
    virtual f32 getCollisionMass();
    virtual f32 getMomentOfInertia();
    virtual void applyBump(const sVector4* normal, const sVector4* velocity, f32 strength);
    virtual void driveActor(f32 dt, f32 turretRate, f32 barrelRate, const sRigidBody* body);
    virtual void release();
    virtual void createActor();

    cSurfaceVehiclePhysicsBase* getParams();
    void attach(cPhysicsObject* unit);
    cPhysicsObject* getUnit();
    cPhysHandle* getField18();

    void setHeadingTarget(f32 value);
    void setTurretTarget(f32 value);
    void setBarrelTarget(f32 value);
    void setTurretAndBarrelTargets(f32 a, f32 b);
    void driftEffects();
    void update();
    int isBlocked();
    void setFlag64();

    void updateFromActor();
    void tumble();
    u32 probeCorners();
    void addAngularImpulse(sVector4* a, sVector4* b);
    f32 getCornerImpulse(const sVector4* normal, const sVector4* offset);
    void updateTumble();
    void applyCornerImpulse(sVector4* force, sVector4* offset);
    void receiveImpulse(const sVector4* point, f32 mass, const sVector4* velocity);
    void applyForce(int, int, f32 scale, const sVector4* direction);
    void applyBlast(const sVector4* blast, f32 strength);

  // cVehicleCollisionResponse subobject
  cPhysHandle* mpHandle;
  u8 mFlag1C;
  sVector4Copy mPrevAngles;                 // the unit's angles at the last sync with the actor
  sVector4Copy mPrevVelocity;
  sVector4Copy mPrevSpin;
  sVector4Copy mPrevTilt;
  f32 mAuthority;
  u8 mFlag64;
  f32 mResetRotation;                      // nonzero: the actor is stood upright again (physHandleResetRotation)
  f32 mTrackSpeedA;
  f32 mTrackSpeedB;
  f32 mWheelAngle;
  f32 mTargetSpeedA;
  f32 mTargetSpeedB;
  f32 mTotalMass;                  // turret + chassis + barrel mass of the rigid-body parameters
  f32 mTorqueA;
  f32 mTorqueB;
  u8 mHasSteering;                 // rigid-body parameter mSteeringMode != 0
  f32 mHeadingTarget;
  f32 mTurretTarget;
  f32 mBarrelTarget;
  u8 mFlag9C;
  u8 mFlag9D;
    f32 mFireRecoilTimer;
    cPhysicsObject* mpUnit;
    u8 mFlagA8;
    f32 mYaw;
    u8 mFlagB0;
    u8 mFlagB1;
    cSurfaceVehiclePhysicsBase* mpParams;
    int mState;
    int mHandle;
    u8 mBlocked;                     // set when the unit's sphere overlaps a shape (isBlocked)
    u8 pad_C1[0xC8 - 0xC1];
};

bool hitCallback(sVector4* hitSphere, void* user);
cClassDescriptor* pickupClassDescriptor();
cClassDescriptor* getGroundVehicleClass();
cClassDescriptor* getWaterVehicleClass();
sPhysicsScene* getPhysicsScene();
sPlayerManager* getPlayerManager();
void applyGlobalParams(cPhysicsGlobalParamSet* set);
void* currentGameFrame();  // (cSurfaceVehiclePhysics)

#endif
