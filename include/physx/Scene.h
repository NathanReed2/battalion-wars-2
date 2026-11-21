// Scene: the core scene. It owns the actors, joints, effectors and materials, the broad phase, the near phase
// core and the group solver, and runs the simulation step. Its first base is an empty class so that the
// scene interface NvScene comes first and the scene's own virtuals follow it.
#ifndef PHYSX_SCENE_H
#define PHYSX_SCENE_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxSphere.h"
#include "physx/NxBounds3.h"
#include "physx/NxBox.h"
#include "physx/NxCapsule.h"
#include "physx/NxArray.h"
#include "physx/NxGroupsMask.h"
#include "physx/SceneMembers.h"
#include "physx/NPhaseCoreSingle.h"
#include "physx/IceCore.h"
#include "physx/Material.h"
#include "physx/NxSceneDesc.h"

class Shape;   // shape base (Shape.h)
struct NvShapeDesc; // the shape description (NvShapeDesc.h)
struct CoreBodyDesc; // the body description
class NpScene;         // the scene interface (NpScene.h)
class NxShapeInterface;   // shape interface base
class NvJoint;   // the joint interface of a Joint (Joint.h)
class NxMaterial;   // material interface
class Body;   // actor (Body.h)
class NpRaycastHit;  // raycast hit record
class NxSceneStats;  // statistics record
class GroupSolveCore;   // the group solver core
class NvSceneDesc;  // the core scene description (NvSceneDesc.h)
class NpRay;  // ray query record
class NpPlane;  // query record

// NvScene: the scene interface, implemented by Scene. getInternal and createFluidHardwareTriangleMesh have their own bodies; the
// interface has no destructor.
class NvScene {
public:
    virtual void release() = 0; // deletes the scene through its destructor (nothing for null)
    virtual NpScene* getNxScene() = 0; // the scene interface (mNpScene)
    virtual u32 getSimType() = 0; // 0
    virtual int getHwSceneType() = 0; // 0
    virtual int getMirrorManager() = 0; // 0
    virtual void setMirrorManager() = 0; // empty
    virtual void setGravity(const NxVec3*) = 0; // sets the gravity
    virtual NxVec3 getGravityVector() = 0; // the gravity
    virtual void setSubStepSize(f32) = 0; // sets the time step and its inverse
    virtual f32 getSubStepSize() = 0; // the time step
    virtual Shape* createShape(NvShapeDesc*) = 0; // creates a shape from a description (one of ten shape types), under the scene lock
    virtual int getStaticShapes() = 0; // broad phase
    virtual u32 getNbStaticShapes() = 0; // broad phase: a count
    virtual int getDynamicShapes() = 0; // broad phase
    virtual u32 getNbDynamicShapes() = 0; // broad phase: a count
    virtual int getNbDynamicSubShapes() = 0; // broad phase
    virtual u32 getTotalNbShapes() = 0; // a total count
    virtual Body* createBody(CoreBodyDesc*, void*) = 0; // creates an actor from a body description and registers it
    virtual void* createPrismaticJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createCylindricalJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createPointOnLineJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createPointInPlaneJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createFixedJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createRevoluteJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createSphericalJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createDistanceJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createPulleyJoint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void* createD6Joint(void*, void*) = 0; // creates and registers a joint (returns its joint interface)
    virtual void removeJoint(void*) = 0; // takes a joint interface (null allowed)
    virtual u32 getNbJoints() = 0; // the number of joints
    virtual void* getJointList() = 0; // the first joint's interface (mJointList)
    virtual void* getDeadJointList() = 0; // the first dead joint's interface (mDeadJointList)
    virtual void* createSpringAndDamperEffector() = 0; // 0
    virtual void removeEffector(void*) = 0; // unlinks the effector from the effector list
    virtual u32 getNbEffectors() = 0; // the number of effectors
    virtual void* getEffectorList() = 0; // the effector list
    virtual Material* createMaterial(void*, u16*) = 0; // creates a material from a description, re-using a free entry; its index is stored through the second argument
    virtual Material* getMaterial(u32) = 0; // the material of an index (the default material for an index out of range or a released entry)
    virtual u32 getMaterialArray(NxMaterial**, u32, u32*) = 0; // writes the material interfaces into the array
    virtual void releaseMaterial(void*) = 0; // releases a material and puts its entry on the free list
    virtual u16 getHighestMaterialIndex() = 0; // the highest material index
    virtual void setUserTriggerReport(void*) = 0; // sets the user trigger report
    virtual void setUserContactReport(void*) = 0; // sets the user contact report
    virtual void simulate(u32) = 0; // sets the loop count and its inverse (0 for a count of 0)
    virtual void flushStream() = 0; // empty
    virtual int fireCallBacks() = 0; // the trigger pairs
    virtual void* getQueuedEvents() = 0; // the queued events
    virtual int swapBuffers(u32*) = 0; // the actors' state, under the scene lock; the argument is cleared when not null
    virtual void getLimits(NxSceneLimits*) = 0; // copies the scene limits
    virtual void setShapePairFlags(void*, void*, u32) = 0; // pair flags: branches on the third parameter
    virtual u32 getShapePairFlags(void*, void*) = 0; // pair flags
    virtual void removeShapePairs(int) = 0; // updates the pair manager
    virtual int getPairFlagArray(int, int) = 0; // pair flags
    virtual void* getUserTriggerReport() = 0; // the user trigger report
    virtual int getUserContactReport() = 0; // the user contact report
    virtual int getInternal(); // 0
    virtual int readProfileData() = 0; // 0
    virtual int raycastAnyBounds(NpRay*, u32, u32, NxGroupsMask*, f32) = 0; // ray query: the byte result of the callback record, not normalised
    virtual int raycastAnyShape(NpRay*, u32, u32, NxGroupsMask*, f32) = 0; // as raycastAnyBounds
    virtual u32 raycastAllBounds(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32) = 0; // as raycastAnyBounds
    virtual u32 raycastAllShapes(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32) = 0; // as raycastAnyBounds
    virtual Shape* raycastClosestBounds(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32) = 0; // as raycastAnyBounds
    virtual Shape* raycastClosestShape(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32) = 0; // as raycastAnyBounds
    virtual int overlapAABBTriangles(NxBounds3*, void*) = 0; // the shapes overlapping a bounds pair, written to an array of records; their number
    virtual u32 overlapSphereShapes(NxSphere*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0; // the shapes overlapping a sphere; a4 receives the shape interfaces
    virtual u32 overlapAABBShapes(NxBounds3*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0; // as overlapSphereShapes, for a bounds pair
    virtual u32 overlapOBBShapes(NxBox*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0; // as overlapSphereShapes, for a box
    virtual u32 overlapCapsuleShapes(NxCapsule*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0; // as overlapSphereShapes, for a capsule
    virtual u32 cullShapes(u32, NpPlane*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*) = 0; // shape query
    virtual bool checkOverlapSphere(NxSphere*, u32, u32, NxGroupsMask*) = 0; // whether any shape overlaps a sphere
    virtual bool checkOverlapBounds(NxBounds3*, u32, u32, NxGroupsMask*) = 0; // whether any shape overlaps a bounds pair
    virtual bool checkOverlapOBB(NxBox*, u32, u32, NxGroupsMask*) = 0; // whether any shape overlaps a box
    virtual bool checkOverlapCapsule(NxCapsule*, u32, u32, NxGroupsMask*) = 0; // whether any shape overlaps a capsule
    virtual void setGroupCollisionFlag(u32, u32, int) = 0; // the third parameter is a flag
    virtual bool getGroupCollisionFlag(u32, u32) = 0; // two 16-bit group indices
    virtual void setActorGroupPairFlags(u32, u32, u32) = 0; // sets actor group pair flags
    virtual u32 getActorGroupPairFlags(u32, u32) = 0; // the actor group pair flags (0 when absent)
    virtual void setFilterOps(u32, u32, u32) = 0; // sets the filter operations
    virtual void setFilterBool(u32) = 0; // sets the filter flag
    virtual void setFilterConstant0(NxGroupsMask*) = 0; // sets filter constant 0
    virtual void setFilterConstant1(NxGroupsMask*) = 0; // sets filter constant 1
    virtual void getVRDReport() = 0; // empty
    virtual void lockQueries() = 0; // locks the scene
    virtual void unlockQueries() = 0; // unlocks the scene
    virtual int createFluid() = 0; // 0
    virtual void releaseFluid() = 0; // empty
    virtual int getNbFluids() = 0; // 0
    virtual int getFluids() = 0; // 0
    virtual int createFluidHardwareTriangleMesh(); // 0
    virtual u32 getNbPairs() = 0; // the pair count
    virtual void getStats(NxSceneStats*) = 0; // the statistics
    virtual void flushCaches() = 0; // broad phase
    virtual int createRawBounds() = 0; // broad phase
    virtual int releaseRawBounds() = 0; // broad phase
    virtual void setRawBoundsReport(int) = 0; // sets the scheduler
};

// The empty first base: it puts the scene's own virtuals after NvScene's.
class ScenePrimaryBase {
};

class Scene : public ScenePrimaryBase, public NvScene {
public:
    virtual u32 getSimType();
    virtual int getHwSceneType();
    virtual int getMirrorManager();
    virtual void setMirrorManager();
    virtual void setGravity(const NxVec3*);
    virtual NxVec3 getGravityVector();
    virtual void setShapePairFlags(void*, void*, u32);
    virtual u32 getShapePairFlags(void*, void*);
    virtual void removeShapePairs(int);
    virtual u32 getNbPairs();
    virtual int getPairFlagArray(int, int);
    virtual Material* createMaterial(void*, u16*);
    virtual Material* getMaterial(u32);
    virtual u32 getMaterialArray(NxMaterial**, u32, u32*);
    virtual void releaseMaterial(void*);
    virtual u16 getHighestMaterialIndex();
    virtual void flushStream();
    virtual void simulate(u32);
    virtual void* getQueuedEvents();
    virtual void setSubStepSize(f32);
    virtual f32 getSubStepSize();
    virtual int readProfileData();
    virtual void getLimits(NxSceneLimits*);
    virtual void getVRDReport();
    virtual void setUserTriggerReport(void*);
    virtual void* getUserTriggerReport();
    virtual void setUserContactReport(void*);
    virtual int getUserContactReport();
    virtual int raycastAnyBounds(NpRay*, u32, u32, NxGroupsMask*, f32);
    virtual int raycastAnyShape(NpRay*, u32, u32, NxGroupsMask*, f32);
    virtual u32 raycastAllBounds(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32);
    virtual u32 raycastAllShapes(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32);
    virtual Shape* raycastClosestBounds(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32);
    virtual Shape* raycastClosestShape(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32);
    virtual int overlapAABBTriangles(NxBounds3*, void*);
    virtual u32 overlapSphereShapes(NxSphere*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapAABBShapes(NxBounds3*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapOBBShapes(NxBox*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapCapsuleShapes(NxCapsule*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 cullShapes(u32, NpPlane*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*);
    virtual bool checkOverlapSphere(NxSphere*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapBounds(NxBounds3*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapOBB(NxBox*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapCapsule(NxCapsule*, u32, u32, NxGroupsMask*);
    virtual void setGroupCollisionFlag(u32, u32, int);
    virtual bool getGroupCollisionFlag(u32, u32);
    virtual void setActorGroupPairFlags(u32, u32, u32);
    virtual u32 getActorGroupPairFlags(u32, u32);
    virtual void setFilterOps(u32, u32, u32);
    virtual void setFilterBool(u32);
    virtual void setFilterConstant0(NxGroupsMask*);
    virtual void setFilterConstant1(NxGroupsMask*);
    virtual void getStats(NxSceneStats*);
    virtual void flushCaches();
    virtual int createRawBounds();
    virtual int releaseRawBounds();
    virtual void setRawBoundsReport(int);
    virtual int createFluid();
    virtual void releaseFluid();
    virtual int getNbFluids();
    virtual int getFluids();
    virtual u32 getNbStaticShapes();
    virtual u32 getNbDynamicShapes();
    virtual int getNbDynamicSubShapes();
    virtual u32 getTotalNbShapes();
    virtual int getStaticShapes();
    virtual int getDynamicShapes();
    virtual void release();
    virtual void lockQueries();
    virtual void unlockQueries();
    Scene(const NvSceneDesc* desc); // built in a block of the physics SDK
    static void* operator new(unsigned long, void* place) { return place; }
    static void operator delete(void* block) { gPxAllocator->free(block); }
    virtual ~Scene(); // the destructor, introduced here: NvScene declares none
    virtual Shape* createShape(NvShapeDesc*);
    virtual Body* createBody(CoreBodyDesc*, void*);
    virtual void* createPrismaticJoint(void*, void*);
    virtual void* createCylindricalJoint(void*, void*);
    virtual void* createPointOnLineJoint(void*, void*);
    virtual void* createPointInPlaneJoint(void*, void*);
    virtual void* createFixedJoint(void*, void*);
    virtual void* createRevoluteJoint(void*, void*);
    virtual void* createSphericalJoint(void*, void*);
    virtual void* createDistanceJoint(void*, void*);
    virtual void* createPulleyJoint(void*, void*);
    virtual void* createD6Joint(void*, void*);
    virtual void removeJoint(void*);
    virtual u32 getNbJoints();
    virtual u32 getNbEffectors();
    virtual void* createSpringAndDamperEffector();
    virtual void removeEffector(void*);
    virtual int fireCallBacks();
    virtual int swapBuffers(u32*);
    virtual NpScene* getNxScene();
    virtual void* getJointList();
    virtual void* getDeadJointList();
    virtual void* getEffectorList();

    void addJoint(NvJoint& joint); // not virtual: links a new joint into the joint list, appends it to mJoints and counts it

    // The SDK's inline accessors
    u32 getLoopCounter() const { return mLoopCounter; }
    f32 getInvLoopCount() const { return mInvLoopCount; }
    const NxVec3& getGravity() const { return mGravity; }

  int mMeshTagCapacity;                    // 0 in the constructor
  IceCore::ContainerSizeT mDirtyShapes; // ctor, dtor
  NxSceneLimits mLimits;         // the limits: zeroed by their constructor, getLimits copies them
  PairManager mPairManager;         // pair manager
  u8 pad_48[4];
  NxVec3 mGravity;
  f32 mTimeStep;
  f32 mInvTimeStep;
  u32 mLoopCount;                    // the loop count
  f32 mInvLoopCount;                    // 1 / mLoopCount (0 for a count of 0)
  f32 mElapsedTime;                    // 0.0 in the constructor
  int mTimeStamp;                    // scene index (shapes store it minus 1); 1 in the constructor
  u32 mLoopCounter;                    // loop counter
  u32 mTotalLoopCount;                    // total of the loop counts
  NxArray<Body*> mBodies;
  NxArray<Body*> mAwakeGroupRoots; // the awake groups' root actors
  NxArray<void*> mJoints;         // the joint interfaces
  void* mJointList;                  // first joint of the list
  void* mDeadJointList;
  void* mEffectorList;                  // list of effectors
  NxArray<void*> mFluids;
  NxArray<ShapePairWTriggerFlag> mTriggerPairs; // fireCallBacks reads it
  IceCore::Container mContactReportStream;
  void* mQueuedEvents;                  // list of linked event blocks
  BroadPhase mBroadPhase;
  NPhaseCoreSingle* mNPhaseCore;
  GroupSolveCore* mGroupSolveCore;        // built inline in the constructor
  int mScheduler;                   // from the description
  SceneLockHolder mLock;       // the scene lock (lockQueries / unlockQueries)
  void* mUserTriggerReport;                 // the user trigger report
  int mUserContactReport;                   // the user contact report
  int mEffectorCount;                   // count of effectors
  int mJointCount;                   // count of joints
  void* mNpScene;                 // the scene interface
  Material mDefaultMaterial;              // the material at index 0
  NxArray<Material*> mMaterials; // the materials, index 0 the default one
  u16 mFirstFreeMaterial;                   // head of the material free list
  u8 pad_1EA[2];
  int mGroupCollisionFlags[32];               // -1 in the constructor
  PairManager mActorGroupPairFlags;        // actor group pair flags
  NxGroupsMask mFilterConstant0;
  NxGroupsMask mFilterConstant1;
  int mFilterOp0;
  int mFilterOp1;
  int mFilterOp2;
  u8 mFilterBool;
  NxFoundation::DebugRenderable mDebugRenderable;
  u8 pad_2B2[2];
  IDPool mShapeIdPool;        // shape ids
  IDPool mBodyIdPool;        // actor ids
  u32 mInternalFlags;                   // flags: 1 in the constructor
  SceneStatsData mStats;        // statistics
  CCDTest mCCDTest;        // continuous collision test
  u8 pad_3B4[0x28];              // unused
};

#endif
