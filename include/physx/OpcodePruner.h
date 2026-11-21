// OPCODE pruning: the pruning pool, the pruner family (vtables Pruner, StaticPruner,
// DynamicPruner, DynamicPruner2), the loose octree and the tree builder the static pruner refits with.
// 2.4.1 passes one more first argument to every query slot (sPxPruningTemps), so those slots carry their own
// mangled names.
#ifndef PHYSX_OPCODEPRUNER_H
#define PHYSX_OPCODEPRUNER_H

#include "physx/IceCore.h"
#include "physx/IceMaths.h"
#include "physx/PxPruner.h"
#include "physx/OpcodeAABBTree.h"
#include "physx/OpcodeCollider.h"

// The scratch object every query slot gets first (PruningEngine::Cull passes it on). The static pruner's
// overlaps take collider caches from it, the dynamic pruner's cull its lists.
struct sPxPruningTemps {
  IceCore::ContainerSizeT mTouchedLeaves; // the tree leaves the static pruner's ray stab touches
  Opcode::SphereCache mSphereCache;     // sphere collider cache
  Opcode::AABBCache mAABBCache;       // AABB collider cache
  Opcode::OBBCache mOBBCache;        // OBB collider cache
  Opcode::LSSCache mLSSCache;        // LSS collider cache
  IceCore::ContainerSizeT mPlaneCutObjects; // octree objects of the cells the planes cut (TestAgainstPlanes)
  IceCore::ContainerSizeT mPlaneInsideObjects; // octree objects of the cells inside every plane
};

namespace Opcode {

class Prunable;
class OctreeObject;
class OctreeCell;
class Pruner;

// Cull results: the objects, bit 0 set on those of a box the planes cut (when the caller asks).
class CulledObjects : public IceCore::ContainerSizeT {
public:
    void AddCrossing(Prunable* object, u8 crossing)
    {
        if (mCurNbEntries == mMaxNbEntries) {
            Resize(1);
        }
        mEntries[mCurNbEntries++] = (unsigned long)object | crossing;
    }
};
class PrunedObjects : public IceCore::ContainerSizeT {};

typedef bool (*StabCallback)(Prunable* object, void* userData);

// Embedded in Prunable.
class OctreeObject {
public:
    OctreeObject();
    virtual ~OctreeObject();

  Prunable* mOwner;
  OctreeObject* mPrev; // previous object of the same cell
  OctreeObject* mNext; // next object of the same cell
  OctreeCell* mCell;   // the cell holding it; 0 outside the octree
};

// Prunable::mFlags bits (the PruningFlag argument of Enable / Disable / Flip / Set).
enum PruningFlag {
    PRUNING_FLAG_1 = 1,         // skipped by culls without their flag 1
    PRUNING_FLAG_WORLD_BOX = 2, // world box up to date (ComputeWorldAABB); Enable / Disable / Flip refuse it
};

// The object callbacks: the one the octree asks for an object's bounding sphere (the Prunable as void*), and the
// user's three (matrix, sphere, world box of the user data) the scene installs.
typedef void* (*PrunableMatrixCallback)(void* user);
typedef void (*PrunableSphereCallback)(void* user, IceMaths::Sphere& sphere);
typedef void (*PrunableAABBCallback)(void* user, IceMaths::AABB& box);

// The user data is declared before the first virtual, so the vptr follows it.
class Prunable : public IceCore::Allocateable {
public:
    Prunable();

  void* mUserData; // handed to the user's callbacks

    virtual ~Prunable();
    virtual bool Enable(PruningFlag flag);
    virtual bool Disable(PruningFlag flag);
    virtual bool Flip(PruningFlag flag);
    virtual bool Set(PruningFlag flag, bool on);
    virtual bool OnModifiedFlag(); // called after every flag change; true

    const IceMaths::AABB* GetWorldAABB();
    void ComputeWorldAABB(IceMaths::AABB& box); // sets bit 1 of mFlags
    bool SetPrunerIndex(int index);
    bool RemoveFromPruner();

  u32 mFlags;        // bit 0: skipped by culls without flag 1; bit 1: world box up to date
  OctreeObject mOctreeObject;
  Pruner* mPruner;    // the pruner holding it (PruningEngine::AddObject)
  u32 mGroups;       // ANDed with the stab mask; -1 in the ctor
  u16 mHandle;       // index into the pool's world boxes; 0xFFFF: none
  u8 mPrunerIndex;   // which of the engine's four pruners (PruningEngine::CreatePruner's type)
  u8 mPruningSection;         // 2: kept out of the octree
};

// The cells of LinearLooseOctree.
class OctreeCell : public IceCore::Allocateable {
public:
    OctreeCell()
        : mNbObjects(0), mFirst(0)
    {
    }
    ~OctreeCell() {}

    // Every object of the cell.
    void Dump(IceCore::ContainerSizeT& objects) const
    {
        for (OctreeObject* cur = mFirst; cur; cur = cur->mNext) {
            objects.Add((unsigned long)cur);
        }
    }

  IceMaths::AABB mBox; // loose bounds
  udword mNbObjects;
  OctreeObject* mFirst;
};

// Walk callback: parent is 0 for the root; false skips the cell's children.
typedef bool (*OctreeWalkCallback)(OctreeCell* parent, OctreeCell* current, void* userData);

class LinearLooseOctree : public IceCore::Allocateable {
public:
    LinearLooseOctree();
    ~LinearLooseOctree();

    bool Release();
    bool Init(udword depth, const IceMaths::AABB& box);
    bool Walk(OctreeWalkCallback callback, void* userData) const;
    void _Walk(udword index, OctreeCell* parent, OctreeWalkCallback callback, void* userData) const;
    void _InitCell(udword index, const IceMaths::AABB& box);
    bool AddObject(OctreeObject& object, const IceMaths::AABB* box); // box 0: the object's sphere callback
    bool RemoveObject(OctreeObject& object);
    bool UpdateObject(OctreeObject& object);
    void TestAgainstPlanes(const IceMaths::Plane* planes, udword nbPlanes, IceCore::ContainerSizeT& cut,
                           IceCore::ContainerSizeT& inside);

    udword GetNbObjects() const { return mCells ? mCells[0].mNbObjects : 0; }

  IceMaths::AABB mBox;   // as given to Init
  IceMaths::Point mGridOffset; // minus the min corner of the cube around mBox (Init)
  f32 mCellSizes[8];      // the cube's width at each level (halved per level)
  udword mDepth;
  udword mNbCells;
  OctreeCell* mCells;
};

// Base of the tree builders.
class AABBTreeBuilder : public IceCore::Allocateable {
public:
    AABBTreeBuilder()
        : mLimit(1), mRules(0x7FFFFFFF), mClampValue(0.0f), mClampAxis(-1), mInflate(0.0f), mNodeBase(0), mCount(0), mNbInvalidSplits(0)
    {
    }
    virtual ~AABBTreeBuilder() {}
    virtual bool ComputeGlobalBox(const udword* primitives, udword nbPrims, IceMaths::AABB& globalBox) const = 0;
    virtual f32 GetSplittingValue(udword index, udword axis) const = 0;
    virtual f32 GetSplittingValue(const udword* primitives, udword nbPrims, const IceMaths::AABB& globalBox,
                                  udword axis) const
    {
        return globalBox.GetCenter(axis);
    }
    virtual BOOL ValidateSubdivision(const udword* primitives, udword nbPrims, const IceMaths::AABB& globalBox)
    {
        if (nbPrims <= mLimit) {
            return FALSE;
        }
        return TRUE;
    }

  udword mLimit;
  udword mRules;
  f32 mClampValue;
  udword mClampAxis; // the clamped axis, 0xFFFFFFFF for none
  f32 mInflate;
  udword mNbPrimitives;
  void* mNodeBase;        // the node pool of a complete tree (AABBTree::Build), 0 otherwise
  IceMaths::AABB mRootBox; // the root's box (kept from the first node)
  u8 mbFirstNode;
  udword mCount;         // nodes so far
  udword mNbInvalidSplits;         // invalid splits
};

// The builder over an array of boxes.
class AABBTreeOfAABBsBuilder : public AABBTreeBuilder {
public:
    AABBTreeOfAABBsBuilder()
        : mAABBArray(0)
    {
    }
    virtual bool ComputeGlobalBox(const udword* primitives, udword nbPrims, IceMaths::AABB& globalBox) const;
    virtual f32 GetSplittingValue(udword index, udword axis) const;

  const IceMaths::AABB* mAABBArray;
};

// The objects sit in three runs by Prunable::mPruningSection: mNbObjects of 0, then section 1, then the others,
// each run's world boxes and objects at the same indices.
class PruningPool : public IceCore::Allocateable {
public:
    PruningPool();
    ~PruningPool();
    bool Init(udword nb); // the arrays for nb objects, the old ones freed
    bool Resize();        // twice the room (4 at first) when full
    bool AddObject(Prunable& object);
    void RemoveObject(Prunable& object);
    udword GetNbActiveObjects() const { return mNbObjects + mNbSingleObjects; } // runs 0 and 1

    const IceMaths::AABB* GetWorldAABB(Prunable& object)
    {
        if (object.mHandle == 0xFFFF) {
            return 0;
        }
        if (!(object.mFlags & 2)) {
            object.ComputeWorldAABB(mWorldBoxes[object.mHandle]);
        }
        return &mWorldBoxes[object.mHandle];
    }

  udword mNbObjects;   // the first two counts add up to the objects inserts
  udword mNbSingleObjects;
  udword mNbCompoundObjects;
  u16 mNbTotalObjects;
  u16 mCapacity;
  IceMaths::AABB* mWorldBoxes;
  Prunable** mObjects;
};

// The pruner base.
class Pruner : public PruningPool {
public:
    Pruner();
    virtual ~Pruner();
    virtual bool AddObject(Prunable& object) { return PruningPool::AddObject(object); }
    virtual bool RemoveObject(Prunable& object)
    {
        mSignature.mUpdateCount++;
        PruningPool::RemoveObject(object);
        return true;
    }
    virtual bool UpdateObject(Prunable& object);
    virtual void InitSharedArrays(udword, udword) {}
    virtual void Commit() {}
    virtual bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
                      udword flags, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Ray& ray, f32 maxDist,
                      bool firstContact, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
                      f32 maxDist, udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, bool firstContact,
                         udword groups);

  IceMaths::AABB mWorldBox;  // set empty by the ctor; replaces the octree bounds when valid
  PrunerSignature mSignature; // counts updates and removals
};

// The pruner over an AABB tree.
class StaticPruner : public Pruner {
public:
    StaticPruner();
    virtual ~StaticPruner();
    virtual bool AddObject(Prunable& object);
    virtual bool RemoveObject(Prunable& object);
    virtual bool UpdateObject(Prunable& object);
    virtual void InitSharedArrays(udword, udword);
    virtual void Commit();
    virtual bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
                      udword flags, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Ray& ray, f32 maxDist,
                      bool firstContact, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
                      f32 maxDist, udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, bool firstContact,
                         udword groups);

    bool BuildAABBTree(); // the tree over the world boxes of the first two runs

  AABBTree* mAABBTree;
};

// The dynamic pruner's own container of objects.
class DynamicPruner2Objects : public IceCore::ContainerSizeT {};

// The static pruner refitted before every query.
class DynamicPruner2 : public StaticPruner {
public:
    DynamicPruner2();
    virtual ~DynamicPruner2();
    virtual bool UpdateObject(Prunable& object);
    virtual void Commit();
    virtual bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
                      udword flags, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Ray& ray, f32 maxDist,
                      bool firstContact, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
                      f32 maxDist, udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, bool firstContact,
                         udword groups);

    void Refit();

  DynamicPruner2Objects mMovedObjects;
};

// The pruner over a loose octree.
class DynamicPruner : public Pruner {
public:
    DynamicPruner();
    virtual ~DynamicPruner();
    virtual bool AddObject(Prunable& object);
    virtual bool RemoveObject(Prunable& object);
    virtual bool UpdateObject(Prunable& object);
    virtual void Commit();
    virtual bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
                      udword flags, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Ray& ray, f32 maxDist,
                      bool firstContact, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
                      f32 maxDist, udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, bool firstContact,
                         udword groups);

    bool BuildOctree();

  LinearLooseOctree* mOctree;
};

// The pruner without a structure: every query tests every object of the pool.
class FreePruner : public Pruner {
public:
    FreePruner();
    virtual ~FreePruner();
    virtual bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
                      udword flags, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Ray& ray, f32 maxDist,
                      bool firstContact, udword groups);
    virtual bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
                      f32 maxDist, udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, bool firstContact,
                         udword groups);
    virtual bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, bool firstContact,
                         udword groups);
};

// The four pruners of a scene, one per Prunable::mPrunerIndex, made on first use.
class PruningEngine : public IceCore::Allocateable {
public:
    PruningEngine();
    ~PruningEngine();

    Pruner* CreatePruner(int type); // 0 static, 1 dynamic (octree), 2 free, 3 dynamic (refitted tree)

    // The queries ask every pruner of prunerMask (bit i: mPruners[i]); the first argument goes to their slots.
    bool Cull(sPxPruningTemps& temps, CulledObjects& objects, const IceMaths::Plane* planes, udword nbPlanes,
              int cullFlagged, bool markCrossing, udword prunerMask, udword groups);
    bool Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const IceMaths::Ray& ray,
              udword prunerMask, f32 maxDist, udword groups);
    bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::Sphere& sphere, udword prunerMask,
                 bool firstContact, udword groups);
    bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::AABB& box, udword prunerMask,
                 bool firstContact, udword groups);
    bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::OBB& box, udword prunerMask,
                 bool firstContact, udword groups);
    bool Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const IceMaths::LSS& capsule, udword prunerMask,
                 bool firstContact, udword groups);
    bool AddObject(Prunable& object);
    bool RemoveObject(Prunable& object);
    bool UpdateObject(Prunable& object)
    {
        if (object.mHandle == 0xFFFF) {
            return false;
        }
        if (object.mPrunerIndex >= 4) {
            return false;
        }
        object.mFlags &= ~PRUNING_FLAG_WORLD_BOX;
        return mPruners[object.mPrunerIndex]->UpdateObject(object);
    }

  u32 mbCullPrecise;
  IceMaths::AABB mWorldBox; // set empty by the ctor; given to every pruner it adds to while valid
  Pruner* mPruners[4];
};

} // namespace Opcode

#endif
