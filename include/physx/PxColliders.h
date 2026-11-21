// The OPCODE collider family: a base, an abstract collider with a destructor body the derived destructors call,
// and the concrete colliders. Four of them report "Temporal coherence only works with First contact mode!".
#ifndef PHYSX_PXCOLLIDERS_H
#define PHYSX_PXCOLLIDERS_H

#include "physx/px_types.h"

// PxCollider: the collider base.
class PxCollider {
public:
    virtual ~PxCollider();
    virtual char* validateSettings() = 0;
    virtual void initQuery();

  u32 mFlags;
  u32 mCurrentModel;   // zeroed by the constructor
  u32 mIMesh;   // zeroed by the constructor
};

// PxVolumeCollider: the abstract collider, derived from PxCollider.
class PxVolumeCollider : public PxCollider {
public:
    virtual ~PxVolumeCollider() = 0;  // has a body (the derived destructors call it)
    virtual char* validateSettings();
    virtual void initQuery();

  u32 mTouchedPrimitives;
  u8 pad_14[24];
  u32 mNbVolumeBVTests;
  u32 mNbVolumePrimTests;
};

// PxAABBCollider: derived from PxVolumeCollider.
class PxAABBCollider : public PxVolumeCollider {
public:
    virtual ~PxAABBCollider();
};

// PxHybridAABBCollider: derived from PxAABBCollider.
class PxHybridAABBCollider : public PxAABBCollider {
public:
    virtual ~PxHybridAABBCollider();
};

// PxLSSCollider: derived from PxVolumeCollider.
class PxLSSCollider : public PxVolumeCollider {
public:
    virtual ~PxLSSCollider();
};

// PxHybridLSSCollider: derived from PxLSSCollider.
class PxHybridLSSCollider : public PxLSSCollider {
public:
    virtual ~PxHybridLSSCollider();
};

// PxOBBCollider: derived from PxVolumeCollider.
class PxOBBCollider : public PxVolumeCollider {
public:
    virtual ~PxOBBCollider();
    virtual char* validateSettings();

  u8 pad_34[252];
  u8 mFullBoxBoxTest;
  u8 pad_131[15];
  u32 mObbCacheIndex;
};

// PxHybridOBBCollider: derived from PxOBBCollider.
class PxHybridOBBCollider : public PxOBBCollider {
public:
    virtual ~PxHybridOBBCollider();
};

// PxPlanesCollider: derived from PxVolumeCollider.
class PxPlanesCollider : public PxVolumeCollider {
public:
    virtual ~PxPlanesCollider();
    virtual char* validateSettings();

  u32 mNbPlanes;
  u32 mPlanes;
};

// PxHybridPlanesCollider: derived from PxPlanesCollider.
class PxHybridPlanesCollider : public PxPlanesCollider {
public:
    virtual ~PxHybridPlanesCollider();
};

// PxRayCollider: derived from PxCollider.
class PxRayCollider : public PxCollider {
public:
    virtual ~PxRayCollider();
    virtual char* validateSettings();

  u8 pad_10[76];
  u32 mStabbedFaces;
  u32 mNbRayBVTests;
  u32 mNbRayPrimTests;
  u32 mNbIntersections;
  u8 pad_6C[24];
  f32 mMaxDist;
  f32 mGeomEpsilon;
  u8 mClosestHit;
  u8 mCulling;
  u8 pad_8E[2];
};

// PxHybridRayCollider: derived from PxRayCollider.
class PxHybridRayCollider : public PxRayCollider {
public:
    virtual ~PxHybridRayCollider();
};

// PxSphereCollider: derived from PxVolumeCollider.
class PxSphereCollider : public PxVolumeCollider {
public:
    virtual ~PxSphereCollider();

  f32 mCenterX;
  f32 mCenterY;
  f32 mCenterZ;
  f32 mRadius2;
};

// PxHybridSphereCollider: derived from PxSphereCollider.
class PxHybridSphereCollider : public PxSphereCollider {
public:
    virtual ~PxHybridSphereCollider();
};

// PxAABBTreeCollider: derived from PxCollider.
class PxAABBTreeCollider : public PxCollider {
public:
    virtual ~PxAABBTreeCollider();
    virtual char* validateSettings();

  u8 pad_10[16];
  u32 mIMesh0;
  u32 mIMesh1;
  u32 mNbBVBVTests;
  u32 mNbPrimPrimTests;
  u32 mNbBVPrimTests;
  u8 pad_34[220];
  u8 mFullBoxBoxTest;
  u8 mFullPrimBoxTest;
  u8 pad_112[2];
};

#endif
