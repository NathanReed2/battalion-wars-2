// OPC_TreeCollider: OPCODE's tree collider, VolumeCollider, the segment / ray / sphere box tests,
// Magic Software's line-box distance and ICE's AABB helpers.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

typedef void* ctor_dtor_ptr; // runtime/NMWException.h
extern "C" void __construct_array(void*, ctor_dtor_ptr, ctor_dtor_ptr, unsigned long, unsigned long);
extern "C" void __destroy_arr(void*, ctor_dtor_ptr, unsigned long, unsigned long);
extern "C" Point* __ct__Q28IceMaths5PointFv(Point* self); // Point's out-of-line constructor
extern "C" void* __dt__Q28IceMaths5PointFv(void* self, int flag);    // Point's out-of-line destructor
extern "C" Collider* __ct__Q26Opcode8ColliderFv(Collider* self);
extern "C" Collider* __dt__Q26Opcode8ColliderFv(Collider* self, int flag);
extern "C" IceCore::Container* __ct__Q27IceCore9ContainerFv(IceCore::Container* self);
extern "C" IceCore::Container* __dt__Q27IceCore9ContainerFv(IceCore::Container* self, int flag);
extern "C" const void* __vt__Q26Opcode16AABBTreeCollider[]; // AABBTreeCollider's table
extern "C" void __dl__FPv(void* block);

// AABBTreeCollider's constructor: Collider's, the table pointer, the pair container, the meshes and counters
// cleared, mLeafVerts built over Point's out-of-line constructor and destructor, both full tests on
extern "C" AABBTreeCollider* __ct__Q26Opcode16AABBTreeColliderFv(AABBTreeCollider* self)
{
    __ct__Q26Opcode8ColliderFv(self);
    *(const void***)self = __vt__Q26Opcode16AABBTreeCollider;
    __ct__Q27IceCore9ContainerFv(&self->mPairs);
    self->mIMesh0 = 0;
    self->mIMesh1 = 0;
    self->mNbBVBVTests = 0;
    self->mNbPrimPrimTests = 0;
    self->mNbBVPrimTests = 0;
    __construct_array(self->mLeafVerts, (ctor_dtor_ptr)__ct__Q28IceMaths5PointFv, (ctor_dtor_ptr)__dt__Q28IceMaths5PointFv, sizeof(Point), 3);
    self->mFullBoxBoxTest = true;
    self->mFullPrimBoxTest = true;
    return self;
}

// AABBTreeCollider's destructor: mLeafVerts destroyed, the pair container's, Collider's, then global delete
// under the flag
extern "C" AABBTreeCollider* __dt__Q26Opcode16AABBTreeColliderFv(AABBTreeCollider* self, int flag)
{
    if (self) {
        __destroy_arr(self->mLeafVerts, (ctor_dtor_ptr)__dt__Q28IceMaths5PointFv, sizeof(Point), 3);
        __dt__Q27IceCore9ContainerFv(&self->mPairs, -1);
        __dt__Q26Opcode8ColliderFv(self, 0);
        if (flag > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

const char* AABBTreeCollider::ValidateSettings()
{
    if ((mFlags & 2) && !(mFlags & 1)) {
        return "Temporal coherence only works with First contact mode!";
    }
    return 0;
}

VolumeCollider::VolumeCollider()
    : mTouchedPrimitives(0), mNbVolumeBVTests(0), mNbVolumePrimTests(0)
{
}

VolumeCollider::~VolumeCollider()
{
    mTouchedPrimitives = 0;
}

const char* VolumeCollider::ValidateSettings()
{
    return 0;
}

void VolumeCollider::_Dump(const AABBNoLeafNode* node)
{
    if (node->HasPosLeaf()) {
        mTouchedPrimitives->Add(node->GetPosPrimitive());
    } else {
        _Dump(node->GetPos());
    }
    if (ContactFound()) {
        return;
    }
    if (node->HasNegLeaf()) {
        mTouchedPrimitives->Add(node->GetNegPrimitive());
    } else {
        _Dump(node->GetNeg());
    }
}

void VolumeCollider::_Dump(const AABBQuantizedNoLeafNode* node)
{
    if (node->HasPosLeaf()) {
        mTouchedPrimitives->Add(node->GetPosPrimitive());
    } else {
        _Dump(node->GetPos());
    }
    if (ContactFound()) {
        return;
    }
    if (node->HasNegLeaf()) {
        mTouchedPrimitives->Add(node->GetNegPrimitive());
    } else {
        _Dump(node->GetNeg());
    }
}

// The squared distance of point to the box (center, extents, rot), and its closest point in box space (Magic
// Software's point-box distance).
extern "C" f32 PointOBBSqrDist__3CtcFRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths9Matrix3x3PQ28IceMaths5Point(const Point& point, const Point& center, const Point& extents, const Matrix3x3& rot,
                           Point* closest)
{
    Point diff = point - center;
    Point c(diff | rot[0], diff | rot[1], diff | rot[2]);

    f32 sqrDistance = 0.0f;
    f32 delta;

    if (c.x < -extents.x) {
        delta = c.x + extents.x;
        sqrDistance += delta * delta;
        c.x = -extents.x;
    } else if (c.x > extents.x) {
        delta = c.x - extents.x;
        sqrDistance += delta * delta;
        c.x = extents.x;
    }
    if (c.y < -extents.y) {
        delta = c.y + extents.y;
        sqrDistance += delta * delta;
        c.y = -extents.y;
    } else if (c.y > extents.y) {
        delta = c.y - extents.y;
        sqrDistance += delta * delta;
        c.y = extents.y;
    }
    if (c.z < -extents.z) {
        delta = c.z + extents.z;
        sqrDistance += delta * delta;
        c.z = -extents.z;
    } else if (c.z > extents.z) {
        delta = c.z - extents.z;
        sqrDistance += delta * delta;
        c.z = extents.z;
    }

    if (closest) {
        *closest = c;
    }
    return sqrDistance;
}

// ---- the segment / ray / box overlap tests ----

BOOL Ctc::SegmentAABB(const Segment& segment, const Point& min, const Point& max)
{
    Point boxExtents, diff, dir;
    f32 fAWdU[3];

    dir.x = 0.5f * (segment.mP1.x - segment.mP0.x);
    boxExtents.x = 0.5f * (max.x - min.x);
    diff.x = 0.5f * ((segment.mP1.x + segment.mP0.x) - (max.x + min.x));
    fAWdU[0] = fabsf(dir.x);
    if (fabsf(diff.x) > boxExtents.x + fAWdU[0]) {
        return FALSE;
    }

    dir.y = 0.5f * (segment.mP1.y - segment.mP0.y);
    boxExtents.y = 0.5f * (max.y - min.y);
    diff.y = 0.5f * ((segment.mP1.y + segment.mP0.y) - (max.y + min.y));
    fAWdU[1] = fabsf(dir.y);
    if (fabsf(diff.y) > boxExtents.y + fAWdU[1]) {
        return FALSE;
    }

    dir.z = 0.5f * (segment.mP1.z - segment.mP0.z);
    boxExtents.z = 0.5f * (max.z - min.z);
    diff.z = 0.5f * ((segment.mP1.z + segment.mP0.z) - (max.z + min.z));
    fAWdU[2] = fabsf(dir.z);
    if (fabsf(diff.z) > boxExtents.z + fAWdU[2]) {
        return FALSE;
    }

    f32 f;
    f = dir.y * diff.z - dir.z * diff.y;
    if (fabsf(f) > boxExtents.y * fAWdU[2] + boxExtents.z * fAWdU[1]) {
        return FALSE;
    }
    f = dir.z * diff.x - dir.x * diff.z;
    if (fabsf(f) > boxExtents.x * fAWdU[2] + boxExtents.z * fAWdU[0]) {
        return FALSE;
    }
    f = dir.x * diff.y - dir.y * diff.x;
    if (fabsf(f) > boxExtents.x * fAWdU[1] + boxExtents.y * fAWdU[0]) {
        return FALSE;
    }
    return TRUE;
}

BOOL Ctc::RayAABB(const Ray& ray, const Point& min, const Point& max)
{
    Point boxExtents, diff;

    diff.x = ray.mOrig.x - ((max.x + min.x) * 0.5f);
    boxExtents.x = (max.x - min.x) * 0.5f;
    if (GREATER(diff.x, boxExtents.x) && diff.x * ray.mDir.x >= 0.0f) {
        return FALSE;
    }

    diff.y = ray.mOrig.y - ((max.y + min.y) * 0.5f);
    boxExtents.y = (max.y - min.y) * 0.5f;
    if (GREATER(diff.y, boxExtents.y) && diff.y * ray.mDir.y >= 0.0f) {
        return FALSE;
    }

    diff.z = ray.mOrig.z - ((max.z + min.z) * 0.5f);
    boxExtents.z = (max.z - min.z) * 0.5f;
    if (GREATER(diff.z, boxExtents.z) && diff.z * ray.mDir.z >= 0.0f) {
        return FALSE;
    }

    f32 fAWdU[3];
    IR(fAWdU[0]) = AIR(ray.mDir.x);
    IR(fAWdU[1]) = AIR(ray.mDir.y);
    IR(fAWdU[2]) = AIR(ray.mDir.z);

    f32 f;
    f = ray.mDir.y * diff.z - ray.mDir.z * diff.y;
    if (fabsf(f) > boxExtents.y * fAWdU[2] + boxExtents.z * fAWdU[1]) {
        return FALSE;
    }
    f = ray.mDir.z * diff.x - ray.mDir.x * diff.z;
    if (fabsf(f) > boxExtents.x * fAWdU[2] + boxExtents.z * fAWdU[0]) {
        return FALSE;
    }
    f = ray.mDir.x * diff.y - ray.mDir.y * diff.x;
    if (fabsf(f) > boxExtents.x * fAWdU[1] + boxExtents.y * fAWdU[0]) {
        return FALSE;
    }
    return TRUE;
}

// ---- Magic Software's line-box distance ----

// The line leaves the box through face i0: the closest edge or corner of the i1 / i2 sides (Magic Software's Face).
void Face(int i0, int i1, int i2, Point& pnt, const Point& dir, const Point& extents, const Point& PmE,
          f32* pfLParam, f32& rfSqrDistance)
{
    Point PpE;
    f32 fLSqr, fInv, fTmp, fParam, fT, fDelta;

    (&PpE.x)[i1] = pnt[i1] + extents[i1];
    (&PpE.x)[i2] = pnt[i2] + extents[i2];
    if (dir[i0] * PpE[i1] >= dir[i1] * PmE[i0]) {
        if (dir[i0] * PpE[i2] >= dir[i2] * PmE[i0]) {
            // v[i1] >= -e[i1], v[i2] >= -e[i2] (distance = 0)
            if (pfLParam) {
                (&pnt.x)[i0] = extents[i0];
                fInv = 1.0f / dir[i0];
                (&pnt.x)[i1] -= dir[i1] * PmE[i0] * fInv;
                (&pnt.x)[i2] -= dir[i2] * PmE[i0] * fInv;
                *pfLParam = -PmE[i0] * fInv;
            }
        } else {
            fLSqr = dir[i0] * dir[i0] + dir[i2] * dir[i2];
            fTmp = fLSqr * PpE[i1] - dir[i1] * (dir[i0] * PmE[i0] + dir[i2] * PpE[i2]);
            if (fTmp <= 2.0f * fLSqr * extents[i1]) {
                fT = fTmp / fLSqr;
                fLSqr += dir[i1] * dir[i1];
                fTmp = PpE[i1] - fT;
                fDelta = dir[i0] * PmE[i0] + dir[i1] * fTmp + dir[i2] * PpE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += PmE[i0] * PmE[i0] + fTmp * fTmp + PpE[i2] * PpE[i2] + fDelta * fParam;

                if (pfLParam) {
                    *pfLParam = fParam;
                    (&pnt.x)[i0] = extents[i0];
                    (&pnt.x)[i1] = fT - extents[i1];
                    (&pnt.x)[i2] = -extents[i2];
                }
            } else {
                fLSqr += dir[i1] * dir[i1];
                fDelta = dir[i0] * PmE[i0] + dir[i1] * PmE[i1] + dir[i2] * PpE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += PmE[i0] * PmE[i0] + PmE[i1] * PmE[i1] + PpE[i2] * PpE[i2] + fDelta * fParam;

                if (pfLParam) {
                    *pfLParam = fParam;
                    (&pnt.x)[i0] = extents[i0];
                    (&pnt.x)[i1] = extents[i1];
                    (&pnt.x)[i2] = -extents[i2];
                }
            }
        }
    } else {
        if (dir[i0] * PpE[i2] >= dir[i2] * PmE[i0]) {
            fLSqr = dir[i0] * dir[i0] + dir[i1] * dir[i1];
            fTmp = fLSqr * PpE[i2] - dir[i2] * (dir[i0] * PmE[i0] + dir[i1] * PpE[i1]);
            if (fTmp <= 2.0f * fLSqr * extents[i2]) {
                fT = fTmp / fLSqr;
                fLSqr += dir[i2] * dir[i2];
                fTmp = PpE[i2] - fT;
                fDelta = dir[i0] * PmE[i0] + dir[i1] * PpE[i1] + dir[i2] * fTmp;
                fParam = -fDelta / fLSqr;
                rfSqrDistance += PmE[i0] * PmE[i0] + PpE[i1] * PpE[i1] + fTmp * fTmp + fDelta * fParam;

                if (pfLParam) {
                    *pfLParam = fParam;
                    (&pnt.x)[i0] = extents[i0];
                    (&pnt.x)[i1] = -extents[i1];
                    (&pnt.x)[i2] = fT - extents[i2];
                }
            } else {
                fLSqr += dir[i2] * dir[i2];
                fDelta = dir[i0] * PmE[i0] + dir[i1] * PpE[i1] + dir[i2] * PmE[i2];
                fParam = -fDelta / fLSqr;
                rfSqrDistance += PmE[i0] * PmE[i0] + PpE[i1] * PpE[i1] + PmE[i2] * PmE[i2] + fDelta * fParam;

                if (pfLParam) {
                    *pfLParam = fParam;
                    (&pnt.x)[i0] = extents[i0];
                    (&pnt.x)[i1] = -extents[i1];
                    (&pnt.x)[i2] = extents[i2];
                }
            }
        } else {
            fLSqr = dir[i0] * dir[i0] + dir[i2] * dir[i2];
            fTmp = fLSqr * PpE[i1] - dir[i1] * (dir[i0] * PmE[i0] + dir[i2] * PpE[i2]);
            if (fTmp >= 0.0f) {
                // v[i1]-edge is closest
                if (fTmp <= 2.0f * fLSqr * extents[i1]) {
                    fT = fTmp / fLSqr;
                    fLSqr += dir[i1] * dir[i1];
                    fTmp = PpE[i1] - fT;
                    fDelta = dir[i0] * PmE[i0] + dir[i1] * fTmp + dir[i2] * PpE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += PmE[i0] * PmE[i0] + fTmp * fTmp + PpE[i2] * PpE[i2] + fDelta * fParam;

                    if (pfLParam) {
                        *pfLParam = fParam;
                        (&pnt.x)[i0] = extents[i0];
                        (&pnt.x)[i1] = fT - extents[i1];
                        (&pnt.x)[i2] = -extents[i2];
                    }
                } else {
                    fLSqr += dir[i1] * dir[i1];
                    fDelta = dir[i0] * PmE[i0] + dir[i1] * PmE[i1] + dir[i2] * PpE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += PmE[i0] * PmE[i0] + PmE[i1] * PmE[i1] + PpE[i2] * PpE[i2] + fDelta * fParam;

                    if (pfLParam) {
                        *pfLParam = fParam;
                        (&pnt.x)[i0] = extents[i0];
                        (&pnt.x)[i1] = extents[i1];
                        (&pnt.x)[i2] = -extents[i2];
                    }
                }
                return;
            }

            fLSqr = dir[i0] * dir[i0] + dir[i1] * dir[i1];
            fTmp = fLSqr * PpE[i2] - dir[i2] * (dir[i0] * PmE[i0] + dir[i1] * PpE[i1]);
            if (fTmp >= 0.0f) {
                // v[i2]-edge is closest
                if (fTmp <= 2.0f * fLSqr * extents[i2]) {
                    fT = fTmp / fLSqr;
                    fLSqr += dir[i2] * dir[i2];
                    fTmp = PpE[i2] - fT;
                    fDelta = dir[i0] * PmE[i0] + dir[i1] * PpE[i1] + dir[i2] * fTmp;
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += PmE[i0] * PmE[i0] + PpE[i1] * PpE[i1] + fTmp * fTmp + fDelta * fParam;

                    if (pfLParam) {
                        *pfLParam = fParam;
                        (&pnt.x)[i0] = extents[i0];
                        (&pnt.x)[i1] = -extents[i1];
                        (&pnt.x)[i2] = fT - extents[i2];
                    }
                } else {
                    fLSqr += dir[i2] * dir[i2];
                    fDelta = dir[i0] * PmE[i0] + dir[i1] * PpE[i1] + dir[i2] * PmE[i2];
                    fParam = -fDelta / fLSqr;
                    rfSqrDistance += PmE[i0] * PmE[i0] + PpE[i1] * PpE[i1] + PmE[i2] * PmE[i2] + fDelta * fParam;

                    if (pfLParam) {
                        *pfLParam = fParam;
                        (&pnt.x)[i0] = extents[i0];
                        (&pnt.x)[i1] = -extents[i1];
                        (&pnt.x)[i2] = extents[i2];
                    }
                }
                return;
            }

            // (v[i1], v[i2])-corner is closest
            fLSqr += dir[i2] * dir[i2];
            fDelta = dir[i0] * PmE[i0] + dir[i1] * PpE[i1] + dir[i2] * PpE[i2];
            fParam = -fDelta / fLSqr;
            rfSqrDistance += PmE[i0] * PmE[i0] + PpE[i1] * PpE[i1] + PpE[i2] * PpE[i2] + fDelta * fParam;

            if (pfLParam) {
                *pfLParam = fParam;
                (&pnt.x)[i0] = extents[i0];
                (&pnt.x)[i1] = -extents[i1];
                (&pnt.x)[i2] = -extents[i2];
            }
        }
    }
}

// The no-zero direction case: the face the line leaves the box through.
void CaseNoZeros(Point& pnt, const Point& dir, const Point& extents, f32* pfLParam, f32& rfSqrDistance)
{
    Point PmE(pnt.x - extents.x, pnt.y - extents.y, pnt.z - extents.z);

    f32 fProdDxPy = dir.x * PmE.y;
    f32 fProdDyPx = dir.y * PmE.x;
    f32 fProdDzPx, fProdDxPz, fProdDzPy, fProdDyPz;

    if (fProdDyPx >= fProdDxPy) {
        fProdDzPx = dir.z * PmE.x;
        fProdDxPz = dir.x * PmE.z;
        if (fProdDzPx >= fProdDxPz) {
            Face(0, 1, 2, pnt, dir, extents, PmE, pfLParam, rfSqrDistance);
        } else {
            Face(2, 0, 1, pnt, dir, extents, PmE, pfLParam, rfSqrDistance);
        }
    } else {
        fProdDzPy = dir.z * PmE.y;
        fProdDyPz = dir.y * PmE.z;
        if (fProdDzPy >= fProdDyPz) {
            Face(1, 2, 0, pnt, dir, extents, PmE, pfLParam, rfSqrDistance);
        } else {
            Face(2, 0, 1, pnt, dir, extents, PmE, pfLParam, rfSqrDistance);
        }
    }
}

// One zero direction component (i2): the line in the i0 / i1 plane against the box's corner, i2 clamped.
void Case0(int i0, int i1, int i2, Point& pnt, const Point& dir, const Point& extents, f32* pfLParam,
           f32& rfSqrDistance)
{
    f32 fPmE0 = pnt[i0] - extents[i0];
    f32 fPmE1 = pnt[i1] - extents[i1];
    f32 fProd1, fProd0;
    fProd0 = dir[i1] * fPmE0;
    fProd1 = dir[i0] * fPmE1;
    f32 fDelta, fInvLSqr, fInv;

    if (fProd0 >= fProd1) {
        (&pnt.x)[i0] = extents[i0];

        f32 fPpE1 = pnt[i1] + extents[i1];
        fDelta = fProd0 - dir[i0] * fPpE1;
        if (fDelta >= 0.0f) {
            fInvLSqr = 1.0f / (dir[i0] * dir[i0] + dir[i1] * dir[i1]);
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                (&pnt.x)[i1] = -extents[i1];
                *pfLParam = -(dir[i0] * fPmE0 + dir[i1] * fPpE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / dir[i0];
                (&pnt.x)[i1] = pnt[i1] - fProd0 * fInv;
                *pfLParam = -fPmE0 * fInv;
            }
        }
    } else {
        (&pnt.x)[i1] = extents[i1];

        f32 fPpE0 = pnt[i0] + extents[i0];
        fDelta = fProd1 - dir[i1] * fPpE0;
        if (fDelta >= 0.0f) {
            fInvLSqr = 1.0f / (dir[i0] * dir[i0] + dir[i1] * dir[i1]);
            rfSqrDistance += fDelta * fDelta * fInvLSqr;
            if (pfLParam) {
                (&pnt.x)[i0] = -extents[i0];
                *pfLParam = -(dir[i0] * fPpE0 + dir[i1] * fPmE1) * fInvLSqr;
            }
        } else {
            if (pfLParam) {
                fInv = 1.0f / dir[i1];
                (&pnt.x)[i0] = pnt[i0] - fProd1 * fInv;
                *pfLParam = -fPmE1 * fInv;
            }
        }
    }

    if (pnt[i2] < -extents[i2]) {
        fDelta = pnt[i2] + extents[i2];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i2] = -extents[i2];
    } else if (pnt[i2] > extents[i2]) {
        fDelta = pnt[i2] - extents[i2];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i2] = extents[i2];
    }
}

// Two zero direction components: i0 moves, i1 / i2 are clamped.
void Case00(int i0, int i1, int i2, Point& pnt, const Point& dir, const Point& extents, f32* pfLParam,
            f32& rfSqrDistance)
{
    f32 fDelta;

    if (pfLParam) {
        *pfLParam = (extents[i0] - pnt[i0]) / dir[i0];
    }

    (&pnt.x)[i0] = extents[i0];

    if (pnt[i1] < -extents[i1]) {
        fDelta = pnt[i1] + extents[i1];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i1] = -extents[i1];
    } else if (pnt[i1] > extents[i1]) {
        fDelta = pnt[i1] - extents[i1];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i1] = extents[i1];
    }

    if (pnt[i2] < -extents[i2]) {
        fDelta = pnt[i2] + extents[i2];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i2] = -extents[i2];
    } else if (pnt[i2] > extents[i2]) {
        fDelta = pnt[i2] - extents[i2];
        rfSqrDistance += fDelta * fDelta;
        (&pnt.x)[i2] = extents[i2];
    }
}

// A zero direction: the point clamped to the box.
void Case000(Point& pnt, const Point& extents, f32& rfSqrDistance)
{
    f32 fDelta;

    if (pnt.x < -extents.x) {
        fDelta = pnt.x + extents.x;
        rfSqrDistance += fDelta * fDelta;
        pnt.x = -extents.x;
    } else if (pnt.x > extents.x) {
        fDelta = pnt.x - extents.x;
        rfSqrDistance += fDelta * fDelta;
        pnt.x = extents.x;
    }

    if (pnt.y < -extents.y) {
        fDelta = pnt.y + extents.y;
        rfSqrDistance += fDelta * fDelta;
        pnt.y = -extents.y;
    } else if (pnt.y > extents.y) {
        fDelta = pnt.y - extents.y;
        rfSqrDistance += fDelta * fDelta;
        pnt.y = extents.y;
    }

    if (pnt.z < -extents.z) {
        fDelta = pnt.z + extents.z;
        rfSqrDistance += fDelta * fDelta;
        pnt.z = -extents.z;
    } else if (pnt.z > extents.z) {
        fDelta = pnt.z - extents.z;
        rfSqrDistance += fDelta * fDelta;
        pnt.z = extents.z;
    }
}

// The squared distance of a line to the box (Magic Software's line-box distance); pfLParam gets the line's
// parameter and the three pointers the closest box point in box space.
extern "C" f32 LineOBBSqrDist__FRCQ28IceMaths3RayRCQ28IceMaths3OBBPfPfPfPf(const Ray& line, const OBB& box, f32* pfLParam, f32* pfBParam0, f32* pfBParam1,
                           f32* pfBParam2)
{
    // compute coordinates of line in box coordinate system
    Point kDiff = line.mOrig - box.mCenter;
    Point kPnt(kDiff | box.mRot[0], kDiff | box.mRot[1], kDiff | box.mRot[2]);
    Point kDir(line.mDir | box.mRot[0], line.mDir | box.mRot[1], line.mDir | box.mRot[2]);

    // Apply reflections so that direction vector has nonnegative components.
    bool bReflect[3];
    udword i;
    for (i = 0; i < 3; i++) {
        if (kDir[i] < 0.0f) {
            (&kPnt.x)[i] = -kPnt[i];
            (&kDir.x)[i] = -kDir[i];
            bReflect[i] = true;
        } else {
            bReflect[i] = false;
        }
    }

    f32 fSqrDistance = 0.0f;

    if (kDir.x > 0.0f) {
        if (kDir.y > 0.0f) {
            if (kDir.z > 0.0f) {
                CaseNoZeros(kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            } else {
                Case0(0, 1, 2, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            }
        } else {
            if (kDir.z > 0.0f) {
                Case0(0, 2, 1, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            } else {
                Case00(0, 1, 2, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            }
        }
    } else {
        if (kDir.y > 0.0f) {
            if (kDir.z > 0.0f) {
                Case0(1, 2, 0, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            } else {
                Case00(1, 0, 2, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            }
        } else {
            if (kDir.z > 0.0f) {
                Case00(2, 0, 1, kPnt, kDir, box.mExtents, pfLParam, fSqrDistance);
            } else {
                Case000(kPnt, box.mExtents, fSqrDistance);
                if (pfLParam) {
                    *pfLParam = 0.0f;
                }
            }
        }
    }

    if (pfLParam) {
        // undo reflections
        for (i = 0; i < 3; i++) {
            if (bReflect[i]) {
                (&kPnt.x)[i] = -kPnt[i];
            }
        }

        *pfBParam0 = kPnt.x;
        *pfBParam1 = kPnt.y;
        *pfBParam2 = kPnt.z;
    }

    return fSqrDistance;
}

// The squared distance of a segment to the box (center, extents, rot): the line's distance when its closest
// parameter lies on the segment, else the nearer end point's (Magic Software's segment-box distance).
f32 SegmentOBBSqrDist(const Segment& segment, const Point& center, const Point& extents, const Matrix3x3& rot,
                      f32* t, Point* p)
{
    Point dir = segment.ComputeDirection();
    Ray line;
    line.mOrig = segment.mP0;
    line.mDir = dir;
    OBB box;
    box.mCenter = center;
    box.mExtents = extents;
    // Matrix3x3's copy constructor (ICE builds the box with OBB(center, extents, rot))
    memcpy(box.mRot.m, &rot.m, 9 * sizeof(f32));

    f32 fLP, fBP0, fBP1, fBP2;
    f32 fSqrDistance = LineOBBSqrDist__FRCQ28IceMaths3RayRCQ28IceMaths3OBBPfPfPfPf(line, box, &fLP, &fBP0, &fBP1, &fBP2);
    if (fLP >= 0.0f) {
        if (fLP <= 1.0f) {
            if (t) {
                *t = fLP;
            }
            if (p) {
                p->x = fBP0;
                p->y = fBP1;
                p->z = fBP2;
            }
            return fSqrDistance;
        } else {
            if (t) {
                *t = 1.0f;
            }
            return PointOBBSqrDist__3CtcFRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths9Matrix3x3PQ28IceMaths5Point(segment.mP1, center, extents, rot, p);
        }
    } else {
        if (t) {
            *t = 0.0f;
        }
        return PointOBBSqrDist__3CtcFRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths5PointRCQ28IceMaths9Matrix3x3PQ28IceMaths5Point(segment.mP0, center, extents, rot, p);
    }
}

// ---- ICE's box helpers ----

// ICE's sphere-box test (a loop over the three axes).
BOOL Ctc::SphereAABB(const Point& center, f32 radius, const Point& min, const Point& max)
{
    f32 d = 0.0f;
    f32 s;

    for (udword i = 0; i < 3; i++) {
        if (center[i] < min[i]) {
            s = center[i] - min[i];
            d += s * s;
        } else if (center[i] > max[i]) {
            s = center[i] - max[i];
            d += s * s;
        }
    }
    return d <= radius * radius;
}

void AABB::Add(const AABB& aabb)
{
    Point min;
    GetMin(min);
    Point tmp;
    aabb.GetMin(tmp);
    min.x = min.x < tmp.x ? min.x : tmp.x;
    min.y = min.y < tmp.y ? min.y : tmp.y;
    min.z = min.z < tmp.z ? min.z : tmp.z;
    Point max;
    GetMax(max);
    aabb.GetMax(tmp);
    max.x = max.x > tmp.x ? max.x : tmp.x;
    max.y = max.y > tmp.y ? max.y : tmp.y;
    max.z = max.z > tmp.z ? max.z : tmp.z;
    SetMinMax(min, max);
}

f32 AABB::MakeCube(AABB& cube) const
{
    Point ext;
    GetExtents(ext);
    f32 max = ext.x > (ext.y > ext.z ? ext.y : ext.z) ? ext.x : (ext.y > ext.z ? ext.y : ext.z);
    Point cnt;
    GetCenter(cnt);
    cube.SetCenterExtents(cnt, Point(max, max, max));
    return max;
}

// ICE's IsInside: the box holds this one
BOOL AABB::IsInside(const AABB& box) const
{
    if (box.GetMin(0) > GetMin(0)) {
        return FALSE;
    }
    if (box.GetMin(1) > GetMin(1)) {
        return FALSE;
    }
    if (box.GetMin(2) > GetMin(2)) {
        return FALSE;
    }
    if (box.GetMax(0) < GetMax(0)) {
        return FALSE;
    }
    if (box.GetMax(1) < GetMax(1)) {
        return FALSE;
    }
    if (box.GetMax(2) < GetMax(2)) {
        return FALSE;
    }
    return TRUE;
}

// AABB::ComputePoints: the eight corners.
extern "C" bool ComputePoints__Q28IceMaths4AABBCFPQ28IceMaths5Point(const AABB* box, Point* pts)
{
    if (!pts) {
        return false;
    }
    Point min;
    box->GetMin(min);
    Point max;
    box->GetMax(max);
    pts[0] = Point(min.x, min.y, min.z);
    pts[1] = Point(max.x, min.y, min.z);
    pts[2] = Point(max.x, max.y, min.z);
    pts[3] = Point(min.x, max.y, min.z);
    pts[4] = Point(min.x, min.y, max.z);
    pts[5] = Point(max.x, min.y, max.z);
    pts[6] = Point(max.x, max.y, max.z);
    pts[7] = Point(min.x, max.y, max.z);
    return true;
}

// The unit's vtables, written out as data: the classes are not declared with their virtual
// functions (or their tables are stored by hand), so the compiler does not emit them. The entries name the
// functions by their symbols.
extern "C" void InitQuery__Q26Opcode8ColliderFv();
extern "C" void ValidateSettings__Q26Opcode16AABBTreeColliderFv();

// AABBTreeCollider's vtable
extern "C" const void* __vt__Q26Opcode16AABBTreeCollider[] = {
    0, 0, (void*)__dt__Q26Opcode16AABBTreeColliderFv, (void*)ValidateSettings__Q26Opcode16AABBTreeColliderFv,
    (void*)InitQuery__Q26Opcode8ColliderFv, 0,
};
