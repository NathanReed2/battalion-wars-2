// IceStaticPruner: OPCODE's static pruner.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// ---- StaticPruner ----

StaticPruner::StaticPruner()
    : mAABBTree(0)
{
}

StaticPruner::~StaticPruner()
{
    if (mAABBTree) {
        delete mAABBTree;
        mAABBTree = 0;
    }
}

void StaticPruner::InitSharedArrays(udword, udword) {}

bool StaticPruner::BuildAABBTree()
{
    if (mAABBTree) {
        delete mAABBTree;
        mAABBTree = 0;
    }

    udword nb = mNbObjects + mNbSingleObjects;
    if (!nb) {
        return true;
    }

    mAABBTree = new ((IceCore::MemoryType)0x18) AABBTree;
    if (!mAABBTree) {
        return false;
    }

    Prunable** objects = mObjects;
    for (udword i = 0; i < nb; i++) {
        GetWorldAABB(**objects++);
    }

    AABBTreeOfAABBsBuilder builder;
    builder.mNbPrimitives = nb;
    builder.mAABBArray = mWorldBoxes;
    builder.mRules = 2;
    builder.mLimit = 1;
    return mAABBTree->Build(&builder);
}

void StaticPruner::Commit()
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
}

bool StaticPruner::AddObject(Prunable& object)
{
    if (mAABBTree) {
        delete mAABBTree;
        mAABBTree = 0;
    }
    return PruningPool::AddObject(object);
}

bool StaticPruner::RemoveObject(Prunable& object)
{
    if (mAABBTree) {
        delete mAABBTree;
        mAABBTree = 0;
    }
    mSignature.mUpdateCount++;
    PruningPool::RemoveObject(object);
    return true;
}

bool StaticPruner::UpdateObject(Prunable& object)
{
    if (mAABBTree) {
        delete mAABBTree;
        mAABBTree = 0;
    }
    mSignature.mUpdateCount++;
    return true;
}

// What the static pruner's cull hands its tree walk.
struct sPxStaticCullQuery {
  CulledObjects* mObjects;
  Prunable** mPool;
  udword mCullFlagged;
  udword mFlag4;
  const Plane* mPlanes;
  udword mNbPlanes;
  u8 mMarkCrossing;
};

static void staticCullLeaf(udword nbPrims, const udword* primitives, BOOL partial, void* userData);

bool StaticPruner::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes,
                        udword flags, udword groups)
{
    udword cullFlagged = flags & 1;
    udword flag4 = flags & 4;
    u8 markCrossing = (flags >> 1) & 1;
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    sPxStaticCullQuery cull;
    cull.mObjects = &objects;
    cull.mPool = mObjects;
    cull.mCullFlagged = cullFlagged;
    cull.mFlag4 = flag4;
    cull.mPlanes = planes;
    cull.mNbPlanes = nbPlanes;
    cull.mMarkCrossing = markCrossing;
    mAABBTree->TestAgainstPlanes(planes, (1 << nbPlanes) - 1, staticCullLeaf, &cull);
    return true;
}

// Tree walk callback of StaticPruner::Cull: the leaf's objects (bit 0 set on those of a leaf the planes cut when
// asked); objects with flag bit 0 only when the cull takes them.
static void staticCullLeaf(udword nbPrims, const udword* primitives, BOOL partial, void* userData)
{
    sPxStaticCullQuery& cull = *(sPxStaticCullQuery*)userData;
    CulledObjects& objects = *cull.mObjects;
    Prunable** pool = cull.mPool;
    if (partial) {
        while (nbPrims--) {
            Prunable* object = pool[*primitives++];
            if (cull.mCullFlagged || !(object->mFlags & 1)) {
                objects.AddCrossing(object, cull.mMarkCrossing);
            }
        }
    } else if (cull.mCullFlagged) {
        while (nbPrims--) {
            objects.Add((unsigned long)pool[*primitives++]);
        }
    } else {
        while (nbPrims--) {
            Prunable* object = pool[*primitives++];
            if (!(object->mFlags & 1)) {
                objects.Add((unsigned long)object);
            }
        }
    }
}

// The objects of the touched leaves' indices whose groups meet the mask.
extern "C" void DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(StaticPruner* pruner, const IceCore::ContainerSizeT& touched, PrunedObjects& objects,
                            udword groups)
{
    udword nb = touched.GetNbEntries();
    const unsigned long* indices = touched.mEntries;
    Prunable** pool = pruner->mObjects;
    while (nb--) {
        Prunable* object = pool[*indices++];
        if (object->mGroups & groups) {
            objects.Add((unsigned long)object);
        }
    }
}

bool StaticPruner::Stab(sPxPruningTemps& temps, PrunedObjects& objects, const Ray& ray, f32 maxDist, bool firstContact,
                        udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    temps.mTouchedLeaves.Reset();
    {
        RayCollider collider;
        collider.SetFirstContact(firstContact);
        collider.SetMaxDist(maxDist);
        collider.SetTemporalCoherence(false);
        collider.Collide(ray, mAABBTree, temps.mTouchedLeaves);
    }
    DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(this, temps.mTouchedLeaves, objects, groups);
    return true;
}

bool StaticPruner::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray, f32 maxDist,
                        udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    temps.mTouchedLeaves.Reset();
    {
        RayCollider collider;
        collider.SetFirstContact(false);
        collider.SetMaxDist(maxDist);
        collider.SetTemporalCoherence(false);
        collider.Collide(ray, mAABBTree, temps.mTouchedLeaves);
    }
    udword nb = temps.mTouchedLeaves.GetNbEntries();
    const unsigned long* indices = temps.mTouchedLeaves.mEntries;
    Prunable** pool = mObjects;
    while (nb--) {
        Prunable* object = pool[*indices++];
        if ((object->mGroups & groups) && !callback(object, userData)) {
            return true;
        }
    }
    return true;
}

bool StaticPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, bool firstContact,
                           udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    SphereCache& cache = temps.mSphereCache;
    SphereCollider collider;
    collider.SetFirstContact(firstContact);
    collider.SetTemporalCoherence(false);
    collider.Collide(cache, sphere, mAABBTree);
    DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(this, temps.mTouchedLeaves, objects, groups);
    return true;
}

// a query box from an AABB
static inline void setFromBox(CollisionAABB& query, const AABB& box)
{
    box.GetCenter(query.mCenter);
    box.GetExtents(query.mExtents);
}

bool StaticPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, bool firstContact, udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    AABBCache& cache = temps.mAABBCache;
    AABBCollider collider;
    collider.SetFirstContact(firstContact);
    collider.SetTemporalCoherence(false);
    CollisionAABB cbox;
    setFromBox(cbox, box);
    collider.Collide(cache, cbox, mAABBTree);
    DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(this, temps.mTouchedLeaves, objects, groups);
    return true;
}

bool StaticPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, bool firstContact, udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    OBBCache& cache = temps.mOBBCache;
    OBBCollider collider;
    collider.SetFirstContact(firstContact);
    collider.SetTemporalCoherence(false);
    collider.Collide(cache, box, mAABBTree);
    DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(this, temps.mTouchedLeaves, objects, groups);
    return true;
}

bool StaticPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, bool firstContact,
                           udword groups)
{
    if (!mAABBTree) {
        BuildAABBTree();
    }
    if (!mAABBTree) {
        return false;
    }
    LSSCache& cache = temps.mLSSCache;
    LSSCollider collider;
    collider.SetFirstContact(firstContact);
    collider.SetTemporalCoherence(false);
    collider.Collide(cache, capsule, mAABBTree);
    DumpTouchedEntities__Q26Opcode12StaticPrunerFRCQ27IceCore9ContainerRQ26Opcode13PrunedObjectsUi(this, temps.mTouchedLeaves, objects, groups);
    return true;
}
