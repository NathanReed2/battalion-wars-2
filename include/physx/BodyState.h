// BodyState: the state of a rigid body (pose, velocities, forces and the body settings); the base of Body.
// The pure virtuals are Body's; the get / set pairs of single members are implemented here.
#ifndef PHYSX_BODYSTATE_H
#define PHYSX_BODYSTATE_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxQuat.h"
#include "physx/NxMat34.h"
#include "physx/NxUserAllocator.h"

// The kinematic target of a body: allocated when the body becomes kinematic, freed when it no longer is
// and by the destructor.
class sPxKinematicTarget {
public:
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }
    sPxKinematicTarget() {}  // does nothing

  NxVec3 mPosition; // the target position
  u32 mFlags;    // 1: position set, 2: orientation set; cleared each step
  NxQuat mOrientation; // the target orientation
};

class BodyState {
public:
    virtual void release() = 0;  // removes the actor from the scene, tells the observers, then deletes the body
    virtual NxVec3 getActorPosition() = 0;  // the actor position
    virtual NxQuat getActorOrientation() = 0;  // the actor orientation
    virtual void setActorPosition(NxVec3*) = 0;  // sets the actor and global position
    virtual void setActorOrientation(NxQuat*) = 0;  // sets the actor and global orientation
    virtual void setActorPose(NxVec3*, NxQuat*) = 0;  // sets both
    virtual NxVec3 getLinVel() = 0;  // the linear velocity
    virtual void setLinVel(const NxVec3*) = 0;  // sets the linear velocity
    virtual NxVec3 getAngVel() = 0;  // the angular velocity
    virtual void setAngVel(const NxVec3*) = 0;  // sets the angular velocity
    virtual void addForceAtPos(const NxVec3*, const NxVec3*, int) = 0;  // the force at a point: the force, and its torque about the mass centre
    virtual void addSpatialForce(const NxVec3*, const NxVec3*, int) = 0;  // switch on the force mode (0-5)
    virtual f32 getSleepTimer() = 0;  // the sleep timer
    virtual void setSleepTimer(f32) = 0;  // sets the sleep timer and the wake counter
    virtual bool isGroupSleeping() = 0;
    virtual f32 getInverseMass() = 0;  // the inverse mass
    virtual void setInverseMass(f32) = 0;  // sets the inverse mass
    virtual NxVec3 getInverseInertia() = 0;  // the inverse inertia
    virtual void setInverseInertia(const NxVec3&) = 0;  // sets the inverse inertia
    virtual NxVec3 getCMassLocalPosition() = 0;  // the mass frame's origin
    virtual NxQuat getCMassLocalOrientation() = 0;  // the mass frame's rotation as a quaternion
    virtual void setCMassLocalPosition(NxVec3*) = 0;  // sets the mass frame's origin and bumps the pose version
    virtual void setCMassLocalOrientation(NxQuat*) = 0;  // sets the mass frame's rotation and bumps the pose version
    virtual void setCMassLocalPose(NxVec3*, NxQuat*) = 0;  // sets both
    virtual f32 getLinearDamping() const;  // v *= 1 - dt * it
    virtual void setLinearDamping(f32);
    virtual f32 getAngularDamping() const;  // w *= 1 - dt * it
    virtual void setAngularDamping(f32);
    virtual int getPublicFlags() const;  // NX_BF_KINEMATIC is 0x80
    virtual void setPublicFlags(NxU32);
    virtual f32 getSleepLinVelSq() const;  // the sleep test's linear bound
    virtual void setSleepLinVelSq(f32);
    virtual f32 getSleepAngVelSq() const;  // the sleep test's angular bound
    virtual void setSleepAngVelSq(f32);
    virtual f32 getMaxAngVelSq() const;  // caps |w|^2 at it
    virtual void setMaxAngVelSq(f32);
    virtual int getSolverIterationCount() const;
    virtual void setSolverIterationCount(NxU32);
    virtual f32 getCCDMotionThreshold() const;
    virtual void setCCDMotionThreshold(f32);
    virtual void setKinematic(bool) = 0;  // on becoming kinematic, sets NX_BF_KINEMATIC and allocates the target record; else clears both
    virtual void setKinematicTargetP(const NxVec3*) = 0;  // the kinematic target's position
    virtual void setKinematicTargetQ(const NxQuat*) = 0;  // the kinematic target's orientation
    virtual void setKinematicTargetPQ(const NxVec3*, const NxQuat*) = 0;  // both
    virtual u32 getId();

    BodyState(u32 id);
    ~BodyState();  // not virtual (the first virtual releases the body)
    static void operator delete(void* block) { gPxAllocator->free(block); } // the deleting destructor frees through the SDK allocator
    // The SDK's inline accessors
    void setLinearVelocity(const NxVec3& velocity) { mCurrentLinearVelocity = velocity; }
    void setAngularVelocity(const NxVec3& velocity) { mCurrentAngularVelocity = velocity; }
    void clearAccumulators();                        // zeroes the force accumulators
    const NxVec3& getAngularVelocity() const { return mCurrentAngularVelocity; }
    const NxVec3& getLinearVelocity() const { return mCurrentLinearVelocity; }
    sPxKinematicTarget* getKinematicTarget() const { return mpKinematicTarget; }
    const NxMat34& getCMassLocalPose() const { return mCMassLocalPose; }
    NxMat34 getGlobalPose() const;                   // from the global position and orientation
    const NxQuat& getGlobalOrientationQuat() const { return mGlobalOrientation; }
    void clearKinematicTarget() { mpKinematicTarget->mFlags = 0; } // the record's flags
    const NxVec3& getLinearAcceleration() const { return mLinearAcceleration; }
    const NxVec3& getSmoothLinearVelocityChange() const { return mSmoothLinearVelocityChange; }
    const NxVec3& getSmoothAngularVelocityChange() const { return mSmoothAngularVelocityChange; }
    const NxVec3& getAngularAcceleration() const { return mAngularAcceleration; }

  NxVec3 mGlobalPosition; // copy of the actor position
  NxQuat mGlobalOrientation; // copy of the actor orientation
  NxVec3 mCurrentLinearVelocity; // the linear velocity
  NxVec3 mCurrentAngularVelocity; // the angular velocity
  f32 mWakeCounter; // copy of the sleep timer
  NxVec3 mActor2WorldP; // the actor position
  NxQuat mActor2WorldQ; // the actor orientation
  NxVec3 mLinearVelocity;
  NxVec3 mAngularVelocity;
  f32 mSleepTimer; // counts down to sleep
  NxVec3 mLinearAcceleration;  // force mode 0 accumulates here
  NxVec3 mAngularAcceleration;  // force mode 0 accumulates the torque here
  NxVec3 mSmoothLinearVelocityChange;  // the other force modes
  NxVec3 mSmoothAngularVelocityChange;  // the other force modes
  f32 mLinearDamping;
  f32 mAngularDamping;
  f32 mInverseMass;
  NxVec3 mInverseInertia;
  f32 mSleepLinVelSq;
  f32 mSleepAngVelSq;
  f32 mMaxAngVelSq;
  f32 mCCDMotionThreshold;
  NxMat34 mCMassLocalPose; // the mass frame's pose (the identity on construction)
  int mBodyFlags; // NX_BF_* flags
  int mSolverIterationCount;
  int mBodyStateFlags;
  sPxKinematicTarget* mpKinematicTarget; // the kinematic target record, or null
  u32 mId; // the id from the scene's actor id pool
};

#endif
