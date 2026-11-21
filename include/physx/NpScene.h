// NpScene: the scene implementation behind the NxScene interface. It wraps the core scene with the
// read/write lock, the stepping state, the worker threads and the contact report pages.
#ifndef PHYSX_NPSCENE_H
#define PHYSX_NPSCENE_H

#include "physx/NxScene.h"
#include "physx/ReadWriteMutex.h"
#include "physx/NvSceneReporter.h"
#include "physx/NpSceneStats.h"
#include "physx/NpIdPool.h"
#include "physx/NpDefaultScheduler.h"
#include "physx/NxArray.h"
#include "physx/NxSceneDesc.h"
#include "physx/DebugRenderable.h"

class NvScene;   // core scene (Scene.h)
class PhysicsThread;   // worker (PhysicsThread.h)
class NpInternalThread;   // worker of a scheduler group (NpInternalThread.h)

class NpScene : public NxScene, public ReadWriteMutex, public NvSceneReporter {
public:
    NpScene();   // takes no arguments: the physics SDK's createScene loads the description afterwards
    virtual ~NpScene();
    static void* operator new(unsigned long, int);   // the SDK allocator
    static void operator delete(void*);   // the SDK allocator
    virtual bool saveToDesc(NxSceneDesc*);
    virtual u32 getInternal();
    virtual void setGravity(const NxVec3*);
    virtual void getGravity(NxVec3*);
    virtual NxActor* createActor(const NxActorDesc*);
    virtual void releaseActor(NxActor*);
    virtual NxJoint* createJoint(const NpJointDesc*);
    virtual void releaseJoint(NxJoint*);
    virtual void* createSpringAndDamperEffector();
    virtual void releaseEffector();
    virtual NxMaterial* createMaterial(const NpMaterialDesc*);
    virtual void releaseMaterial(NxMaterial*);
    virtual void setActorPairFlags(NxActor*, NxActor*, u32);
    virtual u32 getActorPairFlags(NxActor*, NxActor*);
    virtual void setShapePairFlags(NxShapeInterface*, NxShapeInterface*, u32);
    virtual u32 getShapePairFlags(NxShapeInterface*, NxShapeInterface*);
    virtual u32 getNbPairs();
    virtual u32 getPairFlagArray(NpPairFlag*, u32);
    virtual void setGroupCollisionFlag(u32, u32, int);
    virtual bool getGroupCollisionFlag(u32, u32);
    virtual void setActorGroupPairFlags(u32, u32, u32);
    virtual u32 getActorGroupPairFlags(u32, u32);
    virtual void setFilterOps(u32, u32, u32);
    virtual void setFilterBool(u32);
    virtual void setFilterConstant0(NxGroupsMask*);
    virtual void setFilterConstant1(NxGroupsMask*);
    virtual u32 getNbActors() const;
    virtual NxActor** getActors();
    virtual u32 getNbStaticShapes();
    virtual u32 getNbDynamicShapes();
    virtual u32 getTotalNbShapes();
    virtual u32 getNbJoints();
    virtual void resetJointIterator();
    virtual NxJoint* getNextJoint();
    virtual u32 getNbEffectors();
    virtual void resetEffectorIterator();
    virtual void* getNextEffector();
    virtual u32 getNbMaterials();
    virtual u32 getMaterialArray(NxMaterial**, u32, u32*);
    virtual u16 getHighestMaterialIndex();   // the core scene's highest material index
    virtual NxMaterial* getMaterialFromIndex(u32);
    virtual void flushStream();
    virtual void setTiming(u32, u32, f32);
    virtual void getTiming(f32*, u32*, u32*, u32*);
    virtual NxPhysicsSDKInterface* getPhysicsSDK();
    virtual void getStats(NxSceneStats*);
    virtual void getLimits(NxSceneLimits*);
    virtual void setUserNotify(void*);
    virtual void* getUserNotify();
    virtual void setUserTriggerReport(void*);
    virtual void* getUserTriggerReport();
    virtual void setUserContactReport(void*);
    virtual void* getUserContactReport();
    virtual int raycastAnyBounds(NpRay*, u32, u32, NxGroupsMask*, f32);
    virtual int raycastAnyShape(NpRay*, u32, u32, NxGroupsMask*, f32);
    virtual u32 raycastAllBounds(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32);
    virtual u32 raycastAllShapes(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32);
    virtual NxShapeInterface* raycastClosestBounds(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32);
    virtual NxShapeInterface* raycastClosestShape(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32);
    virtual u32 overlapSphereShapes(NxSphere*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapAABBShapes(NxBounds3*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapOBBShapes(NxBox*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 overlapCapsuleShapes(NxCapsule*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool);
    virtual u32 cullShapes(u32, NpPlane*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*);
    virtual bool checkOverlapSphere(NxSphere*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapAABB(NxBounds3*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapOBB(NxBox*, u32, u32, NxGroupsMask*);
    virtual bool checkOverlapCapsule(NxCapsule*, u32, u32, NxGroupsMask*);
    virtual bool isWritable();
    virtual void simulate(f32);
    virtual bool checkResults(u32, int);
    virtual bool fetchResults(u32, int, u32*);
    virtual void flushCaches();
    virtual void* readProfileData();
    virtual u32 pollForWork(int);
    virtual void resetPollForWork();
    virtual u32 pollForBackgroundWork(int);
    virtual void shutdownWorkerThreads();
    virtual void lockQueries();
    virtual void unlockQueries();

    // overrides of the secondary bases
    virtual int overlapAABBTriangles(NxBounds3*, void*);   // forwards to the core scene
    virtual void reportContacts(void*, u32);   // override of NvSceneReporter::reportContacts
    virtual void reportProfiling(void*);   // override of NvSceneReporter::reportProfiling
    virtual void reportStatistics();   // override of NvSceneReporter::reportStatistics, empty

  NpSceneStats mStats;    // statistics
  NxArray<NxActor*> mActors;    // the actors; getActors returns its begin
  void* mJointIterator;    // the joint iterator
  void* mEffectorIterator;    // the effector iterator
  NxFoundation::DebugRenderable mDebugRenderable;
  u8 pad_4D[3];
  u32 mInternalWord0;    // zeroed
  u32 mInternalWord1;
  u32 mInternalWord2;
  u32 mInternalWord3;
  u32 mInternalWord4;
  u32 mInternalWord5;
  NvScene* mCoreScene;    // the core scene
  NxSync mSimulationDoneEvent;
  NxSync mStartSimulationEvent;    // passed to the physics thread
  u8 pad_6E[2];
  PhysicsThread* mPhysicsThread;    // the simulation worker (0 until created)
  NpDefaultScheduler mScheduler;    // the task scheduler
    NxArray<NpInternalThread*, PxArrayKujuAllocator> mInternalThreads;    // workers of the first scheduler group
    NxArray<NpInternalThread*, PxArrayKujuAllocator> mBackgroundThreads;    // workers of the second scheduler group
    u8 mbSimulating;
    u8 pad_DD[3];
    u32 mMaterialCount;    // 1 in the constructor (the default material); decremented per material deleted
    u32 mSimulationCount;
    u32 mNumSubSteps;
    NpIdPool mActorIdPool;    // actor ids
  f32 mAccumulatedTime;
  f32 mElapsedTime;    // set by simulate
  f32 mSubStepRemainder;
  NxSceneDesc mDesc;    // the scene's description
  NxSceneLimits mLimits;    // the limits
  u8 mbHasLimits;
  u8 pad_179[3];
  u32 mNbActorsUsed;
  u32 mNbBodiesUsed;
  u32 mNbJointsUsed;
  NxArray<void*, PxArrayKujuAllocator> mContactPairPages;    // pages of 0x2000 bytes
  u32 mNbContactPairs;    // the number of contact pairs in the pages
  NxArray<void*, PxArrayKujuAllocator> mProfileZoneNames;    // the profile zone names collected
};

#endif
