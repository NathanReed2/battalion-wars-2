// A family of collision query classes: a base and four derived classes.
#ifndef PHYSX_PXPRUNER_H
#define PHYSX_PXPRUNER_H

#include "physx/px_types.h"

// A signature handle and its update count.
struct PrunerSignature {
    PrunerSignature();  // registers with the signature manager
    ~PrunerSignature();

    u32 mHandle;        // the signature (the manager's handle)
    u32 mUpdateCount;        // 0 by the constructor
};

// Non-polymorphic first base: the derived class's table pointer follows it.
struct PxPruningPool {
    ~PxPruningPool();
  u32 mNbObjects;
  u32 mNbSingleObjects;
  u32 mNbCompoundObjects;
  u16 mNbTotalObjects;
  u16 mCapacity;
  u32 mWorldBoxes;
  u32 mObjects;
};

// PxPruner: the base.
class PxPruner : public PxPruningPool {
public:
    virtual ~PxPruner();
    virtual bool addObject(void*);
    virtual bool removeObject(int);
    virtual bool updateObject(void*);
    virtual void initSharedArrays();
    virtual void commit();
    virtual bool overlapBounds(int, void*, void*, int, int, int);  // param 3: an array of four-f32 entries
    virtual bool stab(void*, void*, void*, int, int, f32);  // param 3: three f32
    virtual bool overlapOBB(void*, int, int, void*, int, f32);
    virtual bool overlapCapsule(int, void*, void*, int, int);  // param 3: its f32 at 0xC read
    virtual bool cull(int, void*, void*, int, int);  // param 3: six f32
    virtual bool stabWithCallback(int, void*, void*, int, int);  // param 3: blocks at 0 / 0xC / 0x18 passed to a helper
    virtual bool overlapSphere(int, void*, void*, int, int);  // param 3: its f32 at 0x18 read

  f32 mWorldBoxMinX;
  f32 mWorldBoxMinY;
  f32 mWorldBoxMinZ;
  f32 mWorldBoxMaxX;
  f32 mWorldBoxMaxY;
  f32 mWorldBoxMaxZ;
  PrunerSignature mSignature;
};

// PxDynamicPruner: derived from PxPruner.
class PxDynamicPruner : public PxPruner {
public:
    virtual ~PxDynamicPruner();
    virtual bool addObject(void*);
    virtual bool removeObject(int);
    virtual bool updateObject(void*);
    virtual void commit();  // returns this
    virtual bool overlapBounds(int, void*, void*, int, int, int);
    virtual bool stab(void*, void*, void*, int, int, f32);
    virtual bool overlapOBB(void*, int, int, void*, int, f32);
    virtual bool overlapCapsule(int, void*, void*, int, int);
    virtual bool cull(int, void*, void*, int, int);
    virtual bool stabWithCallback(int, void*, void*, int, int);
    virtual bool overlapSphere(int, void*, void*, int, int);

  u32 mOctree;
};

// PxFreePruner: derived from PxPruner.
class PxFreePruner : public PxPruner {
public:
    virtual ~PxFreePruner();
    virtual bool overlapBounds(int, void*, void*, int, int, int);
    virtual bool stab(void*, void*, void*, int, int, f32);
    virtual bool overlapOBB(void*, int, int, void*, int, f32);
    virtual bool overlapCapsule(int, void*, void*, int, int);
    virtual bool cull(int, void*, void*, int, int);
    virtual bool stabWithCallback(int, void*, void*, int, int);
    virtual bool overlapSphere(int, void*, void*, int, int);
};

// PxStaticPruner: derived from PxPruner.
class PxStaticPruner : public PxPruner {
public:
    virtual ~PxStaticPruner();
    virtual bool addObject(void*);
    virtual bool removeObject(int);
    virtual bool updateObject(void*);
    virtual void initSharedArrays();
    virtual void commit();  // returns this
    virtual bool overlapBounds(int, void*, void*, int, int, int);
    virtual bool stab(void*, void*, void*, int, int, f32);
    virtual bool overlapOBB(void*, int, int, void*, int, f32);
    virtual bool overlapCapsule(int, void*, void*, int, int);
    virtual bool cull(int, void*, void*, int, int);
    virtual bool stabWithCallback(int, void*, void*, int, int);
    virtual bool overlapSphere(int, void*, void*, int, int);

  u32 mAABBTree;
};

// PxDynamicPruner2: derived from PxStaticPruner.
class PxDynamicPruner2 : public PxStaticPruner {
public:
    virtual ~PxDynamicPruner2();
    virtual bool updateObject(void*);
    virtual void commit();
    virtual bool overlapBounds(int, void*, void*, int, int, int);
    virtual bool stab(void*, void*, void*, int, int, f32);
    virtual bool overlapOBB(void*, int, int, void*, int, f32);
    virtual bool overlapCapsule(int, void*, void*, int, int);
    virtual bool cull(int, void*, void*, int, int);
    virtual bool stabWithCallback(int, void*, void*, int, int);
    virtual bool overlapSphere(int, void*, void*, int, int);

  u8 pad_40[16];
};

#endif
