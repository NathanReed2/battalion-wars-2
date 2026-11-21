// OPC_SphereCollider: OPCODE's sphere collider.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

// OPCODE's sphere-triangle overlap (OPC_SphereTriOverlap.h, out of line).
BOOL SphereCollider::SphereTriOverlap(const Point& vert0, const Point& vert1, const Point& vert2)
{
    // Stats
    mNbVolumePrimTests++;

    // Early exit if one of the vertices is inside the sphere
    Point kDiff = vert2 - mCenter;
    f32 fC = kDiff | kDiff;
    if (fC <= mRadius2) {
        return TRUE;
    }

    kDiff = vert1 - mCenter;
    fC = kDiff | kDiff;
    if (fC <= mRadius2) {
        return TRUE;
    }

    kDiff = vert0 - mCenter;
    fC = kDiff | kDiff;
    if (fC <= mRadius2) {
        return TRUE;
    }

    // Else do the full distance test
    Point TriEdge0 = vert1 - vert0;
    Point TriEdge1 = vert2 - vert0;

    f32 fA00 = TriEdge0 | TriEdge0;
    f32 fA01 = TriEdge0 | TriEdge1;
    f32 fA11 = TriEdge1 | TriEdge1;
    f32 fB0 = kDiff | TriEdge0;
    f32 fB1 = kDiff | TriEdge1;
    f32 fDet = fabsf(fA00 * fA11 - fA01 * fA01);
    f32 u = fA01 * fB1 - fA11 * fB0;
    f32 v = fA01 * fB0 - fA00 * fB1;
    f32 SqrDist;

    if (u + v <= fDet) {
        if (u < 0.0f) {
            if (v < 0.0f) { // region 4
                if (fB0 < 0.0f) {
                    if (-fB0 >= fA00) {
                        SqrDist = fA00 + 2.0f * fB0 + fC;
                    } else {
                        u = -fB0 / fA00;
                        SqrDist = fB0 * u + fC;
                    }
                } else {
                    if (fB1 >= 0.0f) {
                        SqrDist = fC;
                    } else if (-fB1 >= fA11) {
                        SqrDist = fA11 + 2.0f * fB1 + fC;
                    } else {
                        v = -fB1 / fA11;
                        SqrDist = fB1 * v + fC;
                    }
                }
            } else { // region 3
                if (fB1 >= 0.0f) {
                    SqrDist = fC;
                } else if (-fB1 >= fA11) {
                    SqrDist = fA11 + 2.0f * fB1 + fC;
                } else {
                    v = -fB1 / fA11;
                    SqrDist = fB1 * v + fC;
                }
            }
        } else if (v < 0.0f) { // region 5
            if (fB0 >= 0.0f) {
                SqrDist = fC;
            } else if (-fB0 >= fA00) {
                SqrDist = fA00 + 2.0f * fB0 + fC;
            } else {
                u = -fB0 / fA00;
                SqrDist = fB0 * u + fC;
            }
        } else { // region 0
            // minimum at interior point
            if (fDet == 0.0f) {
                SqrDist = 3.402823466e+38f;
            } else {
                f32 fInvDet = 1.0f / fDet;
                u *= fInvDet;
                v *= fInvDet;
                SqrDist = u * (fA00 * u + fA01 * v + 2.0f * fB0) + v * (fA01 * u + fA11 * v + 2.0f * fB1) + fC;
            }
        }
    } else {
        f32 fTmp0, fTmp1, fNumer, fDenom;

        if (u < 0.0f) { // region 2
            fTmp0 = fA01 + fB0;
            fTmp1 = fA11 + fB1;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    SqrDist = fA00 + 2.0f * fB0 + fC;
                } else {
                    u = fNumer / fDenom;
                    v = 1.0f - u;
                    SqrDist = u * (fA00 * u + fA01 * v + 2.0f * fB0) + v * (fA01 * u + fA11 * v + 2.0f * fB1) + fC;
                }
            } else {
                if (fTmp1 <= 0.0f) {
                    SqrDist = fA11 + 2.0f * fB1 + fC;
                } else if (fB1 >= 0.0f) {
                    SqrDist = fC;
                } else {
                    v = -fB1 / fA11;
                    SqrDist = fB1 * v + fC;
                }
            }
        } else if (v < 0.0f) { // region 6
            fTmp0 = fA01 + fB1;
            fTmp1 = fA00 + fB0;
            if (fTmp1 > fTmp0) {
                fNumer = fTmp1 - fTmp0;
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    SqrDist = fA11 + 2.0f * fB1 + fC;
                } else {
                    v = fNumer / fDenom;
                    u = 1.0f - v;
                    SqrDist = u * (fA00 * u + fA01 * v + 2.0f * fB0) + v * (fA01 * u + fA11 * v + 2.0f * fB1) + fC;
                }
            } else {
                if (fTmp1 <= 0.0f) {
                    SqrDist = fA00 + 2.0f * fB0 + fC;
                } else if (fB0 >= 0.0f) {
                    SqrDist = fC;
                } else {
                    u = -fB0 / fA00;
                    SqrDist = fB0 * u + fC;
                }
            }
        } else { // region 1
            fNumer = fA11 + fB1 - fA01 - fB0;
            if (fNumer <= 0.0f) {
                SqrDist = fA11 + 2.0f * fB1 + fC;
            } else {
                fDenom = fA00 - 2.0f * fA01 + fA11;
                if (fNumer >= fDenom) {
                    SqrDist = fA00 + 2.0f * fB0 + fC;
                } else {
                    u = fNumer / fDenom;
                    v = 1.0f - u;
                    SqrDist = u * (fA00 * u + fA01 * v + 2.0f * fB0) + v * (fA01 * u + fA11 * v + 2.0f * fB1) + fC;
                }
            }
        }
    }

    return fabsf(SqrDist) < mRadius2;
}

// ---- the sphere collider TU ----

SphereCollider::SphereCollider()
{
    mCenter.Zero();
    mRadius2 = 0.0f;
}

SphereCollider::~SphereCollider() {}

#define SPHERE_PRIM(prim_index, flag)                                                                      \
    {                                                                                                      \
        const MeshInterface* mesh = (const MeshInterface*)mIMesh;                                          \
        const IndexedTriangle* tri = &mesh->mTris[prim_index];                                             \
        VertexPointers VP;                                                                                 \
        VP.Vertex[0] = &mesh->mVerts[tri->mVRef[0]];                                                       \
        VP.Vertex[1] = &mesh->mVerts[tri->mVRef[1]];                                                       \
        VP.Vertex[2] = &mesh->mVerts[tri->mVRef[2]];                                                       \
        if (SphereTriOverlap(*VP.Vertex[0], *VP.Vertex[1], *VP.Vertex[2])) {                               \
            mFlags |= flag;                                                                                \
            mTouchedPrimitives->Add((udword)prim_index);                                                   \
        }                                                                                                  \
    }

// OPCODE 1.3's SphereCollider::InitQuery (OPC_SphereCollider.cpp).
BOOL SphereCollider::InitQuery(SphereCache& cache, const Sphere& sphere, const Matrix4x4* worlds,
                               const Matrix4x4* worldm)
{
    // 1) Call the base method
    mNbVolumeBVTests = 0;
    mNbVolumePrimTests = 0;
    mFlags &= ~0xC;

    // 2) Compute sphere in model space
    mRadius2 = sphere.mRadius * sphere.mRadius;
    mCenter = sphere.mCenter;
    if (worlds) {
        transformPoint(mCenter, *worlds);
    }
    if (worldm) {
        Matrix4x4 InvWorldM;
        InvertPRMatrix(InvWorldM, *worldm);
        transformPoint(mCenter, InvWorldM);
    }

    // 3) Setup destination pointer
    mTouchedPrimitives = cache.TouchedPrimitives;

    // 4) Special case: 1-triangle meshes
    const BaseModel* model = (const BaseModel*)mCurrentModel;
    if (model && (model->mModelCode & 4)) {
        if (!(mFlags & 0x10)) {
            if (mTouchedPrimitives->mCurNbEntries) {
                mTouchedPrimitives->mCurNbEntries = 0;
            }
            SPHERE_PRIM((udword)0, 4)
            return TRUE;
        }
    }

    // 5) Check temporal coherence
    if (mFlags & 2) {
        if (mFlags & 1) {
            if (mTouchedPrimitives->GetNbEntries()) {
                udword PreviouslyTouchedFace = mTouchedPrimitives->GetEntries()[0];
                if (mTouchedPrimitives->mCurNbEntries) {
                    mTouchedPrimitives->mCurNbEntries = 0;
                }
                SPHERE_PRIM(PreviouslyTouchedFace, 0xC)
                if (mFlags & 4) {
                    return TRUE;
                }
            }
        } else {
            // The new sphere inside the previous fat one
            f32 r = PxFastSqrt(cache.FatRadius2) - sphere.mRadius;
            if (IsCacheValid(cache)) {
                if (cache.Center.SquareDistance(mCenter) < r * r) {
                    if (mTouchedPrimitives->mCurNbEntries) {
                        mFlags |= 0xC;
                    }
                    return TRUE;
                }
            }
            if (mTouchedPrimitives->mCurNbEntries) {
                mTouchedPrimitives->mCurNbEntries = 0;
            }
            mRadius2 *= cache.FatCoeff;
            cache.Center = mCenter;
            cache.FatRadius2 = mRadius2;
        }
    } else {
        if (mTouchedPrimitives->mCurNbEntries) {
            mTouchedPrimitives->mCurNbEntries = 0;
        }
    }
    return FALSE;
}

#undef SPHERE_PRIM

bool SphereCollider::Collide(SphereCache& cache, const Sphere& sphere, const AABBTree* tree)
{
    if (!tree) {
        return false;
    }
    if (InitQuery(cache, sphere)) {
        return true;
    }
    _Collide(tree);
    return true;
}

// OPCODE's sphere-box overlap (OPC_SphereAABBOverlap.h): the squared distance from the sphere's center to the box.
inline BOOL SphereCollider::SphereAABBOverlap(const Point& center, const Point& extents)
{
    // Stats
    mNbVolumeBVTests++;

    f32 d = 0.0f;

    // find the square of the distance from the sphere to the box
    f32 tmp, s;

    tmp = mCenter.x - center.x;
    s = tmp + extents.x;
    if (s < 0.0f) {
        d += s * s;
        if (d > mRadius2) {
            return FALSE;
        }
    } else {
        s = tmp - extents.x;
        if (s > 0.0f) {
            d += s * s;
            if (d > mRadius2) {
                return FALSE;
            }
        }
    }

    tmp = mCenter.y - center.y;
    s = tmp + extents.y;
    if (s < 0.0f) {
        d += s * s;
        if (d > mRadius2) {
            return FALSE;
        }
    } else {
        s = tmp - extents.y;
        if (s > 0.0f) {
            d += s * s;
            if (d > mRadius2) {
                return FALSE;
            }
        }
    }

    tmp = mCenter.z - center.z;
    s = tmp + extents.z;
    if (s < 0.0f) {
        d += s * s;
        if (d > mRadius2) {
            return FALSE;
        }
    } else {
        s = tmp - extents.z;
        if (s > 0.0f) {
            d += s * s;
            if (d > mRadius2) {
                return FALSE;
            }
        }
    }

    return d <= mRadius2;
}

// OPCODE's SphereContainsBox: all 8 box vertices inside the sphere.
inline BOOL SphereCollider::SphereContainsBox(const Point& bc, const Point& be)
{
    Point p;
    p.x = bc.x + be.x;
    p.y = bc.y + be.y;
    p.z = bc.z + be.z;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x - be.x;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x + be.x;
    p.y = bc.y - be.y;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x - be.x;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x + be.x;
    p.y = bc.y + be.y;
    p.z = bc.z - be.z;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x - be.x;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x + be.x;
    p.y = bc.y - be.y;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }
    p.x = bc.x - be.x;
    if (mCenter.SquareDistance(p) >= mRadius2) {
        return FALSE;
    }

    return TRUE;
}

// OPCODE 1.3's SphereCollider::_Collide for a normal AABB tree (OPC_SphereCollider.cpp).
void SphereCollider::_Collide(const AABBTreeNode* node)
{
    // Perform Sphere-AABB overlap test
    Point center;
    node->mBV.GetCenter(center);
    Point extents;
    node->mBV.GetExtents(extents);
    if (!SphereAABBOverlap(center, extents)) {
        return;
    }

    if (!node->GetPos() || SphereContainsBox(center, extents)) {
        mFlags |= 4;
        const udword* prims = node->mNodePrimitives;
        addPrimitives(*mTouchedPrimitives, prims, node->mNbPrimitives);
    } else {
        _Collide(node->GetPos());
        _Collide(node->GetNeg());
    }
}

HybridSphereCollider::HybridSphereCollider() {}

HybridSphereCollider::~HybridSphereCollider() {}
