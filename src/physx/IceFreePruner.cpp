// IceFreePruner: OPCODE's free pruner and the OBB-OBB separating axis test.

#include "physx/OpcodePruner.h"
#include "physx/OpcodeBoxPruning.h"
#include "physx/px_libc.h"
#include "physx/OpcodeHelpers.h"

using namespace IceMaths;
using namespace Opcode;

extern "C" double __fabs(double); // the fabs instruction

// Pooled powers of two other units hold.

// Separating axis test of two OBBs (extents, center, rotation each); without fullTest only the 6 face axes.
BOOL BoxBoxOverlap(const Point& e0, const Point& c0, const Matrix3x3& r0, const Point& e1, const Point& c1,
                   const Matrix3x3& r1, BOOL fullTest)
{
    // Translation, in A's frame
    Point v = c1 - c0;
    Point T(v | r0[0], v | r0[1], v | r0[2]);

    // B's basis in A's frame, and its absolute values
    f32 R[3][3];
    f32 FR[3][3];
    f32 ra, rb, t;
    udword i, k;
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            R[i][k] = r0[i] | r1[k];
            FR[i][k] = 1e-6f + fabsf(R[i][k]);
        }
    }

    // A's basis vectors
    for (i = 0; i < 3; i++) {
        ra = e0[i];
        rb = e1[0] * FR[i][0] + e1[1] * FR[i][1] + e1[2] * FR[i][2];
        t = fabsf(T[i]);
        if (t > ra + rb) {
            return FALSE;
        }
    }

    // B's basis vectors
    for (k = 0; k < 3; k++) {
        ra = e0[0] * FR[0][k] + e0[1] * FR[1][k] + e0[2] * FR[2][k];
        rb = e1[k];
        t = fabsf(T[0] * R[0][k] + T[1] * R[1][k] + T[2] * R[2][k]);
        if (t > ra + rb) {
            return FALSE;
        }
    }

    if (fullTest) {
        ra = e0[1] * FR[2][0] + e0[2] * FR[1][0];
        rb = e1[1] * FR[0][2] + e1[2] * FR[0][1];
        t = fabsf(T[2] * R[1][0] - T[1] * R[2][0]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[1] * FR[2][1] + e0[2] * FR[1][1];
        rb = e1[0] * FR[0][2] + e1[2] * FR[0][0];
        t = fabsf(T[2] * R[1][1] - T[1] * R[2][1]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[1] * FR[2][2] + e0[2] * FR[1][2];
        rb = e1[0] * FR[0][1] + e1[1] * FR[0][0];
        t = fabsf(T[2] * R[1][2] - T[1] * R[2][2]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[2][0] + e0[2] * FR[0][0];
        rb = e1[1] * FR[1][2] + e1[2] * FR[1][1];
        t = fabsf(T[0] * R[2][0] - T[2] * R[0][0]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[2][1] + e0[2] * FR[0][1];
        rb = e1[0] * FR[1][2] + e1[2] * FR[1][0];
        t = fabsf(T[0] * R[2][1] - T[2] * R[0][1]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[2][2] + e0[2] * FR[0][2];
        rb = e1[0] * FR[1][1] + e1[1] * FR[1][0];
        t = fabsf(T[0] * R[2][2] - T[2] * R[0][2]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[1][0] + e0[1] * FR[0][0];
        rb = e1[1] * FR[2][2] + e1[2] * FR[2][1];
        t = fabsf(T[1] * R[0][0] - T[0] * R[1][0]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[1][1] + e0[1] * FR[0][1];
        rb = e1[0] * FR[2][2] + e1[2] * FR[2][0];
        t = fabsf(T[1] * R[0][1] - T[0] * R[1][1]);
        if (t > ra + rb) {
            return FALSE;
        }
        ra = e0[0] * FR[1][2] + e0[1] * FR[0][2];
        rb = e1[0] * FR[2][1] + e1[1] * FR[2][0];
        t = fabsf(T[1] * R[0][2] - T[0] * R[1][2]);
        if (t > ra + rb) {
            return FALSE;
        }
    }
    return TRUE;
}

// ---- FreePruner ----

FreePruner::FreePruner() {}

FreePruner::~FreePruner() {}

bool FreePruner::Cull(sPxPruningTemps& temps, CulledObjects& objects, const Plane* planes, udword nbPlanes,
                      udword flags, udword groups)
{
    udword cullFlagged = flags & 1;
    udword markCrossing = flags & 2;
    udword planeMask = (1 << nbPlanes) - 1;

    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    while (nb--) {
        Prunable* object = *cur++;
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
    return true;
}

bool FreePruner::Stab(sPxPruningTemps& temps, PrunedObjects& objects, const Ray& ray, f32 maxDist, bool firstHit,
                      udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    if (3.402823466e+38f == maxDist) {
        while (nb--) {
            if ((*cur)->mGroups & groups) {
                const AABB* box = GetWorldAABB(**cur);
                if (Ctc::RayAABB(ray, box->mMin, box->mMax)) {
                    objects.Add((unsigned long)*cur);
                    if (firstHit) {
                        return true;
                    }
                }
            }
            cur++;
        }
    } else {
        Point delta = ray.mDir * maxDist;
        Segment segment(ray.mOrig, ray.mOrig + delta);
        while (nb--) {
            if ((*cur)->mGroups & groups) {
                const AABB* box = GetWorldAABB(**cur);
                if (Ctc::SegmentAABB(segment, box->mMin, box->mMax)) {
                    objects.Add((unsigned long)*cur);
                    if (firstHit) {
                        return true;
                    }
                }
            }
            cur++;
        }
    }
    return true;
}

bool FreePruner::Stab(sPxPruningTemps& temps, StabCallback callback, void* userData, const Ray& ray, f32 maxDist,
                      udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    if (3.402823466e+38f == maxDist) {
        while (nb--) {
            if ((*cur)->mGroups & groups) {
                const AABB* box = GetWorldAABB(**cur);
                if (Ctc::RayAABB(ray, box->mMin, box->mMax) && !callback(*cur, userData)) {
                    return true;
                }
            }
            cur++;
        }
    } else {
        Point delta = ray.mDir * maxDist;
        Segment segment(ray.mOrig, ray.mOrig + delta);
        while (nb--) {
            if ((*cur)->mGroups & groups) {
                const AABB* box = GetWorldAABB(**cur);
                if (Ctc::SegmentAABB(segment, box->mMin, box->mMax) && !callback(*cur, userData)) {
                    return true;
                }
            }
            cur++;
        }
    }
    return true;
}

bool FreePruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const Sphere& sphere, bool firstHit,
                         udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    while (nb--) {
        if ((*cur)->mGroups & groups) {
            const AABB* box = GetWorldAABB(**cur);
            if (Ctc::SphereAABB(sphere.mCenter, sphere.mRadius, box->mMin, box->mMax)) {
                objects.Add((unsigned long)*cur);
                if (firstHit) {
                    return true;
                }
            }
        }
        cur++;
    }
    return true;
}

bool FreePruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const AABB& box, bool firstHit,
                         udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    while (nb--) {
        if ((*cur)->mGroups & groups) {
            const AABB* worldBox = GetWorldAABB(**cur);
            if (box.Intersect(*worldBox)) {
                objects.Add((unsigned long)*cur);
                if (firstHit) {
                    return true;
                }
            }
        }
        cur++;
    }
    return true;
}

bool FreePruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const OBB& box, bool firstHit,
                         udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    while (nb--) {
        if ((*cur)->mGroups & groups) {
            const AABB* worldBox = GetWorldAABB(**cur);
            if (obbAABBOverlap(box, *worldBox)) {
                objects.Add((unsigned long)*cur);
                if (firstHit) {
                    return true;
                }
            }
        }
        cur++;
    }
    return true;
}

bool FreePruner::Overlap(sPxPruningTemps& temps, PrunedObjects& objects, const LSS& capsule, bool firstHit,
                         udword groups)
{
    Prunable** cur = mObjects;
    udword nb = mNbObjects + mNbSingleObjects;
    while (nb--) {
        if ((*cur)->mGroups & groups) {
            const AABB* box = GetWorldAABB(**cur);
            if (lssAABBOverlap(capsule, *box)) {
                objects.Add((unsigned long)*cur);
                if (firstHit) {
                    return true;
                }
            }
        }
        cur++;
    }
    return true;
}
