// NxScene: the scene interface (implemented by NpScene). Every method but the destructor is pure.
// The interface holds one word after its table pointer.
#ifndef PHYSX_NXSCENE_H
#define PHYSX_NXSCENE_H

#include "physx/px_types.h"

class NxVec3;
class NxBounds3;
class NxActor;          // actor interface (NxActor.h)
class NxMaterial;          // material interface
class NxJoint;                // joint interface (NxJoint.h)
class NxShapeInterface;      // shape interface base
class NxPhysicsSDKInterface; // physics-SDK interface
class NxSceneDesc;         // scene descriptor
class NxActorDesc;         // actor descriptor
class NpJointDesc;          // joint descriptor
class NpMaterialDesc;         // material descriptor
class NpPairFlag;         // pair-flag record, 0xC bytes per element
class NxGroupsMask;         // 4-word group mask
class NxSceneStats;         // statistics record
class NxSceneLimits;         // limits record, 5 words
// geometric value types
class NpRay;         // ray: origin and direction
class NpRaycastHit;         // raycast hit record
class NxSphere;
class NxBox;
class NxCapsule;
class NpPlane;         // plane

class NxScene {
public:
    virtual ~NxScene() {}
    virtual bool saveToDesc(NxSceneDesc*) = 0;
    virtual u32 getInternal() = 0;
    virtual void setGravity(const NxVec3*) = 0;
    virtual void getGravity(NxVec3*) = 0;
    virtual NxActor* createActor(const NxActorDesc*) = 0;
    virtual void releaseActor(NxActor*) = 0;
    virtual NxJoint* createJoint(const NpJointDesc*) = 0;
    virtual void releaseJoint(NxJoint*) = 0;
    virtual void* createSpringAndDamperEffector() = 0;
    virtual void releaseEffector() = 0;
    virtual NxMaterial* createMaterial(const NpMaterialDesc*) = 0;
    virtual void releaseMaterial(NxMaterial*) = 0;
    virtual void setActorPairFlags(NxActor*, NxActor*, u32) = 0;
    virtual u32 getActorPairFlags(NxActor*, NxActor*) = 0;
    virtual void setShapePairFlags(NxShapeInterface*, NxShapeInterface*, u32) = 0;
    virtual u32 getShapePairFlags(NxShapeInterface*, NxShapeInterface*) = 0;
    virtual u32 getNbPairs() = 0;
    virtual u32 getPairFlagArray(NpPairFlag*, u32) = 0;
    virtual void setGroupCollisionFlag(u32, u32, int) = 0;
    virtual bool getGroupCollisionFlag(u32, u32) = 0;
    virtual void setActorGroupPairFlags(u32, u32, u32) = 0;
    virtual u32 getActorGroupPairFlags(u32, u32) = 0;
    virtual void setFilterOps(u32, u32, u32) = 0;
    virtual void setFilterBool(u32) = 0;
    virtual void setFilterConstant0(NxGroupsMask*) = 0;
    virtual void setFilterConstant1(NxGroupsMask*) = 0;
    virtual u32 getNbActors() const = 0;
    virtual NxActor** getActors() = 0;
    virtual u32 getNbStaticShapes() = 0;
    virtual u32 getNbDynamicShapes() = 0;
    virtual u32 getTotalNbShapes() = 0;
    virtual u32 getNbJoints() = 0;
    virtual void resetJointIterator() = 0;
    virtual NxJoint* getNextJoint() = 0;
    virtual u32 getNbEffectors() = 0;
    virtual void resetEffectorIterator() = 0;
    virtual void* getNextEffector() = 0;
    virtual u32 getNbMaterials() = 0;
    virtual u32 getMaterialArray(NxMaterial**, u32, u32*) = 0;
    virtual u16 getHighestMaterialIndex() = 0;
    virtual NxMaterial* getMaterialFromIndex(u32) = 0;
    virtual void flushStream() = 0;
    virtual void setTiming(u32, u32, f32) = 0;
    virtual void getTiming(f32*, u32*, u32*, u32*) = 0;
    virtual NxPhysicsSDKInterface* getPhysicsSDK() = 0;
    virtual void getStats(NxSceneStats*) = 0;
    virtual void getLimits(NxSceneLimits*) = 0;
    virtual void setUserNotify(void*) = 0;
    virtual void* getUserNotify() = 0;
    virtual void setUserTriggerReport(void*) = 0;
    virtual void* getUserTriggerReport() = 0;
    virtual void setUserContactReport(void*) = 0;
    virtual void* getUserContactReport() = 0;
    virtual int raycastAnyBounds(NpRay*, u32, u32, NxGroupsMask*, f32) = 0;
    virtual int raycastAnyShape(NpRay*, u32, u32, NxGroupsMask*, f32) = 0;
    virtual u32 raycastAllBounds(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32) = 0;
    virtual u32 raycastAllShapes(NpRay*, void*, u32, u32, u32, NxGroupsMask*, f32) = 0;
    virtual NxShapeInterface* raycastClosestBounds(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32) = 0;
    virtual NxShapeInterface* raycastClosestShape(NpRay*, u32, NpRaycastHit*, u32, u32, NxGroupsMask*, f32) = 0;
    virtual u32 overlapSphereShapes(NxSphere*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0;
    virtual u32 overlapAABBShapes(NxBounds3*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0;
    virtual u32 overlapOBBShapes(NxBox*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0;
    virtual u32 overlapCapsuleShapes(NxCapsule*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*, bool) = 0;
    virtual u32 cullShapes(u32, NpPlane*, u32, u32, NxShapeInterface**, void*, u32, NxGroupsMask*) = 0;
    virtual bool checkOverlapSphere(NxSphere*, u32, u32, NxGroupsMask*) = 0;
    virtual bool checkOverlapAABB(NxBounds3*, u32, u32, NxGroupsMask*) = 0;
    virtual bool checkOverlapOBB(NxBox*, u32, u32, NxGroupsMask*) = 0;
    virtual bool checkOverlapCapsule(NxCapsule*, u32, u32, NxGroupsMask*) = 0;
    virtual bool isWritable() = 0;
    virtual void simulate(f32) = 0;
    virtual bool checkResults(u32, int) = 0;
    virtual bool fetchResults(u32, int, u32*) = 0;
    virtual void flushCaches() = 0;
    virtual void* readProfileData() = 0;
    virtual u32 pollForWork(int) = 0;
    virtual void resetPollForWork() = 0;
    virtual u32 pollForBackgroundWork(int) = 0;
    virtual void shutdownWorkerThreads() = 0;
    virtual void lockQueries() = 0;
    virtual void unlockQueries() = 0;

  u32 userData;    // user data, set from the description by the loader
};

#endif
