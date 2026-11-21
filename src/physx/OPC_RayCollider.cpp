// OPC_RayCollider: OPCODE's ray collider.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

RayCollider::RayCollider()
    : mStabbedFaces(0), mNbRayBVTests(0), mNbRayPrimTests(0), mNbIntersections(0), mMaxDist(3.402823466e+38f), mGeomEpsilon(0.0f), mClosestHit(false),
      mCulling(true)
{
}

RayCollider::~RayCollider() {}

const char* RayCollider::ValidateSettings()
{
    if (mMaxDist < 0.0f) {
        return "Higher distance bound must be positive!";
    }
    if ((mFlags & 2) && !(mFlags & 1)) {
        return "Temporal coherence only works with First contact mode!";
    }
    if (mClosestHit && (mFlags & 1)) {
        return "Closest hit doesn't work with First contact mode!";
    }
    if ((mFlags & 2) && mClosestHit) {
        return "Temporal coherence can't guarantee to report closest hit!";
    }
    if (mFlags & 0x10) {
        return "SkipPrimitiveTests not possible for RayCollider ! (not implemented)";
    }
    return 0;
}

// ---- the ray collider ----
// Matrix3x3 * Point by value, out of line.
extern "C" Point __ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point(const Matrix3x3& mat, const Point& p);

extern const f32 gRayTriMinusEpsilon; // -1e-6

// Point's cross product returning the destructor-free PointValue: RayTriOverlap's locals have no
// destructor, so the overlap stays small enough to inline its operators
namespace rayTri {
extern "C" PointValue __er__Q28IceMaths5PointCFRCQ28IceMaths5Point(const Point& a, const Point& b);
}

// OPCODE's ray-triangle overlap (OPC_RayTriOverlap.h, Moller-Trumbore): the hit into mStabbedFace.
inline BOOL RayCollider::RayTriOverlap(const Point& vert0, const Point& vert1, const Point& vert2)
{
    // Stats
    mNbRayPrimTests++;

    // Find vectors for two edges sharing vert0
    PointValue edge1 = __mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&vert1, vert0);
    PointValue edge2 = __mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&vert2, vert0);

    // Begin calculating determinant - also used to calculate U parameter
    PointValue pvec = rayTri::__er__Q28IceMaths5PointCFRCQ28IceMaths5Point(mDir, *pointOf(edge2));

    // If determinant is near zero, ray lies in plane of triangle
    f32 det = *pointOf(edge1) | *pointOf(pvec);

    if (mCulling) {
        if (det < 0.000001f) {
            return FALSE;
        }

        // Calculate distance from vert0 to ray origin
        PointValue tvec = __mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&mOrigin, vert0);

        // Calculate U parameter and test bounds
        mStabbedFace.mU = *pointOf(tvec) | *pointOf(pvec);
        if (mStabbedFace.mU < -mGeomEpsilon || mStabbedFace.mU > det + mGeomEpsilon) {
            return FALSE;
        }

        // Prepare to test V parameter
        PointValue qvec = rayTri::__er__Q28IceMaths5PointCFRCQ28IceMaths5Point(*pointOf(tvec), *pointOf(edge1));

        // Calculate V parameter and test bounds
        mStabbedFace.mV = mDir | *pointOf(qvec);
        if (mStabbedFace.mV < -mGeomEpsilon || mStabbedFace.mU + mStabbedFace.mV > det + mGeomEpsilon) {
            return FALSE;
        }

        // Calculate t, scale parameters, ray intersects triangle
        mStabbedFace.mDistance = *pointOf(edge2) | *pointOf(qvec);
        // Intersection point is valid if distance is positive (else it can just be a face behind the orig point)
        if (IR(mStabbedFace.mDistance) & 0x80000000) {
            return FALSE;
        }
        // Else go on
        f32 OneOverDet = 1.0f / det;
        mStabbedFace.mDistance *= OneOverDet;
        mStabbedFace.mU *= OneOverDet;
        mStabbedFace.mV *= OneOverDet;
    } else {
        // the non-culling branch
        if (det > gRayTriMinusEpsilon && det < 0.000001f) {
            return FALSE;
        }
        f32 OneOverDet = 1.0f / det;

        // Calculate distance from vert0 to ray origin
        PointValue tvec = __mi__Q28IceMaths5PointCFRCQ28IceMaths5Point(&mOrigin, vert0);

        // Calculate U parameter and test bounds
        mStabbedFace.mU = (*pointOf(tvec) | *pointOf(pvec)) * OneOverDet;
        if ((IR(mStabbedFace.mU) & 0x80000000) || IR(mStabbedFace.mU) > 0x3F800000) {
            return FALSE;
        }

        // prepare to test V parameter
        PointValue qvec = rayTri::__er__Q28IceMaths5PointCFRCQ28IceMaths5Point(*pointOf(tvec), *pointOf(edge1));

        // Calculate V parameter and test bounds
        mStabbedFace.mV = (mDir | *pointOf(qvec)) * OneOverDet;
        if ((IR(mStabbedFace.mV) & 0x80000000) || mStabbedFace.mU + mStabbedFace.mV > 1.0f) {
            return FALSE;
        }

        // Calculate t, ray intersects triangle
        mStabbedFace.mDistance = (*pointOf(edge2) | *pointOf(qvec)) * OneOverDet;
        // Intersection point is valid if distance is positive (else it can just be a face behind the orig point)
        if (IR(mStabbedFace.mDistance) & 0x80000000) {
            return FALSE;
        }
    }
    return TRUE;
}

// OPCODE's HANDLE_CONTACT / SEGMENT_PRIM (OPC_RayCollider.cpp)
#define HANDLE_CONTACT(prim_index, flag)                                                                   \
    /* Set contact status */                                                                               \
    mNbIntersections++;                                                                                              \
    mFlags |= flag;                                                                                        \
                                                                                                           \
    /* In any case the contact has been found and recorded in mStabbedFace */                              \
    mStabbedFace.mFaceID = prim_index;                                                                     \
                                                                                                           \
    if (mStabbedFaces) {                                                                                   \
        if (!mClosestHit || !(mStabbedFaces->GetNbEntries() >> 2)) {                                       \
            addPrimitives(*mStabbedFaces, (const udword*)&mStabbedFace, 4);                                \
        } else {                                                                                           \
            /* We only keep closest hit */                                                                 \
            CollisionFace* Current = (CollisionFace*)mStabbedFaces->GetEntries();                          \
            if (Current && mStabbedFace.mDistance < Current->mDistance) {                                  \
                *Current = mStabbedFace;                                                                   \
            }                                                                                              \
        }                                                                                                  \
    }

#define SEGMENT_PRIM(prim_index, flag)                                                                     \
    {                                                                                                      \
        /* Request vertices from the app */                                                                \
        const MeshInterface* mesh = (const MeshInterface*)mIMesh;                                          \
        const IndexedTriangle* tri = &mesh->mTris[prim_index];                                             \
        VertexPointers VP;                                                                                 \
        VP.Vertex[0] = &mesh->mVerts[tri->mVRef[0]];                                                       \
        VP.Vertex[1] = &mesh->mVerts[tri->mVRef[1]];                                                       \
        VP.Vertex[2] = &mesh->mVerts[tri->mVRef[2]];                                                       \
                                                                                                           \
        /* Perform ray-tri overlap test and return */                                                      \
        if (RayTriOverlap(*VP.Vertex[0], *VP.Vertex[1], *VP.Vertex[2])) {                                  \
            /* Intersection point is valid if dist < segment length; dist > 0 so integers will do */       \
            if (IR(mStabbedFace.mDistance) < IR(mMaxDist)) {                                               \
                HANDLE_CONTACT(prim_index, flag)                                                           \
            }                                                                                              \
        }                                                                                                  \
    }

// OPCODE 1.3's RayCollider::InitQuery (OPC_RayCollider.cpp).
BOOL RayCollider::InitQuery(const Ray& world_ray, const Matrix4x4* world, udword* face_id)
{
    // Reset stats & contact status
    mFlags &= ~0xC;
    mNbRayBVTests = 0;
    mNbRayPrimTests = 0;
    mNbIntersections = 0;
    if (mStabbedFaces) {
        mStabbedFaces->Reset();
    }

    // Compute ray in local space
    // The (Origin/Dir) form is needed for the ray-triangle test anyway (even for segment tests)
    if (world) {
        Matrix3x3 InvWorld = *world;
        mDir = __ml__Q28IceMaths9Matrix3x3CFRCQ28IceMaths5Point(InvWorld, world_ray.mDir);

        Matrix4x4 World;
        InvertPRMatrix(World, *world);
        mOrigin = world_ray.mOrig * World;
    } else {
        mDir = world_ray.mDir;
        mOrigin = world_ray.mOrig;
    }

    // 4) Special case: 1-triangle meshes [Opcode 1.3]
    const BaseModel* model = (const BaseModel*)mCurrentModel;
    if (model && (model->mModelCode & 4)) {
        // We simply perform the BV-Prim overlap test each time. We assume single triangle has index 0.
        if (!(mFlags & 0x10)) {
            // Perform overlap test between the unique triangle and the ray (and set contact status if needed)
            SEGMENT_PRIM((udword)0, 4)

            // Return immediately regardless of status
            return TRUE;
        }
    }

    // Check temporal coherence :

    // Test previously colliding primitives first
    if ((mFlags & 2) && (mFlags & 1) && face_id && *face_id != 0xFFFFFFFF) {
        // Perform overlap test between the cached triangle and the ray (and set contact status if needed)
        SEGMENT_PRIM(*face_id, 0xC)

        // Return immediately if possible
        if (mFlags & 4) {
            return TRUE;
        }
    }

    // Precompute data (moved after temporal coherence since only needed for ray-AABB)
    if (IR(mMaxDist) != 0x7F7FFFFF) {
        // For Segment-AABB overlap
        mData = __ml__8IceMathsFfRCQ28IceMaths5Point(mDir, 0.5f) * mMaxDist;
        mData2 = mOrigin + mData;

        // Precompute mFDir;
        mFDir.x = fabsf(mData.x);
        mFDir.y = fabsf(mData.y);
        mFDir.z = fabsf(mData.z);
    } else {
        // Precompute mFDir;
        mFDir.x = fabsf(mDir.x);
        mFDir.y = fabsf(mDir.y);
        mFDir.z = fabsf(mDir.z);
    }

    return FALSE;
}

#undef SEGMENT_PRIM
#undef HANDLE_CONTACT

bool RayCollider::Collide(const Ray& ray, const AABBTree* tree, IceCore::ContainerSizeT& touched)
{
    if (!tree) {
        return false;
    }
    if (InitQuery(ray)) {
        return true;
    }
    if (*(udword*)&mMaxDist != 0x7F7FFFFF) {
        _SegmentStab(tree, (IceCore::Container&)touched);
    } else {
        _RayStab(tree, (IceCore::Container&)touched);
    }
    return true;
}

// OPCODE's segment-box overlap (OPC_RayAABBOverlap.h).
inline BOOL RayCollider::SegmentAABBOverlap(const Point& center, const Point& extents)
{
    mNbRayBVTests++;

    f32 Dx = mData2.x - center.x;
    if (fabsf(Dx) > extents.x + mFDir.x) {
        return FALSE;
    }
    f32 Dy = mData2.y - center.y;
    if (fabsf(Dy) > extents.y + mFDir.y) {
        return FALSE;
    }
    f32 Dz = mData2.z - center.z;
    if (fabsf(Dz) > extents.z + mFDir.z) {
        return FALSE;
    }

    f32 f;
    f = mData.y * Dz - mData.z * Dy;
    if (fabsf(f) > extents.y * mFDir.z + extents.z * mFDir.y) {
        return FALSE;
    }
    f = mData.z * Dx - mData.x * Dz;
    if (fabsf(f) > extents.x * mFDir.z + extents.z * mFDir.x) {
        return FALSE;
    }
    f = mData.x * Dy - mData.y * Dx;
    if (fabsf(f) > extents.x * mFDir.y + extents.y * mFDir.x) {
        return FALSE;
    }

    return TRUE;
}

// OPCODE's ray-box overlap (OPC_RayAABBOverlap.h).
inline BOOL RayCollider::RayAABBOverlap(const Point& center, const Point& extents)
{
    mNbRayBVTests++;

    f32 Dx = mOrigin.x - center.x;
    if (GREATER(Dx, extents.x) && Dx * mDir.x >= 0.0f) {
        return FALSE;
    }
    f32 Dy = mOrigin.y - center.y;
    if (GREATER(Dy, extents.y) && Dy * mDir.y >= 0.0f) {
        return FALSE;
    }
    f32 Dz = mOrigin.z - center.z;
    if (GREATER(Dz, extents.z) && Dz * mDir.z >= 0.0f) {
        return FALSE;
    }

    f32 f;
    f = mDir.y * Dz - mDir.z * Dy;
    if (fabsf(f) > extents.y * mFDir.z + extents.z * mFDir.y) {
        return FALSE;
    }
    f = mDir.z * Dx - mDir.x * Dz;
    if (fabsf(f) > extents.x * mFDir.z + extents.z * mFDir.x) {
        return FALSE;
    }
    f = mDir.x * Dy - mDir.y * Dx;
    if (fabsf(f) > extents.x * mFDir.y + extents.y * mFDir.x) {
        return FALSE;
    }

    return TRUE;
}

void RayCollider::_SegmentStab(const AABBTreeNode* node, IceCore::Container& box_indices)
{
    // Test the box against the segment
    Point Center, Extents;
    node->mBV.GetCenter(Center);
    node->mBV.GetExtents(Extents);
    if (!SegmentAABBOverlap(Center, Extents)) {
        return;
    }

    if (!node->GetPos()) {
        const udword* prims = node->mNodePrimitives;
        addPrimitives(box_indices, prims, node->mNbPrimitives);
    } else {
        _SegmentStab(node->GetPos(), box_indices);
        _SegmentStab(node->GetNeg(), box_indices);
    }
}

void RayCollider::_RayStab(const AABBTreeNode* node, IceCore::Container& box_indices)
{
    // Test the box against the ray
    Point Center, Extents;
    node->mBV.GetCenter(Center);
    node->mBV.GetExtents(Extents);
    if (!RayAABBOverlap(Center, Extents)) {
        return;
    }

    if (!node->GetPos()) {
        mFlags |= 4;
        addPrimitives(box_indices, node->mNodePrimitives, node->mNbPrimitives);
    } else {
        _RayStab(node->GetPos(), box_indices);
        _RayStab(node->GetNeg(), box_indices);
    }
}

HybridRayCollider::HybridRayCollider() {}

HybridRayCollider::~HybridRayCollider() {}
