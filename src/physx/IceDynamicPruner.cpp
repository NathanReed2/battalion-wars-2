// IceDynamicPruner: OPCODE's dynamic pruner: the loose-octree queries.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

// ---- DynamicPruner ----

DynamicPruner::DynamicPruner()
    : mOctree(0)
{
}

DynamicPruner::~DynamicPruner()
{
    if (mOctree) {
        delete mOctree;
        mOctree = 0;
    }
}

bool DynamicPruner::BuildOctree()
{
    if (mOctree) {
        delete mOctree;
        mOctree = 0;
    }

    udword nb = GetNbActiveObjects();
    if (!nb) {
        return true;
    }
    Prunable** objects = mObjects;

    mOctree = new (IceCore::MEMORY_UNK_12) LinearLooseOctree;
    if (!mOctree) {
        return false;
    }

    AABB box;
    box.SetEmpty();
    for (udword i = 0; i < nb; i++) {
        box.Add(*GetWorldAABB(*objects[i]));
    }
    if (mWorldBox.IsValid()) {
        box = mWorldBox;
    }
    mOctree->Init(5, box);

    for (udword i = 0; i < nb; i++) {
        mOctree->AddObject(objects[i]->mOctreeObject, 0);
    }
    return true;
}

void DynamicPruner::Commit()
{
    if (!mOctree) {
        BuildOctree();
    }
}

bool DynamicPruner::AddObject(Prunable& object)
{
    if (mOctree && (int)object.mPruningSection != 2) {
        mOctree->AddObject(object.mOctreeObject, 0);
    }
    return PruningPool::AddObject(object);
}

bool DynamicPruner::RemoveObject(Prunable& object)
{
    if (mOctree) {
        mOctree->RemoveObject(object.mOctreeObject);
        if (!mOctree->GetNbObjects()) {
            if (mOctree) {
                delete mOctree;
                mOctree = 0;
            }
        }
    }
    mSignature.mUpdateCount++;
    PruningPool::RemoveObject(object);
    return true;
}

bool DynamicPruner::UpdateObject(Prunable& object)
{
    mSignature.mUpdateCount++;
    GetWorldAABB(object);
    if (mOctree && (int)object.mPruningSection != 2) {
        mOctree->UpdateObject(object.mOctreeObject);
    }
    return true;
}

bool DynamicPruner::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes,
                         udword flags, udword groups)
{
    udword planeMask;
    udword cullFlagged;
    udword markCrossing;
    cullFlagged = flags & 1;
    markCrossing = flags & 2;
    IceCore::ContainerSizeT& cut = temps.mPlaneCutObjects;
    IceCore::ContainerSizeT& inside = temps.mPlaneInsideObjects;

    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    cut.Reset();
    inside.Reset();
    mOctree->TestAgainstPlanes(planes, nbPlanes, cut, inside);

    // Objects of the cells the planes cut: test their own boxes.
    udword nbCut = cut.GetNbEntries();
    planeMask = (1 << nbPlanes) - 1;
    for (udword i = 0; i < nbCut; i++) {
        Prunable* object = ((OctreeObject*)cut.GetEntry(i))->mOwner;
        if (!cullFlagged && (object->mFlags & 1)) {
            continue;
        }
        udword outClipMask;
        if (!planesAABBOverlap(*GetWorldAABB(*object), outClipMask, planeMask, planes)) {
            continue;
        }
        if (markCrossing) {
            bool crossing = outClipMask != 0;
            objects.Add((unsigned long)object | crossing); // bit 0: the box crosses a plane
        } else {
            objects.Add((unsigned long)object);
        }
    }

    // Objects of the cells inside every plane.
    udword nbInside = inside.GetNbEntries();
    for (udword i = 0; i < nbInside; i++) {
        Prunable* object = ((OctreeObject*)inside.GetEntry(i))->mOwner;
        if (!cullFlagged && (object->mFlags & 1)) {
            continue;
        }
        objects.Add((unsigned long)object);
    }
    return true;
}

// What the octree stab walks carry down the cells.
struct sPxOctreeSegmentStab {
  udword mNbCells;
  OctreeCell* mCells;
  Segment mSegment;
  PrunedObjects* mObjects; // 0: report to mCallback
  StabCallback mCallback;
  void* mUserData;
  udword mGroups;
  DynamicPruner* mPruner;
};

struct sPxOctreeRayStab {
  udword mNbCells;
  OctreeCell* mCells;
  Ray mRay;
  PrunedObjects* mObjects;
  StabCallback mCallback;
  void* mUserData;
  udword mGroups;
  DynamicPruner* mPruner;
};

static void octreeStabSegment(udword index, const sPxOctreeSegmentStab& stab)
{
    if (index >= stab.mNbCells) {
        return;
    }
    OctreeCell* cell = &stab.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!Ctc::SegmentAABB(stab.mSegment, cell->mBox.mMin, cell->mBox.mMax)) {
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & stab.mGroups)) {
            continue;
        }
        const AABB* box = stab.mPruner->GetWorldAABB(*object);
        if (!Ctc::SegmentAABB(stab.mSegment, box->mMin, box->mMax)) {
            continue;
        }
        if (stab.mObjects) {
            stab.mObjects->Add((unsigned long)object);
        } else if (!stab.mCallback(object, stab.mUserData)) {
            return;
        }
    }

    for (udword i = 1; i <= 8; i++) {
        octreeStabSegment(index * 8 + i, stab);
    }
}

static void octreeStabRay(udword index, const sPxOctreeRayStab& stab)
{
    if (index >= stab.mNbCells) {
        return;
    }
    OctreeCell* cell = &stab.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!Ctc::RayAABB(stab.mRay, cell->mBox.mMin, cell->mBox.mMax)) {
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & stab.mGroups)) {
            continue;
        }
        const AABB* box = stab.mPruner->GetWorldAABB(*object);
        if (!Ctc::RayAABB(stab.mRay, box->mMin, box->mMax)) {
            continue;
        }
        if (stab.mObjects) {
            stab.mObjects->Add((unsigned long)object);
        } else if (!stab.mCallback(object, stab.mUserData)) {
            return;
        }
    }

    for (udword i = 1; i <= 8; i++) {
        octreeStabRay(index * 8 + i, stab);
    }
}

bool DynamicPruner::Stab(sPxPruningTemps& temps, PrunedObjects& objects, const Ray& ray, f32 maxDist, bool firstContact,
                         udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    if (3.402823466e+38f == maxDist) {
        sPxOctreeRayStab stab;
        stab.mNbCells = mOctree->mNbCells;
        stab.mCells = mOctree->mCells;
        stab.mRay = ray;
        stab.mGroups = groups;
        stab.mPruner = this;
        stab.mObjects = &objects;
        stab.mCallback = 0;
        octreeStabRay(0, stab);
    } else {
        sPxOctreeSegmentStab stab;
        stab.mNbCells = mOctree->mNbCells;
        stab.mCells = mOctree->mCells;
        Point delta = ray.mDir * maxDist;
        Segment segment(ray.mOrig, ray.mOrig + delta);
        stab.mSegment = segment;
        stab.mGroups = groups;
        stab.mPruner = this;
        stab.mObjects = &objects;
        stab.mCallback = 0;
        octreeStabSegment(0, stab);
    }
    return true;
}

bool DynamicPruner::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray, f32 maxDist,
                         udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    if (3.402823466e+38f == maxDist) {
        sPxOctreeRayStab stab;
        stab.mNbCells = mOctree->mNbCells;
        stab.mCells = mOctree->mCells;
        stab.mRay = ray;
        stab.mGroups = groups;
        stab.mPruner = this;
        stab.mObjects = 0;
        stab.mCallback = callback;
        stab.mUserData = userData;
        octreeStabRay(0, stab);
    } else {
        sPxOctreeSegmentStab stab;
        stab.mNbCells = mOctree->mNbCells;
        stab.mCells = mOctree->mCells;
        Point delta = ray.mDir * maxDist;
        Segment segment(ray.mOrig, ray.mOrig + delta);
        stab.mSegment = segment;
        stab.mGroups = groups;
        stab.mPruner = this;
        stab.mObjects = 0;
        stab.mCallback = callback;
        stab.mUserData = userData;
        octreeStabSegment(0, stab);
    }
    return true;
}

// Every object of the cell index and its children whose groups meet the mask.
void octreeCollectCell(udword index, udword nbCells, const OctreeCell* cells, PrunedObjects& objects,
                              udword groups)
{
    if (index >= nbCells) {
        return;
    }
    const OctreeCell* cell = &cells[index];
    if (!cell->mNbObjects) {
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (object->mGroups & groups) {
            objects.Add((unsigned long)object);
        }
    }

    for (udword i = 1; i <= 8; i++) {
        octreeCollectCell(index * 8 + i, nbCells, cells, objects, groups);
    }
}

// What the octree overlap walks carry down the cells (the four DynamicPruner::Overlap build them on the stack).
struct sPxOctreeAABBOverlap {
  udword mNbCells;
  OctreeCell* mCells;
  PrunedObjects* mObjects;
  AABB mBox;
  udword mGroups;
  DynamicPruner* mPruner;
};

struct sPxOctreeOBBOverlap {
  udword mNbCells;
  OctreeCell* mCells;
  PrunedObjects* mObjects;
  OBB mBox;
  udword mGroups;
  DynamicPruner* mPruner;
};

struct sPxOctreeSphereOverlap {
  udword mNbCells;
  OctreeCell* mCells;
  Sphere mSphere;
  PrunedObjects* mObjects;
  udword mGroups;
  DynamicPruner* mPruner;
};

struct sPxOctreeLSSOverlap {
  udword mNbCells;
  OctreeCell* mCells;
  LSS mCapsule;
  PrunedObjects* mObjects;
  udword mGroups;
  DynamicPruner* mPruner;
};

static void octreeOverlapAABB(udword index, sPxOctreeAABBOverlap& overlap)
{
    if (index >= overlap.mNbCells) {
        return;
    }
    OctreeCell* cell = &overlap.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!overlap.mBox.Intersect(cell->mBox)) {
        return;
    }
    if (cell->mBox.IsInside(overlap.mBox)) {
        octreeCollectCell(index, overlap.mNbCells, overlap.mCells, *overlap.mObjects, overlap.mGroups);
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & overlap.mGroups)) {
            continue;
        }
        const AABB* box = overlap.mPruner->GetWorldAABB(*object);
        if (!overlap.mBox.Intersect(*box)) {
            continue;
        }
        overlap.mObjects->Add((unsigned long)object);
    }

    for (udword i = 1; i <= 8; i++) {
        octreeOverlapAABB(index * 8 + i, overlap);
    }
}

bool DynamicPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, bool firstContact, udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    sPxOctreeAABBOverlap overlap;
    overlap.mNbCells = mOctree->mNbCells;
    overlap.mCells = mOctree->mCells;
    overlap.mBox = box;
    overlap.mObjects = &objects;
    overlap.mGroups = groups;
    overlap.mPruner = this;
    octreeOverlapAABB(0, overlap);
    return true;
}

static void octreeOverlapOBB(udword index, sPxOctreeOBBOverlap& overlap)
{
    if (index >= overlap.mNbCells) {
        return;
    }
    OctreeCell* cell = &overlap.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!obbAABBOverlap(overlap.mBox, cell->mBox)) {
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & overlap.mGroups)) {
            continue;
        }
        const AABB* box = overlap.mPruner->GetWorldAABB(*object);
        if (!obbAABBOverlap(overlap.mBox, *box)) {
            continue;
        }
        overlap.mObjects->Add((unsigned long)object);
    }

    for (udword i = 1; i <= 8; i++) {
        octreeOverlapOBB(index * 8 + i, overlap);
    }
}

bool DynamicPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, bool firstContact, udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    sPxOctreeOBBOverlap overlap;
    overlap.mNbCells = mOctree->mNbCells;
    overlap.mCells = mOctree->mCells;
    overlap.mBox = box;
    overlap.mObjects = &objects;
    overlap.mGroups = groups;
    overlap.mPruner = this;
    octreeOverlapOBB(0, overlap);
    return true;
}

static void octreeOverlapSphere(udword index, sPxOctreeSphereOverlap& overlap)
{
    if (index >= overlap.mNbCells) {
        return;
    }
    OctreeCell* cell = &overlap.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!Ctc::SphereAABB(overlap.mSphere.mCenter, overlap.mSphere.mRadius, cell->mBox.mMin, cell->mBox.mMax)) {
        return;
    }
    if (overlap.mSphere.Contains(cell->mBox)) {
        octreeCollectCell(index, overlap.mNbCells, overlap.mCells, *overlap.mObjects, overlap.mGroups);
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & overlap.mGroups)) {
            continue;
        }
        const AABB* box = overlap.mPruner->GetWorldAABB(*object);
        if (!Ctc::SphereAABB(overlap.mSphere.mCenter, overlap.mSphere.mRadius, box->mMin, box->mMax)) {
            continue;
        }
        overlap.mObjects->Add((unsigned long)object);
    }

    for (udword i = 1; i <= 8; i++) {
        octreeOverlapSphere(index * 8 + i, overlap);
    }
}

bool DynamicPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, bool firstContact,
                            udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    sPxOctreeSphereOverlap overlap;
    overlap.mNbCells = mOctree->mNbCells;
    overlap.mCells = mOctree->mCells;
    overlap.mSphere = sphere;
    overlap.mObjects = &objects;
    overlap.mGroups = groups;
    overlap.mPruner = this;
    octreeOverlapSphere(0, overlap);
    return true;
}

static void octreeOverlapLSS(udword index, sPxOctreeLSSOverlap& overlap)
{
    if (index >= overlap.mNbCells) {
        return;
    }
    OctreeCell* cell = &overlap.mCells[index];
    if (!cell->mNbObjects) {
        return;
    }
    if (!lssAABBOverlap(overlap.mCapsule, cell->mBox)) {
        return;
    }

    OctreeObject* cur = cell->mFirst;
    while (cur) {
        Prunable* object = cur->mOwner;
        cur = cur->mNext;
        if (!(object->mGroups & overlap.mGroups)) {
            continue;
        }
        const AABB* box = overlap.mPruner->GetWorldAABB(*object);
        if (!lssAABBOverlap(overlap.mCapsule, *box)) {
            continue;
        }
        overlap.mObjects->Add((unsigned long)object);
    }

    for (udword i = 1; i <= 8; i++) {
        octreeOverlapLSS(index * 8 + i, overlap);
    }
}

bool DynamicPruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, bool firstContact,
                            udword groups)
{
    if (!mOctree) {
        BuildOctree();
    }
    if (!mOctree) {
        return false;
    }

    sPxOctreeLSSOverlap overlap;
    overlap.mNbCells = mOctree->mNbCells;
    overlap.mCells = mOctree->mCells;
    overlap.mCapsule = capsule;
    overlap.mObjects = &objects;
    overlap.mGroups = groups;
    overlap.mPruner = this;
    octreeOverlapLSS(0, overlap);
    return true;
}
