// OPC_AABBCollider: OPCODE's AABB collider, the AABB tree, box pruning and Collider

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"
#include "physx/OpcodeTriBoxOverlap.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

// ---- AABBCollider ----
// Point's out-of-line constructor and destructor build and destroy mLeafVerts; the query setup destroys its
// Point temporaries with the second. The short functions below are out-of-line copies of inline accessors.

AABBCollider::AABBCollider() {}

AABBCollider::~AABBCollider() {}

extern "C" BOOL Setup__Q26Opcode8ColliderFPCQ26Opcode9BaseModel(Collider* collider, const BaseModel* model)
{
    collider->mCurrentModel = model;
    if (!model) {
        return FALSE;
    }
    collider->mIMesh = model->mIMesh;
    return collider->mIMesh != 0;
}

extern "C" BOOL HasLeafNodes__Q26Opcode9BaseModelCFv(const BaseModel* model)
{
    return !(model->mModelCode & 2);
}

extern "C" udword IsQuantized__Q26Opcode9BaseModelCFv(const BaseModel* model)
{
    return model->mModelCode & 1;
}

extern "C" const void* GetTree__Q26Opcode9BaseModelCFv(const BaseModel* model)
{
    return model->mTree;
}

extern "C" Point* __as__Q28IceMaths5PointFRCQ28IceMaths5Point(Point* dst, const Point* src)
{
    *dst = *src;
    return dst;
}

extern "C" udword SkipPrimitiveTests__Q26Opcode8ColliderCFv(const Collider* collider)
{
    return collider->mFlags & 0x10;
}

extern "C" const void* GetNodes__Q26Opcode23AABBQuantizedNoLeafTreeCFv(const Collider* collider)
{
    return collider->mCurrentModel;
}

extern "C" const void* GetNodes__Q26Opcode14AABBNoLeafTreeCFv(const Collider* collider)
{
    return collider->mCurrentModel;
}

// Out-of-line copies of the inline accessors InitQuery calls (defined below)
extern "C" udword HasSingleNode__Q26Opcode9BaseModelCFv(const BaseModel* model);                               // HasSingleNode
extern "C" IceCore::Container* Reset__Q27IceCore9ContainerFv(IceCore::Container* container);          // Reset
extern "C" udword TemporalCoherenceEnabled__Q26Opcode8ColliderCFv(const Collider* collider);                             // TemporalCoherenceEnabled
extern "C" udword FirstContactEnabled__Q26Opcode8ColliderCFv(const Collider* collider);                             // FirstContactEnabled
extern "C" udword GetContactStatus__Q26Opcode8ColliderCFv(const Collider* collider);                             // GetContactStatus
extern "C" BOOL IsCacheValid__Q26Opcode14VolumeColliderFRQ26Opcode11VolumeCache(const Collider* collider, VolumeCache* cache);          // IsCacheValid
extern "C" BOOL IsInside__Q26Opcode13CollisionAABBCFRCQ26Opcode13CollisionAABB(const CollisionAABB* a, const CollisionAABB* box);      // a contains box
extern "C" Point* __amu__Q28IceMaths5PointFf(Point* p, f32 s);                                      // Point::operator*=
extern "C" CollisionAABB* __as__Q26Opcode13CollisionAABBFRCQ26Opcode13CollisionAABB(CollisionAABB* dst, const CollisionAABB* src); // CollisionAABB::operator=
extern "C" udword GetNbEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self);                       // GetNbEntries
extern "C" IceCore::Container* Add__Q27IceCore9ContainerFUi(IceCore::Container* self, udword entry);  // Add
extern "C" udword GetEntry__Q27IceCore9ContainerCFUi(const IceCore::Container* self, udword i);             // GetEntry
extern "C" void* __dt__Q28IceMaths5PointFv(void* self, int flag);                                   // Point's out-of-line destructor

// OPCODE's AABB_PRIM, a macro there too: the triangle's vertices into mLeafVerts, the overlap test, the contact flag
// and the index kept
#define AABB_PRIM(collider, index, flag)                                   \
    VertexPointers vp;                                                    \
    ((const MeshInterface*)(collider)->mIMesh)->GetTriangle(vp, index);   \
    __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&(collider)->mLeafVerts[0], vp.Vertex[0]);                \
    __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&(collider)->mLeafVerts[1], vp.Vertex[1]);                \
    __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&(collider)->mLeafVerts[2], vp.Vertex[2]);                \
    if ((collider)->TriBoxOverlap()) {                                    \
        (collider)->mFlags |= flag;                                       \
        Add__Q27IceCore9ContainerFUi((collider)->mTouchedPrimitives, index);               \
    }

// OPCODE's AABBCollider::InitQuery: the box and the destination kept; a one-node tree tested at once; with
// temporal coherence the previous first contact tested again, or the cached fat box reused when it contains the box
// (else the box made fat and cached); then the box's min and max (their Point temporaries destroyed out of line)
extern "C" BOOL InitQuery__Q26Opcode12AABBColliderFRQ26Opcode9AABBCacheRCQ26Opcode13CollisionAABB(AABBCollider* collider, AABBCache* cache, const CollisionAABB* box)
{
    collider->VolumeCollider::InitQuery();
    __as__Q26Opcode13CollisionAABBFRCQ26Opcode13CollisionAABB(&collider->mBox, box);
    collider->mTouchedPrimitives = cache->TouchedPrimitives;
    if (collider->mCurrentModel && HasSingleNode__Q26Opcode9BaseModelCFv((const BaseModel*)collider->mCurrentModel) && !SkipPrimitiveTests__Q26Opcode8ColliderCFv(collider)) {
        Reset__Q27IceCore9ContainerFv(collider->mTouchedPrimitives);
        AABB_PRIM(collider, 0, 4)
        return TRUE;
    }
    if (TemporalCoherenceEnabled__Q26Opcode8ColliderCFv(collider)) {
        if (FirstContactEnabled__Q26Opcode8ColliderCFv(collider)) {
            if (GetNbEntries__Q27IceCore9ContainerCFv(collider->mTouchedPrimitives)) {
                udword previous = GetEntry__Q27IceCore9ContainerCFUi(collider->mTouchedPrimitives, 0);
                Reset__Q27IceCore9ContainerFv(collider->mTouchedPrimitives);
                AABB_PRIM(collider, previous, 0xC)
                if (GetContactStatus__Q26Opcode8ColliderCFv(collider)) {
                    return TRUE;
                }
            }
        } else {
            if (IsCacheValid__Q26Opcode14VolumeColliderFRQ26Opcode11VolumeCache(collider, cache) && IsInside__Q26Opcode13CollisionAABBCFRCQ26Opcode13CollisionAABB(&collider->mBox, (const CollisionAABB*)cache->FatBox)) {
                if (GetNbEntries__Q27IceCore9ContainerCFv(collider->mTouchedPrimitives)) {
                    collider->mFlags |= 0xC;
                }
                return TRUE;
            }
            Reset__Q27IceCore9ContainerFv(collider->mTouchedPrimitives);
            __amu__Q28IceMaths5PointFf(&collider->mBox.mExtents, cache->FatCoeff);
            __as__Q26Opcode13CollisionAABBFRCQ26Opcode13CollisionAABB((CollisionAABB*)cache->FatBox, &collider->mBox);
        }
    } else {
        Reset__Q27IceCore9ContainerFv(collider->mTouchedPrimitives);
    }
    Point min = box->mCenter - box->mExtents;
    __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&collider->mMin, &min);
    __dt__Q28IceMaths5PointFv(&min, -1);
    Point max = box->mCenter + box->mExtents;
    __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&collider->mMax, &max);
    __dt__Q28IceMaths5PointFv(&max, -1);
    return FALSE;
}

void VolumeCollider::InitQuery()
{
    mNbVolumeBVTests = 0;
    mNbVolumePrimTests = 0;
    mFlags &= ~0xC;
}

void Collider::InitQuery()
{
    mFlags &= ~0xC;
}

extern "C" udword HasSingleNode__Q26Opcode9BaseModelCFv(const BaseModel* model)
{
    return model->mModelCode & 4;
}

extern "C" IceCore::Container* Reset__Q27IceCore9ContainerFv(IceCore::Container* container)
{
    if (container->mCurNbEntries) {
        container->mCurNbEntries = 0;
    }
    return container;
}

void MeshInterface::GetTriangle(VertexPointers& vp, udword index) const
{
    const IndexedTriangle* tri = &mTris[index];
    vp.Vertex[0] = &mVerts[tri->mVRef[0]];
    vp.Vertex[1] = &mVerts[tri->mVRef[1]];
    vp.Vertex[2] = &mVerts[tri->mVRef[2]];
}

// The leaf triangle mLeafVerts against mBox (separating axes: the box's, the triangle's plane, the nine edge crosses).
BOOL AABBCollider::TriBoxOverlap()
{
    mNbVolumePrimTests++;

    const Point& extents = mBox.mExtents;

    Point v0, v1, v2;
    v0.x = mLeafVerts[0].x - mBox.mCenter.x;
    v1.x = mLeafVerts[1].x - mBox.mCenter.x;
    v2.x = mLeafVerts[2].x - mBox.mCenter.x;

    f32 min, max;
    FINDMINMAX(v0.x, v1.x, v2.x, min, max);
    if (min > extents.x || max < -extents.x) {
        return FALSE;
    }

    v0.y = mLeafVerts[0].y - mBox.mCenter.y;
    v1.y = mLeafVerts[1].y - mBox.mCenter.y;
    v2.y = mLeafVerts[2].y - mBox.mCenter.y;
    FINDMINMAX(v0.y, v1.y, v2.y, min, max);
    if (min > extents.y || max < -extents.y) {
        return FALSE;
    }

    v0.z = mLeafVerts[0].z - mBox.mCenter.z;
    v1.z = mLeafVerts[1].z - mBox.mCenter.z;
    v2.z = mLeafVerts[2].z - mBox.mCenter.z;
    FINDMINMAX(v0.z, v1.z, v2.z, min, max);
    if (min > extents.z || max < -extents.z) {
        return FALSE;
    }

    const Point e0 = v1 - v0;
    const Point e1 = v2 - v1;
    const Point normal = __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(e0, e1);
    const f32 d = -normal | v0;
    if (!planeBoxOverlap(normal, d, extents)) {
        return FALSE;
    }

    // Class III: the nine edge tests, with their own min / max
    {
        f32 rad;
        f32 min, max;

        f32 fey0 = fabsf(e0.y);
        f32 fez0 = fabsf(e0.z);
        AXISTEST_X01(e0.z, e0.y, fez0, fey0);
        f32 fex0 = fabsf(e0.x);
        AXISTEST_Y02(e0.z, e0.x, fez0, fex0);
        AXISTEST_Z12(e0.y, e0.x, fey0, fex0);

        f32 fey1 = fabsf(e1.y);
        f32 fez1 = fabsf(e1.z);
        AXISTEST_X01(e1.z, e1.y, fez1, fey1);
        f32 fex1 = fabsf(e1.x);
        AXISTEST_Y02(e1.z, e1.x, fez1, fex1);
        AXISTEST_Z0(e1.y, e1.x, fey1, fex1);

        const Point e2 = mLeafVerts[0] - mLeafVerts[2];
        f32 fey2 = fabsf(e2.y);
        f32 fez2 = fabsf(e2.z);
        AXISTEST_X2(e2.z, e2.y, fez2, fey2);
        f32 fex2 = fabsf(e2.x);
        AXISTEST_Y1(e2.z, e2.x, fez2, fex2);
        AXISTEST_Z12(e2.y, e2.x, fey2, fex2);
    }

    return TRUE;
}

extern "C" udword TemporalCoherenceEnabled__Q26Opcode8ColliderCFv(const Collider* collider)
{
    return collider->mFlags & 2;
}

extern "C" udword FirstContactEnabled__Q26Opcode8ColliderCFv(const Collider* collider)
{
    return collider->mFlags & 1;
}

extern "C" udword GetContactStatus__Q26Opcode8ColliderCFv(const Collider* collider)
{
    return collider->mFlags & 4;
}

extern "C" BOOL IsCacheValid__Q26Opcode14VolumeColliderFRQ26Opcode11VolumeCache(const Collider* collider, VolumeCache* cache)
{
    if (cache->Model != collider->mCurrentModel) {
        cache->Model = collider->mCurrentModel;
        return FALSE;
    }
    return TRUE;
}

// box lies inside a.
extern "C" BOOL IsInside__Q26Opcode13CollisionAABBCFRCQ26Opcode13CollisionAABB(const CollisionAABB* a, const CollisionAABB* box)
{
    if (box->GetMin(0) > a->GetMin(0)) {
        return FALSE;
    }
    if (box->GetMin(1) > a->GetMin(1)) {
        return FALSE;
    }
    if (box->GetMin(2) > a->GetMin(2)) {
        return FALSE;
    }
    if (box->GetMax(0) < a->GetMax(0)) {
        return FALSE;
    }
    if (box->GetMax(1) < a->GetMax(1)) {
        return FALSE;
    }
    if (box->GetMax(2) < a->GetMax(2)) {
        return FALSE;
    }
    return TRUE;
}

extern "C" Point* __amu__Q28IceMaths5PointFf(Point* p, f32 s)
{
    p->x *= s;
    p->y *= s;
    p->z *= s;
    return p;
}

extern "C" CollisionAABB* __as__Q26Opcode13CollisionAABBFRCQ26Opcode13CollisionAABB(CollisionAABB* dst, const CollisionAABB* src)
{
    *dst = *src;
    return dst;
}

bool AABBCollider::Collide(AABBCache& cache, const CollisionAABB& box, const AABBTree* tree)
{
    if (!tree) {
        return false;
    }
    if (InitQuery__Q26Opcode12AABBColliderFRQ26Opcode9AABBCacheRCQ26Opcode13CollisionAABB(this, &cache, &box)) {
        return true;
    }
    _Collide(tree);
    return true;
}

void AABBCollider::_Collide(const AABBTreeNode* node)
{
    Point center;
    node->mBV.GetCenter(center);
    Point extents;
    node->mBV.GetExtents(extents);
    if (!AABBAABBOverlap(extents, center)) {
        return;
    }

    if (!node->GetPos() || AABBContainsBox(center, extents)) {
        mFlags |= 4;
        addPrimitives(*mTouchedPrimitives, node->mNodePrimitives, node->mNbPrimitives);
    } else {
        _Collide(node->GetPos());
        const AABBTreeNode* pos = node->GetPos();
        _Collide(pos ? pos + 1 : 0);
    }
}

HybridAABBCollider::HybridAABBCollider() {}

HybridAABBCollider::~HybridAABBCollider() {}

extern "C" udword GetNbTriangles__Q26Opcode13MeshInterfaceCFv(const udword* p)
{
    return p[2];
}

extern "C" udword GetLeafTriangles__Q26Opcode11HybridModelCFv(const udword* p)
{
    return p[6];
}

extern "C" udword GetIndices__Q26Opcode11HybridModelCFv(const udword* p)
{
    return p[8];
}

extern "C" udword GetNbTriangles__Q26Opcode13LeafTrianglesCFv(const udword* p)
{
    return (p[0] & 15) + 1;
}

extern "C" udword GetTriangleIndex__Q26Opcode13LeafTrianglesCFv(const udword* p)
{
    return p[0] >> 4;
}

// ---- AABBTreeNode ----

AABBTreeNode::AABBTreeNode()
    : mPos(0), mNodePrimitives(0), mNbPrimitives(0)
{
}

AABBTreeNode::~AABBTreeNode()
{
    const AABBTreeNode* pos = GetPos();
    if (!(mPos & 1)) {
        if (pos) {
            delete[] pos;
        }
    }
    mNodePrimitives = 0;
    mNbPrimitives = 0;
}

udword AABBTreeNode::Split(udword axis, AABBTreeBuilder* builder)
{
    f32 splitValue = builder->GetSplittingValue(mNodePrimitives, mNbPrimitives, mBV, axis);

    udword nbPos = 0;
    for (udword i = 0; i < mNbPrimitives; i++) {
        udword index = mNodePrimitives[i];
        if (builder->GetSplittingValue(index, axis) > splitValue) {
            udword tmp = mNodePrimitives[i];
            mNodePrimitives[i] = mNodePrimitives[nbPos];
            mNodePrimitives[nbPos] = tmp;
            nbPos++;
        }
    }
    return nbPos;
}

// A point's component (ICE's PointComponent).
enum PointComponent { AXIS_X, AXIS_Y, AXIS_Z };

// The axis of the largest coordinate (ICE's Point::LargestAxis, the axis kept as a PointComponent).
inline udword largestAxis(const Point& p)
{
    const f32* vals = &p.x;
    PointComponent m = AXIS_X;
    if (vals[AXIS_Y] > vals[m]) {
        m = AXIS_Y;
    }
    if (vals[AXIS_Z] > vals[m]) {
        m = AXIS_Z;
    }
    return m;
}

bool AABBTreeNode::Subdivide(AABBTreeBuilder* builder)
{
    if (!builder) {
        return false;
    }
    if (mNbPrimitives == 1) {
        return true;
    }
    if (!builder->ValidateSubdivision(mNodePrimitives, mNbPrimitives, mBV)) {
        return true;
    }

    bool validSplit = true;
    udword nbPos;
    if (builder->mRules & 1) {
        // the largest axis
        Point extents;
        mBV.GetExtents(extents);
        udword axis = largestAxis(extents);
        nbPos = Split(axis, builder);
        if (!nbPos || nbPos == mNbPrimitives) {
            validSplit = false;
        }
    } else if (builder->mRules & 2) {
        // the axis of the largest variance of the splitting values
        Point means(0.0f, 0.0f, 0.0f);
        for (udword i = 0; i < mNbPrimitives; i++) {
            udword index = mNodePrimitives[i];
            means.x += builder->GetSplittingValue(index, 0);
            means.y += builder->GetSplittingValue(index, 1);
            means.z += builder->GetSplittingValue(index, 2);
        }
        means *= 1.0f / f32(mNbPrimitives);

        Point vars(0.0f, 0.0f, 0.0f);
        for (udword i = 0; i < mNbPrimitives; i++) {
            udword index = mNodePrimitives[i];
            f32 cx = builder->GetSplittingValue(index, 0);
            f32 cy = builder->GetSplittingValue(index, 1);
            f32 cz = builder->GetSplittingValue(index, 2);
            vars.x += (cx - means.x) * (cx - means.x);
            vars.y += (cy - means.y) * (cy - means.y);
            vars.z += (cz - means.z) * (cz - means.z);
        }
        vars *= 1.0f / f32(mNbPrimitives - 1);

        udword axis = largestAxis(vars);
        nbPos = Split(axis, builder);
        if (!nbPos || nbPos == mNbPrimitives) {
            validSplit = false;
        }
    } else if (builder->mRules & 8) {
        // the most balanced of the three
        f32 results[3];
        nbPos = Split(0, builder);
        results[0] = f32(nbPos) / f32(mNbPrimitives);
        nbPos = Split(1, builder);
        results[1] = f32(nbPos) / f32(mNbPrimitives);
        nbPos = Split(2, builder);
        results[2] = f32(nbPos) / f32(mNbPrimitives);
        results[0] -= 0.5f;
        results[0] *= results[0];
        results[1] -= 0.5f;
        results[1] *= results[1];
        results[2] -= 0.5f;
        results[2] *= results[2];
        udword min = 0;
        if (results[1] < results[min]) {
            min = 1;
        }
        if (results[2] < results[min]) {
            min = 2;
        }
        nbPos = Split(min, builder);
        if (!nbPos || nbPos == mNbPrimitives) {
            validSplit = false;
        }
    } else if (builder->mRules & 4) {
        // the largest, then the middle, then the smallest axis
        Point extents;
        mBV.GetExtents(extents);
        udword sortedAxis[] = {0, 1, 2};
        f32* keys = (f32*)&extents.x;
        for (udword j = 0; j < 3; j++) {
            for (udword i = 0; i < 2; i++) {
                if (keys[sortedAxis[i]] < keys[sortedAxis[i + 1]]) {
                    udword tmp = sortedAxis[i];
                    sortedAxis[i] = sortedAxis[i + 1];
                    sortedAxis[i + 1] = tmp;
                }
            }
        }
        udword curAxis = 0;
        validSplit = false;
        while (!validSplit && curAxis != 3) {
            nbPos = Split(sortedAxis[curAxis], builder);
            if (!nbPos || nbPos == mNbPrimitives) {
                curAxis++;
            } else {
                validSplit = true;
            }
        }
    } else if (builder->mRules & 0x10) {
        nbPos = mNbPrimitives >> 1;
    } else {
        return false;
    }

    if (!validSplit) {
        if (builder->mLimit == 1) {
            builder->mNbInvalidSplits++;
            nbPos = mNbPrimitives >> 1;
        } else {
            return true;
        }
    }

    if (builder->mNodeBase) {
        AABBTreeNode* pool = (AABBTreeNode*)builder->mNodeBase;
        udword count = builder->mCount - 1;
        mPos = (udword)&pool[count] | 1;
    } else {
        AABBTreeNode* posNeg = new ((IceCore::MemoryType)0x1A) AABBTreeNode[2];
        if (!posNeg) {
            return false;
        }
        mPos = (udword)posNeg;
    }
    builder->mCount += 2;

    AABBTreeNode* pos = (AABBTreeNode*)GetPos();
    AABBTreeNode* neg = (AABBTreeNode*)GetNeg();
    pos->mNodePrimitives = &mNodePrimitives[0];
    pos->mNbPrimitives = nbPos;
    neg->mNodePrimitives = &mNodePrimitives[nbPos];
    neg->mNbPrimitives = mNbPrimitives - nbPos;
    return true;
}

void AABBTreeNode::_BuildHierarchy(AABBTreeBuilder* builder)
{
    builder->ComputeGlobalBox(mNodePrimitives, mNbPrimitives, mBV);

    if (builder->mClampAxis != 0xFFFFFFFF) {
        if (builder->mbFirstNode) {
            builder->mRootBox = mBV;
            builder->mbFirstNode = 0;
        }
        udword axis = builder->mClampAxis;
        bool changed = false;
        Point min = mBV.mMin;
        Point max = mBV.mMax;
        if (builder->mClampValue < builder->mRootBox.GetMin(axis)) {
            changed = true;
            (&min.x)[axis] = builder->mClampValue;
        } else if (builder->mClampValue > builder->mRootBox.GetMax(axis)) {
            changed = true;
            (&max.x)[axis] = builder->mClampValue;
        }
        if (changed) {
            mBV.SetMinMax(min, max);
        }
    }

    if (*(udword*)&builder->mInflate) {
        f32 inflate = builder->mInflate;
        Point e(inflate, inflate, inflate);
        Point newMin;
        newMin = mBV.mMin;
        newMin -= e;
        Point newMax;
        newMax = mBV.mMax;
        newMax.x += e.x;
        newMax.y += e.y;
        newMax.z += e.z;
        mBV.SetMinMax(newMin, newMax);
    }

    Subdivide(builder);

    AABBTreeNode* pos = (AABBTreeNode*)GetPos();
    AABBTreeNode* neg = (AABBTreeNode*)GetNeg();
    if (pos) {
        pos->_BuildHierarchy(builder);
    }
    if (neg) {
        neg->_BuildHierarchy(builder);
    }
}

// ---- AABBTree ----

AABBTree::AABBTree()
    : mIndices(0), mPool(0), mTotalNbNodes(0)
{
}

AABBTree::~AABBTree()
{
    Release();
}

void AABBTree::Release()
{
    if (mPool) {
        delete[] mPool;
        mPool = 0;
    }
    ICE_FREE(mIndices);
}

bool AABBTree::Build(AABBTreeBuilder* builder)
{
    if (!builder || !builder->mNbPrimitives) {
        return false;
    }

    Release();

    builder->mCount = 1;
    builder->mNbInvalidSplits = 0;

    mIndices = (udword*)GetAllocator()->malloc(builder->mNbPrimitives * sizeof(udword), (IceCore::MemoryType)0x3D);
    if (!mIndices) {
        return false;
    }
    for (udword i = 0; i < builder->mNbPrimitives; i++) {
        mIndices[i] = i;
    }

    mNodePrimitives = mIndices;
    mNbPrimitives = builder->mNbPrimitives;

    if (builder->mLimit == 1) {
        udword nbNodes = builder->mNbPrimitives * 2 - 1;
        mPool = new ((IceCore::MemoryType)0x1A) AABBTreeNode[nbNodes];
        builder->mNodeBase = mPool;
    }

    builder->mbFirstNode = 1;
    _BuildHierarchy(builder);
    mTotalNbNodes = builder->mCount;
    return true;
}

// Bottom up: a leaf's box from its primitives, a node's from its two children's (OPCODE's points outside the loop)
bool AABBTree::Refit(AABBTreeBuilder* builder)
{
    if (!builder) {
        return false;
    }

    Point min, max;
    Point min_, max_;
    udword index = mTotalNbNodes;
    while (index--) {
        AABBTreeNode& current = mPool[index];
        if (!mPool[index].GetPos()) {
            builder->ComputeGlobalBox(current.mNodePrimitives, current.mNbPrimitives, current.mBV);
        } else {
            current.GetPos()->mBV.GetMin(min);
            current.GetPos()->mBV.GetMax(max);
            current.GetNeg()->mBV.GetMin(min_);
            current.GetNeg()->mBV.GetMax(max_);
            min.x = min.x < min_.x ? min.x : min_.x;
            min.y = min.y < min_.y ? min.y : min_.y;
            min.z = min.z < min_.z ? min.z : min_.z;
            max.x = max.x > max_.x ? max.x : max_.x;
            max.y = max.y > max_.y ? max.y : max_.y;
            max.z = max.z > max_.z ? max.z : max_.z;
            current.mBV.SetMinMax(min, max);
        }
    }
    return true;
}

// The box test through OpcodeHelpers' planesAABBOverlap
void AABBTreeNode::TestAgainstPlanes(const Plane* planes, udword clipMask, AABBTreeCullCallback callback,
                                     void* userData) const
{
    udword outClipMask;
    if (!planesAABBOverlap(mBV, outClipMask, clipMask, planes)) {
        return;
    }

    if (!outClipMask) {
        callback(mNbPrimitives, mNodePrimitives, FALSE, userData);
    } else if (!GetPos()) {
        callback(mNbPrimitives, mNodePrimitives, TRUE, userData);
    } else {
        GetPos()->TestAgainstPlanes(planes, outClipMask, callback, userData);
        GetNeg()->TestAgainstPlanes(planes, outClipMask, callback, userData);
    }
}

// ---- box pruning ----

// Empty; PhysicsSDK's destructor calls it after ReleaseSignatureManager (OPCODE's shutdown).
extern "C" void ReleasePruningSorters__Fv() {}

// The two boxes overlap along axis.
inline BOOL intersectAxis(const AABB& a, const AABB& b, udword axis)
{
    if (a.mMax[axis] < b.mMin[axis] || b.mMax[axis] < a.mMin[axis]) {
        return FALSE;
    }
    return TRUE;
}

// Every pair of boxes overlapping on the three axes (sorted along mAxis0, pruned on the others), added to pairs as
// two indices.
bool Opcode::CompleteBoxPruning(udword nb, const AABB** array, IceCore::Container& pairs, const Axes& axes)
{
    if (!nb || !array) {
        return false;
    }

    udword axis0 = axes.mAxis0;
    udword axis1 = axes.mAxis1;
    udword axis2 = axes.mAxis2;

    f32* posList = (f32*)GetAllocator()->malloc((nb + 1) * sizeof(f32), (IceCore::MemoryType)1);

    for (udword i = 0; i < nb; i++) {
        posList[i] = (&array[i]->mMin.x)[axis0];
    }
    posList[nb++] = 3.402823466e+38f;

    IceCore::RadixSort rs;
    const udword* sorted = rs.Sort(posList, nb).mRanks;

    const udword* const lastSorted = &sorted[nb];
    const udword* runningAddress = sorted;
    udword index0, index1;
    while (runningAddress < lastSorted && sorted < lastSorted) {
        index0 = *sorted++;

        while (posList[*runningAddress++] < posList[index0]) {
        }

        if (runningAddress < lastSorted) {
            const udword* runningAddress2 = runningAddress;

            while (posList[index1 = *runningAddress2++] <= array[index0]->GetMax(axis0)) {
                if (intersectAxis(*array[index0], *array[index1], axis1)) {
                    if (intersectAxis(*array[index0], *array[index1], axis2)) {
                        pairs.Add(index0).Add(index1);
                    }
                }
            }
        }
    }

    ICE_FREE(posList);
    return true;
}

Collider::Collider()
    : mFlags(0), mCurrentModel(0), mIMesh(0)
{
}

Collider::~Collider() {}

