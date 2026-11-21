// NPhaseContext: a thread's near phase context: the query buffers and seven collider objects.
#ifndef PHYSX_NPHASECONTEXT_H
#define PHYSX_NPHASECONTEXT_H

#include "physx/px_types.h"
#include "physx/PxColliders.h"
#include "physx/SceneMembers.h"
#include "physx/IceCore.h"

// Its 16-byte containers store the same words in their constructors (three zero words, then a float);
// their definitions are in SceneMembers.h.
class NPhaseContext {
public:
    virtual ~NPhaseContext();

  u32 mpScene;
  u32 mBufferCapacity;
  u32 mpWordBuffer;
  u32 mWordBufferSize;
  IceCore::Container mTriangleList; // the height field's triangle list
  u32 mQueryObjectsBuffer;
  u32 mTriangleListBuffer;
  u32 mTriggerPairsBegin;
  u32 mTriggerPairsEnd;
  u32 mTriggerPairsCapacityEnd;
  u8 pad_38[4];
  PxHybridPlanesCollider mPlanesCollider;
  u8 pad_78[28];
  u32 mPlanesCacheTouchedPrimitives;
  u32 mPlanesCacheModel;
  PxHybridSphereCollider mSphereCollider;
    u8 pad_E0[16];
    u32 mSphereCacheTouchedPrimitives;
    u32 mSphereCacheModel;
    f32 mSphereCacheCenterX;
    f32 mSphereCacheCenterY;
  f32 mSphereCacheCenterZ;
  f32 mSphereCacheFatRadius2;
  f32 mSphereCacheFatCoeff;
  PxHybridLSSCollider mLssCollider;
  u8 pad_140[84];
  u32 mLssCacheTouchedPrimitives;
  u32 mLssCacheModel;
  f32 mLssCachePreviousP0X;
  f32 mLssCachePreviousP0Y;
  f32 mLssCachePreviousP0Z;
  f32 mLssCachePreviousP1X;
    f32 mLssCachePreviousP1Y;
  f32 mLssCachePreviousP1Z;
  f32 mLssCachePreviousRadius;
  f32 mLssCacheFatCoeff;
    PxAABBTreeCollider mTreeCollider;
  u32 mTreeCacheId0;
  u32 mTreeCacheId1;
  u32 mTreeCacheModel0;
    u32 mTreeCacheModel1;
  PxHybridOBBCollider mObbCollider;
  u8 pad_424[108];
  u32 mObbCacheTouchedPrimitives;
  u32 mObbCacheModel;
  f32 mObbCacheFatBoxCenterX;
  f32 mObbCacheFatBoxCenterY;
  f32 mObbCacheFatBoxCenterZ;
  f32 mObbCacheFatBoxExtentsX;
  f32 mObbCacheFatBoxExtentsY;
    f32 mObbCacheFatBoxExtentsZ;
  f32 mObbCacheFatBoxRot00;   // the constructor also memsets from here
  u8 pad_4B4[12];
  f32 mObbCacheFatBoxRot11;
  u8 pad_4C4[12];
  f32 mObbCacheFatBoxRot22;
  f32 mObbCacheFatCoeff;
  PxHybridAABBCollider mAabbCollider;
  u8 pad_50C[100];
  u32 mAabbCacheTouchedPrimitives;
  u32 mAabbCacheModel;
  f32 mAabbCacheFatBoxCenterX;
  f32 mAabbCacheFatBoxCenterY;
  f32 mAabbCacheFatBoxCenterZ;
  f32 mAabbCacheFatBoxExtentsX;
  f32 mAabbCacheFatBoxExtentsY;
  f32 mAabbCacheFatBoxExtentsZ;
  f32 mAabbCacheFatCoeff;
  PxHybridRayCollider mRayCollider;
  u8 pad_624[16];
  PxContainerSizeT mQueryObjects[2];
  PxContainer mQueryContainers[5];
  u32 mQueryScratchBuffer;
  PxContainer mQueryScratch;
  u32 mQuerySphereCacheTouchedPrimitives;
    u32 mQuerySphereCacheModel;
  f32 mQuerySphereCacheCenterX;
  f32 mQuerySphereCacheCenterY;
  f32 mQuerySphereCacheCenterZ;
    f32 mQuerySphereCacheFatRadius2;
  f32 mQuerySphereCacheFatCoeff;
  u32 mQueryAabbCacheTouchedPrimitives;
  u32 mQueryAabbCacheModel;
    f32 mQueryAabbCacheFatBoxCenterX;
  f32 mQueryAabbCacheFatBoxCenterY;
  f32 mQueryAabbCacheFatBoxCenterZ;
  f32 mQueryAabbCacheFatBoxExtentsX;
    f32 mQueryAabbCacheFatBoxExtentsY;
  f32 mQueryAabbCacheFatBoxExtentsZ;
  f32 mQueryAabbCacheFatCoeff;
  u32 mQueryObbCacheTouchedPrimitives;
    u32 mQueryObbCacheModel;
  f32 mQueryObbCacheFatBoxCenterX;
  f32 mQueryObbCacheFatBoxCenterY;
  f32 mQueryObbCacheFatBoxCenterZ;
  f32 mQueryObbCacheFatBoxExtentsX;
  f32 mQueryObbCacheFatBoxExtentsY;
  f32 mQueryObbCacheFatBoxExtentsZ;
  f32 mQueryObbCacheFatBoxRot00;
  u8 pad_71C[12];
  f32 mQueryObbCacheFatBoxRot11;
  u8 pad_72C[12];
  f32 mQueryObbCacheFatBoxRot22;
  f32 mQueryObbCacheFatCoeff;
  u32 mQueryLssCacheTouchedPrimitives;
  u32 mQueryLssCacheModel;
  f32 mQueryLssCachePreviousP0X;
  f32 mQueryLssCachePreviousP0Y;
  f32 mQueryLssCachePreviousP0Z;
  f32 mQueryLssCachePreviousP1X;
  f32 mQueryLssCachePreviousP1Y;
  f32 mQueryLssCachePreviousP1Z;
  f32 mQueryLssCachePreviousRadius;
  f32 mQueryLssCacheFatCoeff;
  u8 pad_768[32];
};

#endif
