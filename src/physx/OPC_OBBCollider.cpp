// OPC_OBBCollider: OPCODE's OBB collider, its hybrid form, and the planes and ray colliders' constructors.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"
#include "physx/OpcodeTriBoxOverlap.h"

using namespace IceMaths;
using namespace Opcode;

// ---- OBBCollider ----

// mLeafVerts built over Point's out-of-line constructor and destructor
OBBCollider::OBBCollider()
    : mFullBoxBoxTest(true), mCachedPrimitive(0xFFFFFFFF)
{
}

OBBCollider::~OBBCollider() {}

const char* OBBCollider::ValidateSettings()
{
    if ((mFlags & 2) && !(mFlags & 1)) {
        return "Temporal coherence only works with First contact mode!";
    }
    return VolumeCollider::ValidateSettings();
}

// ---- the OBB collider TU's helpers ----

// IceMaths' inlines out of line
inline Matrix3x3 Matrix3x3::operator*(const Matrix3x3& mat) const
{
    return Matrix3x3(m[0][0] * mat.m[0][0] + m[0][1] * mat.m[1][0] + m[0][2] * mat.m[2][0],
                     m[0][0] * mat.m[0][1] + m[0][1] * mat.m[1][1] + m[0][2] * mat.m[2][1],
                     m[0][0] * mat.m[0][2] + m[0][1] * mat.m[1][2] + m[0][2] * mat.m[2][2],

                     m[1][0] * mat.m[0][0] + m[1][1] * mat.m[1][0] + m[1][2] * mat.m[2][0],
                     m[1][0] * mat.m[0][1] + m[1][1] * mat.m[1][1] + m[1][2] * mat.m[2][1],
                     m[1][0] * mat.m[0][2] + m[1][1] * mat.m[1][2] + m[1][2] * mat.m[2][2],

                     m[2][0] * mat.m[0][0] + m[2][1] * mat.m[1][0] + m[2][2] * mat.m[2][0],
                     m[2][0] * mat.m[0][1] + m[2][1] * mat.m[1][1] + m[2][2] * mat.m[2][1],
                     m[2][0] * mat.m[0][2] + m[2][1] * mat.m[1][2] + m[2][2] * mat.m[2][2]);
}

// dest = source * rot + trans.
inline void Opcode::TransformPoint(Point& dest, const Point& source, const Matrix3x3& rot, const Point& trans)
{
    dest.x = trans.x + source.x * rot.m[0][0] + source.y * rot.m[1][0] + source.z * rot.m[2][0];
    dest.y = trans.y + source.x * rot.m[0][1] + source.y * rot.m[1][1] + source.z * rot.m[2][1];
    dest.z = trans.z + source.x * rot.m[0][2] + source.y * rot.m[1][2] + source.z * rot.m[2][2];
}

// ---- the OBB collider TU ----

// The edge-test macros read the box as `extents`; here it is the member itself.
#define extents mBoxExtents
inline BOOL OBBCollider::TriBoxOverlap()
{
    mNbVolumePrimTests++;

    const Point& v0 = mLeafVerts[0];
    const Point& v1 = mLeafVerts[1];
    const Point& v2 = mLeafVerts[2];

    f32 min, max;
    FINDMINMAX(v0.x, v1.x, v2.x, min, max);
    if (min > extents.x || max < -extents.x) {
        return FALSE;
    }
    FINDMINMAX(v0.y, v1.y, v2.y, min, max);
    if (min > extents.y || max < -extents.y) {
        return FALSE;
    }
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
#undef extents

// The containers' out-of-line copies the other colliders here call by name
extern "C" udword GetNbEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self);
extern "C" IceCore::Container* Add__Q27IceCore9ContainerFUi(IceCore::Container* self, udword entry);

// OPCODE's OBB_PRIM: the triangle's vertices into box space (mLeafVerts), the overlap test, the flag and the index kept
#define OBB_PRIM_AT(index, flag)                                              \
    VertexPointers vp;                                                        \
    ((const MeshInterface*)mIMesh)->GetTriangle(vp, index);                   \
    TransformPoint(mLeafVerts[0], *vp.Vertex[0], mRModelToBox, mTModelToBox); \
    TransformPoint(mLeafVerts[1], *vp.Vertex[1], mRModelToBox, mTModelToBox); \
    TransformPoint(mLeafVerts[2], *vp.Vertex[2], mRModelToBox, mTModelToBox); \
    if (TriBoxOverlap()) {                                                    \
        mFlags |= flag;                                                       \
        mTouchedPrimitives->Add(index);                                       \
    }

// OPCODE 1.3's InitQuery: the box's world matrix (through worldb) and its inverse, the model-to-box and box-to-model
// transforms (through worldm); a one-node tree tested at once; with temporal coherence the previous first contact
// tested again, or the cached fat box reused when the box lies inside it (else both made fat and cached); then the
// absolute rotation (1e-6 added), the box-box terms and the box-in-box bounds.
BOOL OBBCollider::InitQuery(OBBCache& cache, const OBB& box, const Matrix4x4* worldb, const Matrix4x4* worldm)
{
    VolumeCollider::InitQuery();
    mBoxExtents = box.mExtents;
    Matrix4x4 worldB;
    if (worldb) {
        worldB = Matrix4x4(box.mRot * Matrix3x3(*worldb));
        worldB.SetTrans(box.mCenter * *worldb);
    } else {
        worldB = box.mRot;
        worldB.SetTrans(box.mCenter);
    }
    Matrix4x4 invWorldB;
    InvertPRMatrix(invWorldB, worldB);
    if (worldm) {
        Matrix4x4 invWorldM;
        InvertPRMatrix(invWorldM, *worldm);
        Matrix4x4 worldBtoM = worldB * invWorldM;
        Matrix4x4 worldMtoB = *worldm * invWorldB;
        mRModelToBox = worldMtoB;
        worldMtoB.GetTrans(mTModelToBox);
        mRBoxToModel = worldBtoM;
        worldBtoM.GetTrans(mTBoxToModel);
    } else {
        mRModelToBox = invWorldB;
        invWorldB.GetTrans(mTModelToBox);
        mRBoxToModel = worldB;
        worldB.GetTrans(mTBoxToModel);
    }

    mTouchedPrimitives = cache.TouchedPrimitives;
    if (mCurrentModel && ((const BaseModel*)mCurrentModel)->HasSingleNode()) {
        if (!SkipPrimitiveTests()) {
            mTouchedPrimitives->Reset();
            OBB_PRIM_AT(udword(0), 4)
            return TRUE;
        }
    }
    if (TemporalCoherenceEnabled()) {
        if (FirstContactEnabled()) {
            if (mTouchedPrimitives->GetNbEntries()) {
                udword previous = mTouchedPrimitives->GetEntry(0);
                mTouchedPrimitives->Reset();
                OBB_PRIM_AT(previous, 0xC)
                if (GetContactStatus()) {
                    return TRUE;
                }
            }
        } else {
            OBB testBox(mTBoxToModel, mBoxExtents, mRBoxToModel);
            if (IsCacheValid(cache) && testBox.IsInside(cache.FatBox)) {
                if (mTouchedPrimitives->GetNbEntries()) {
                    mFlags |= 0xC;
                }
                return TRUE;
            }
            mTouchedPrimitives->Reset();
            testBox.mExtents *= cache.FatCoeff;
            mBoxExtents *= cache.FatCoeff;
            cache.FatBox = testBox;
        }
    } else {
        mTouchedPrimitives->Reset();
    }

    for (udword i = 0; i < 3; i++) {
        for (udword j = 0; j < 3; j++) {
            mAR.m[i][j] = 1e-6f + fabsf(mRBoxToModel.m[i][j]);
        }
    }
    mB0 = mBoxExtents - mTModelToBox;
    mB1 = -mBoxExtents - mTModelToBox;
    const Point& e = mBoxExtents;
    const Matrix3x3& ar = mAR;
    mBBx1 = e.x * ar.m[0][0] + e.y * ar.m[1][0] + e.z * ar.m[2][0];
    mBBy1 = e.x * ar.m[0][1] + e.y * ar.m[1][1] + e.z * ar.m[2][1];
    mBBz1 = e.x * ar.m[0][2] + e.y * ar.m[1][2] + e.z * ar.m[2][2];
    mBB_1 = e.y * ar.m[2][0] + e.z * ar.m[1][0];
    mBB_2 = e.x * ar.m[2][0] + e.z * ar.m[0][0];
    mBB_3 = e.x * ar.m[1][0] + e.y * ar.m[0][0];
    mBB_4 = e.y * ar.m[2][1] + e.z * ar.m[1][1];
    mBB_5 = e.x * ar.m[2][1] + e.z * ar.m[0][1];
    mBB_6 = e.x * ar.m[1][1] + e.y * ar.m[0][1];
    mBB_7 = e.y * ar.m[2][2] + e.z * ar.m[1][2];
    mBB_8 = e.x * ar.m[2][2] + e.z * ar.m[0][2];
    mBB_9 = e.x * ar.m[1][2] + e.y * ar.m[0][2];
    return FALSE;
}

bool OBBCollider::Collide(OBBCache& cache, const OBB& box, const AABBTree* tree)
{
    if (!tree) {
        return false;
    }
    if (InitQuery(cache, box)) {
        return true;
    }
    _Collide(tree);
    return true;
}

// OPCODE's OBB-AABB overlap (OPC_BoxBoxOverlap.h).
inline BOOL OBBCollider::BoxBoxOverlap(const Point& extents, const Point& center)
{
    mNbVolumeBVTests++;

    f32 t, t2;

    // Class I : A's basis vectors
    f32 Tx = mTBoxToModel.x - center.x;
    t = extents.x + mBBx1;
    if (GREATER(Tx, t)) {
        return FALSE;
    }
    f32 Ty = mTBoxToModel.y - center.y;
    t = extents.y + mBBy1;
    if (GREATER(Ty, t)) {
        return FALSE;
    }
    f32 Tz = mTBoxToModel.z - center.z;
    t = extents.z + mBBz1;
    if (GREATER(Tz, t)) {
        return FALSE;
    }

    // Class II : B's basis vectors
    t = Tx * mRBoxToModel.m[0][0] + Ty * mRBoxToModel.m[0][1] + Tz * mRBoxToModel.m[0][2];
    t2 = extents.x * mAR.m[0][0] + extents.y * mAR.m[0][1] + extents.z * mAR.m[0][2] + mBoxExtents.x;
    if (GREATER(t, t2)) {
        return FALSE;
    }
    t = Tx * mRBoxToModel.m[1][0] + Ty * mRBoxToModel.m[1][1] + Tz * mRBoxToModel.m[1][2];
    t2 = extents.x * mAR.m[1][0] + extents.y * mAR.m[1][1] + extents.z * mAR.m[1][2] + mBoxExtents.y;
    if (GREATER(t, t2)) {
        return FALSE;
    }
    t = Tx * mRBoxToModel.m[2][0] + Ty * mRBoxToModel.m[2][1] + Tz * mRBoxToModel.m[2][2];
    t2 = extents.x * mAR.m[2][0] + extents.y * mAR.m[2][1] + extents.z * mAR.m[2][2] + mBoxExtents.z;
    if (GREATER(t, t2)) {
        return FALSE;
    }

    // Class III : 9 cross products
    // Cool trick: always perform the full test for first level, regardless of settings.
    // That way pathological cases (such as the pencils scene) are quickly rejected anyway !
    if (mFullBoxBoxTest || mNbVolumeBVTests == 1) {
        t = Tz * mRBoxToModel.m[0][1] - Ty * mRBoxToModel.m[0][2];
        t2 = extents.y * mAR.m[0][2] + extents.z * mAR.m[0][1] + mBB_1;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Tz * mRBoxToModel.m[1][1] - Ty * mRBoxToModel.m[1][2];
        t2 = extents.y * mAR.m[1][2] + extents.z * mAR.m[1][1] + mBB_2;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Tz * mRBoxToModel.m[2][1] - Ty * mRBoxToModel.m[2][2];
        t2 = extents.y * mAR.m[2][2] + extents.z * mAR.m[2][1] + mBB_3;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Tx * mRBoxToModel.m[0][2] - Tz * mRBoxToModel.m[0][0];
        t2 = extents.x * mAR.m[0][2] + extents.z * mAR.m[0][0] + mBB_4;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Tx * mRBoxToModel.m[1][2] - Tz * mRBoxToModel.m[1][0];
        t2 = extents.x * mAR.m[1][2] + extents.z * mAR.m[1][0] + mBB_5;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Tx * mRBoxToModel.m[2][2] - Tz * mRBoxToModel.m[2][0];
        t2 = extents.x * mAR.m[2][2] + extents.z * mAR.m[2][0] + mBB_6;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Ty * mRBoxToModel.m[0][0] - Tx * mRBoxToModel.m[0][1];
        t2 = extents.x * mAR.m[0][1] + extents.y * mAR.m[0][0] + mBB_7;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Ty * mRBoxToModel.m[1][0] - Tx * mRBoxToModel.m[1][1];
        t2 = extents.x * mAR.m[1][1] + extents.y * mAR.m[1][0] + mBB_8;
        if (GREATER(t, t2)) {
            return FALSE;
        }
        t = Ty * mRBoxToModel.m[2][0] - Tx * mRBoxToModel.m[2][1];
        t2 = extents.x * mAR.m[2][1] + extents.y * mAR.m[2][0] + mBB_9;
        if (GREATER(t, t2)) {
            return FALSE;
        }
    }
    return TRUE;
}

inline BOOL OBBCollider::OBBContainsBox(const Point& bc, const Point& be)
{
    // I want to know if the box (bc, be) is inside the OBB...
    f32 NCx = bc.x * mRModelToBox.m[0][0] + bc.y * mRModelToBox.m[1][0] + bc.z * mRModelToBox.m[2][0];
    f32 NEx = fabsf(mRModelToBox.m[0][0] * be.x) + fabsf(mRModelToBox.m[1][0] * be.y) +
              fabsf(mRModelToBox.m[2][0] * be.z);

    if (mB0.x < NCx + NEx) {
        return FALSE;
    }
    if (mB1.x > NCx - NEx) {
        return FALSE;
    }

    f32 NCy = bc.x * mRModelToBox.m[0][1] + bc.y * mRModelToBox.m[1][1] + bc.z * mRModelToBox.m[2][1];
    f32 NEy = fabsf(mRModelToBox.m[0][1] * be.x) + fabsf(mRModelToBox.m[1][1] * be.y) +
              fabsf(mRModelToBox.m[2][1] * be.z);

    if (mB0.y < NCy + NEy) {
        return FALSE;
    }
    if (mB1.y > NCy - NEy) {
        return FALSE;
    }

    f32 NCz = bc.x * mRModelToBox.m[0][2] + bc.y * mRModelToBox.m[1][2] + bc.z * mRModelToBox.m[2][2];
    f32 NEz = fabsf(mRModelToBox.m[0][2] * be.x) + fabsf(mRModelToBox.m[1][2] * be.y) +
              fabsf(mRModelToBox.m[2][2] * be.z);

    if (mB0.z < NCz + NEz) {
        return FALSE;
    }
    if (mB1.z > NCz - NEz) {
        return FALSE;
    }

    return TRUE;
}

void OBBCollider::_CollideNoPrimitiveTest(const AABBNoLeafNode* node)
{
    // Perform OBB-AABB overlap test
    if (!BoxBoxOverlap(node->mAABB.mExtents, node->mAABB.mCenter)) {
        return;
    }

    if (OBBContainsBox(node->mAABB.mCenter, node->mAABB.mExtents)) {
        mFlags |= 4;
        _Dump(node);
        return;
    }

    if (node->HasPosLeaf()) {
        mFlags |= 4;
        mTouchedPrimitives->Add(node->GetPosPrimitive());
    } else {
        _CollideNoPrimitiveTest(node->GetPos());
    }

    if (ContactFound()) {
        return;
    }

    if (node->HasNegLeaf()) {
        mFlags |= 4;
        mTouchedPrimitives->Add(node->GetNegPrimitive());
    } else {
        _CollideNoPrimitiveTest(node->GetNeg());
    }
}

void OBBCollider::_CollideNoPrimitiveTest(const AABBQuantizedNoLeafNode* node)
{
    // Dequantize box
    const Point Center((f32)node->mCenter[0] * mCenterCoeff.x, (f32)node->mCenter[1] * mCenterCoeff.y,
                       (f32)node->mCenter[2] * mCenterCoeff.z);
    const Point Extents((f32)node->mExtents[0] * mExtentsCoeff.x, (f32)node->mExtents[1] * mExtentsCoeff.y,
                        (f32)node->mExtents[2] * mExtentsCoeff.z);

    // Perform OBB-AABB overlap test
    if (!BoxBoxOverlap(Extents, Center)) {
        return;
    }

    if (OBBContainsBox(Center, Extents)) {
        mFlags |= 4;
        _Dump(node);
        return;
    }

    if (node->HasPosLeaf()) {
        mFlags |= 4;
        mTouchedPrimitives->Add(node->GetPosPrimitive());
    } else {
        _CollideNoPrimitiveTest(node->GetPos());
    }

    if (ContactFound()) {
        return;
    }

    if (node->HasNegLeaf()) {
        mFlags |= 4;
        mTouchedPrimitives->Add(node->GetNegPrimitive());
    } else {
        _CollideNoPrimitiveTest(node->GetNeg());
    }
}

void OBBCollider::_Collide(const AABBTreeNode* node)
{
    Point center;
    node->mBV.GetCenter(center);
    Point extents;
    node->mBV.GetExtents(extents);
    if (!BoxBoxOverlap(extents, center)) {
        return;
    }

    if (!node->GetPos() || OBBContainsBox(center, extents)) {
        mFlags |= 4;
        addPrimitives(*mTouchedPrimitives, node->mNodePrimitives, node->mNbPrimitives);
    } else {
        _Collide(node->GetPos());
        _Collide(node->GetNeg());
    }
}

// ---- HybridOBBCollider, PlanesCollider, RayCollider ----

HybridOBBCollider::HybridOBBCollider() {}

HybridOBBCollider::~HybridOBBCollider() {}

extern "C" udword GetNbEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self);             // GetNbEntries
extern "C" udword* GetEntries__Q27IceCore9ContainerCFv(const IceCore::Container* self);            // GetEntries
extern "C" IceCore::Container* Add__Q27IceCore9ContainerFUi(IceCore::Container* self, udword entry); // Add

// The collider's mesh's triangle prim_index in box space against the box (OBB_PRIM).
#define OBB_PRIM(prim_index)                                                                                         \
    {                                                                                                                \
        VertexPointers VP;                                                                                           \
        ((const MeshInterface*)mIMesh)->GetTriangle(VP, prim_index);                                                 \
        TransformPoint(mLeafVerts[0], *VP.Vertex[0], mRModelToBox, mTModelToBox);                                    \
        TransformPoint(mLeafVerts[1], *VP.Vertex[1], mRModelToBox, mTModelToBox);                                    \
        TransformPoint(mLeafVerts[2], *VP.Vertex[2], mRModelToBox, mTModelToBox);                                    \
        if (TriBoxOverlap()) {                                                                                       \
            mFlags |= 4;                                                                                             \
            Add__Q27IceCore9ContainerFUi(mTouchedPrimitives, prim_index);                                                             \
        }                                                                                                            \
    }

// OPCODE's HybridOBBCollider::Collide, with the accessors through out-of-line copies. The first contact flag
// is off during the leaf box query (restored after it), and the no-primitive-tests setting (saved) picks the loops.
bool HybridOBBCollider::Collide(OBBCache& cache, const OBB& box, const HybridModel& model, const Matrix4x4* worldb,
                                const Matrix4x4* worldm)
{
    udword flags = mFlags;
    udword noPrimitiveTests = flags & 0x10;
    udword firstContact = flags & 1;
    mFlags = (flags | 0x10) & ~1;

    if (!Setup__Q26Opcode8ColliderFPCQ26Opcode9BaseModel(this, &model)) {
        return false;
    }

    if (InitQuery(cache, box, worldb, worldm)) {
        return true;
    }

    // Special case for 1-leaf trees
    if (mCurrentModel && HasSingleNode__Q26Opcode9BaseModelCFv((const BaseModel*)mCurrentModel)) {
        udword Nb = GetNbTriangles__Q26Opcode13MeshInterfaceCFv((const udword*)mIMesh);
        if (!noPrimitiveTests) {
            for (udword i = 0; i < Nb; i++) {
                OBB_PRIM(i)
            }
        } else {
            for (udword i = 0; i < Nb; i++) {
                mFlags |= 4;
                Add__Q27IceCore9ContainerFUi(mTouchedPrimitives, i);
            }
        }
        return true;
    }

    // Override destination array since we're only going to get leaf boxes here
    Reset__Q27IceCore9ContainerFv(&mTouchedBoxes);
    mTouchedPrimitives = &mTouchedBoxes;

    // Now, do the actual query against leaf boxes
    if (!HasLeafNodes__Q26Opcode9BaseModelCFv(&model)) {
        if (IsQuantized__Q26Opcode9BaseModelCFv(&model)) {
            const AABBQuantizedNoLeafTree* Tree = (const AABBQuantizedNoLeafTree*)GetTree__Q26Opcode9BaseModelCFv(&model);

            // Setup dequantization coeffs
            __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&mCenterCoeff, &Tree->mCenterCoeff);
            __as__Q28IceMaths5PointFRCQ28IceMaths5Point(&mExtentsCoeff, &Tree->mExtentsCoeff);

            _CollideNoPrimitiveTest((const AABBQuantizedNoLeafNode*)GetNodes__Q26Opcode23AABBQuantizedNoLeafTreeCFv((const Collider*)Tree));
        } else {
            const void* Tree = GetTree__Q26Opcode9BaseModelCFv(&model);
            _CollideNoPrimitiveTest((const AABBNoLeafNode*)GetNodes__Q26Opcode14AABBNoLeafTreeCFv((const Collider*)Tree));
        }
    } else {
        IsQuantized__Q26Opcode9BaseModelCFv(&model);
    }

    // We only have a list of boxes so far
    if (GetContactStatus__Q26Opcode8ColliderCFv(this)) {
        // Reset contact status, since it currently only reflects collisions with leaf boxes
        Collider::InitQuery();
        mFlags |= firstContact;

        // Change dest container so that we can use built-in overlap tests and get collided primitives
        Reset__Q27IceCore9ContainerFv(cache.TouchedPrimitives);
        mTouchedPrimitives = cache.TouchedPrimitives;

        // Read touched leaf boxes
        udword Nb = GetNbEntries__Q27IceCore9ContainerCFv(&mTouchedBoxes);
        const udword* Touched = GetEntries__Q27IceCore9ContainerCFv(&mTouchedBoxes);

        const udword* LT = (const udword*)GetLeafTriangles__Q26Opcode11HybridModelCFv((const udword*)&model);
        const udword* Indices = (const udword*)GetIndices__Q26Opcode11HybridModelCFv((const udword*)&model);

        // Loop through touched leaves
        while (Nb--) {
            const udword* CurrentLeaf = &LT[*Touched++];

            // Each leaf box has a set of triangles
            udword NbTris = GetNbTriangles__Q26Opcode13LeafTrianglesCFv(CurrentLeaf);
            if (Indices) {
                const udword* T = &Indices[GetTriangleIndex__Q26Opcode13LeafTrianglesCFv(CurrentLeaf)];

                // Loop through triangles and test each of them
                if (!noPrimitiveTests) {
                    while (NbTris--) {
                        udword TriangleIndex = *T++;
                        OBB_PRIM(TriangleIndex)
                    }
                } else {
                    while (NbTris--) {
                        udword TriangleIndex = *T++;
                        mFlags |= 4;
                        Add__Q27IceCore9ContainerFUi(mTouchedPrimitives, TriangleIndex);
                    }
                }
            } else {
                udword BaseIndex = GetTriangleIndex__Q26Opcode13LeafTrianglesCFv(CurrentLeaf);

                // Loop through triangles and test each of them
                if (!noPrimitiveTests) {
                    while (NbTris--) {
                        udword TriangleIndex = BaseIndex++;
                        OBB_PRIM(TriangleIndex)
                    }
                } else {
                    while (NbTris--) {
                        udword TriangleIndex = BaseIndex++;
                        mFlags |= 4;
                        Add__Q27IceCore9ContainerFUi(mTouchedPrimitives, TriangleIndex);
                    }
                }
            }
        }
    }
    return true;
}

#undef OBB_PRIM
