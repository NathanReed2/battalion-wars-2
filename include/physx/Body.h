// Body: the core rigid body (Articulation.cpp), derived from BodyState. It implements BodyState's pure
// virtuals and adds an Observable secondary base.
#ifndef PHYSX_BODY_H
#define PHYSX_BODY_H

#include "physx/px_types.h"
#include "physx/BodyState.h"
#include "physx/NxQuat.h"
#include "physx/NxMat34.h"
#include "physx/NxMat33.h"
#include "physx/NxArray.h"
#include "physx/NxUserAllocator.h"

class Scene; // Scene.h
class Joint; // Joint.h
class Articulation; // Articulation.h
class NxBounds3; // NxBounds3.h
class NxSphere; // NxSphere.h
class Shape; // Shape.h
class Body;

// The Observable base of a body: a list of observers that are told of the body's events.
namespace NxFoundation {
class Observable {
public:
    virtual void release() {}

  NxArray<void*> mObservers; // each observer's first virtual is called with (event, this)
};
}

// A body's group record (the bodies joined by joints), kept twice: the joint group and a snapshot of it for
// the constraint solver.
class sPxBodyGroupInfo {
public:
  Body* mRoot; // the group's root
  Body* mTail; // the group's last body
  f32 mWakeCounter;            // the largest wake counter of the group
  u32 mRank;            // the root's rank
  Body* mNext; // next actor in the chain
  int mConstraintCount;
  int mBodyCount;            // 1; the root's is the group size
};

// The link word of a shape pair on a body's contact list (NPhaseCoreSingle::notifyBodyContacts).
struct sPxContactListLink {
  sPxContactListLink* mNext;
};

// The body description the constructor passes to loadFromDesc.
struct NvBodyDesc {
  NxQuat orientation;     // to the actor pose and the global orientation
  NxVec3 position;        // to the actor pose and the global position
  NxQuat massOrientation; // the mass frame's rotation
  NxVec3 massPosition;    // the mass frame's origin
  NxVec3 linearVelocity;
  NxVec3 angularVelocity;
  f32 wakeUpCounter;      // to the sleep timer and the wake counter
  f32 linearDamping;
  f32 angularDamping;
  f32 inverseMass;
  NxVec3 inverseInertia;
  f32 sleepLinVelSq;
  f32 sleepAngVelSq;
  f32 maxAngVelSq;
  f32 CCDMotionThreshold;
  int flags;  // NX_BF_KINEMATIC (0x80) makes the body kinematic
  int solverIterationCount;
};

class Body : public BodyState, public NxFoundation::Observable {
public:
    virtual void release();  // removes the actor from the scene, tells the observers, then deletes the body
    virtual NxVec3 getActorPosition();  // the actor position
    virtual NxQuat getActorOrientation();  // the actor orientation
    virtual void setActorPosition(NxVec3*);  // sets the actor and global position
    virtual void setActorOrientation(NxQuat*);  // sets the actor and global orientation
    virtual void setActorPose(NxVec3*, NxQuat*);  // sets both
    virtual NxVec3 getLinVel();  // the linear velocity
    virtual void setLinVel(const NxVec3*);  // sets the linear velocity
    virtual NxVec3 getAngVel();  // the angular velocity
    virtual void setAngVel(const NxVec3*);  // sets the angular velocity
    virtual void addForceAtPos(const NxVec3*, const NxVec3*, int);  // the force at a point: the force, and its torque about the mass centre
    virtual void addSpatialForce(const NxVec3*, const NxVec3*, int);  // switch on the force mode (0-5)
    virtual f32 getSleepTimer();  // the sleep timer
    virtual void setSleepTimer(f32);  // sets the sleep timer and the wake counter
    virtual bool isGroupSleeping();
    virtual f32 getInverseMass();  // the inverse mass
    virtual void setInverseMass(f32);  // sets the inverse mass
    virtual NxVec3 getInverseInertia();  // the inverse inertia
    virtual void setInverseInertia(const NxVec3&);  // sets the inverse inertia
    virtual NxVec3 getCMassLocalPosition();  // the mass frame's origin
    virtual NxQuat getCMassLocalOrientation();  // the mass frame's rotation as a quaternion
    virtual void setCMassLocalPosition(NxVec3*);  // sets the mass frame's origin and bumps the pose version
    virtual void setCMassLocalOrientation(NxQuat*);  // sets the mass frame's rotation and bumps the pose version
    virtual void setCMassLocalPose(NxVec3*, NxQuat*);  // sets both
    virtual void setKinematic(bool);  // allocates the kinematic target record on becoming kinematic, frees it when no longer kinematic
    virtual void setKinematicTargetP(const NxVec3*);  // the kinematic target's position
    virtual void setKinematicTargetQ(const NxQuat*);  // the kinematic target's orientation
    virtual void setKinematicTargetPQ(const NxVec3*, const NxQuat*);  // both

    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }

    Body(Scene* scene, const NvBodyDesc* desc, void* userData); // allocated by the scene
    ~Body();
    void wakeUp(f32 counter);  // raises the wake counter to the argument unless the body was forced to sleep this step
    void createArticulation();
    NxMat34& getPose() { return mPose; }
    void copySolverVelocities(); // from the solver body (GroupSolveCoreSingle::processGroup)
    void invalidateJointGroup(Joint* removed, NxArray<Joint*>& joints);
    Body* jointGroupGetRoot();
    Body* constraintGroupGetRoot();
    void jointGroupResetInfo();
    void groupSizeCheck();
    void sleepCheck(f32 dt);                 // counts the sleep timer down or wakes the group
    void groupNotifyJoint(Joint& joint);
    void addToJointList(Joint& joint, Body* other);
    void addToContactList(sPxContactListLink* pair);
    void jointGroupUnion(Body& other);
    void constraintGroupUnion(Body& other);
    void processNewJointGroup();
    void processNewConstraintGroup();
    void constraintGroupResetInfo();
    void groupNotifyContact(Body* other, sPxContactListLink* pair);
    void computeUnconstrainedVels(f32 dt, f32 invDt);
    void processJointsToAxisConstraints(void* pool, f32 dt, f32 invDt);      // invDt unused
    void postSolve(f32 dt);
    void integratePosition(f32 dt);
    void integrateOrientation(f32 dt);
    bool integrateQuat(NxQuat& q, f32 dt);
    void integrate(f32 dt);                                       // CCD flags, then position and orientation
    bool getSweptBounds(NxBounds3& bounds);                       // from the previous pose to the pose, grown by the CCD radius
    void updateCCDRadius(const NxSphere* sphere);
    void loadFromDesc(const NvBodyDesc* desc);
    void invalidateArticulation();  // marks the joint group's root articulation for a rebuild
    bool isAttachedByJoint(const Body& other) const;
    void updatePoseFromGlobal();                                  // the pose from the global pose and the mass frame
    void updatePoseFromMassFrame();                               // the same, normalized, then the CCD radius
    void updateWorldInertia();                                    // the inverse inertia rotated into world space
    void updatePoseRotation();                                    // the pose's rotation from mPoseQuat

  NxQuat mPoseQuat; // the pose's rotation as a quaternion
  NxMat34 mPose; // the mass frame's pose in world space
  NxMat33 mWorldInvInertia;  // the inverse inertia in world space
  int mPoseVersion; // bumped when the mass frame changes
  int mGroupStamp;
  NxVec3 mBiasedLinearVelocity; // the solver body's biased velocity; the sleep test uses it when the body is flagged for it
  NxVec3 mBiasedAngularVelocity; // the same for the angular velocity
  NxVec3 mFilteredLinearVelocity;  // NX_BF_FILTER_SLEEP_VEL
  NxVec3 mFilteredAngularVelocity;
  u32 mLastGroupSize; // the group size last seen
  sPxBodyGroupInfo mJointGroup;
  Joint* mpJointListHead0;         // first joint whose body 0 this is (linked through Joint::mpNextJointOfBody0)
  Joint* mpJointListHead1;         // first joint whose body 1 this is (linked through Joint::mpNextJointOfBody1)
  Articulation* mpArticulation;  // made by createArticulation
  u32 mInternalFlags;
  sPxBodyGroupInfo mConstraintGroup; // a snapshot of mJointGroup for the solver
  int mpSolverBody; // the solver body
  sPxContactListLink* mpContactList; // the contact list
  NxMat34 mPreviousPose;        // the pose at the start of the step
  f32 mMinTimeOfImpact;            // FLT_MAX; a value below 0.01 or in [1, 1.01) turns CCD on
  f32 mCCDRadius;            // the radius around the mass centre that holds the shapes
  u32 mContactCount;            // contacts this step
  int mForcedToSleepStamp; // scene step index + 1, or -1
  Scene* mpScene;
  Shape* mpShape; // the body's shape (the constructor's third argument)
};

#endif
