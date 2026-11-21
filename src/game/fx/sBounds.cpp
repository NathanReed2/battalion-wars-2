// Box (sBounds) helpers (segment, sphere and box tests, the segment distance) and the byte swaps of word arrays.
#include "game/sCapsule.h"
#include "game/collision_box_calls.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/sphere_calls.h"
#include "game/cPhysicsObject.h"
#include "game/msl_math_calls.h"
#include "game/zoneProjection.h"
#include "game/scalar_ops.h"
#include "revolution/OS.h"
#include "MSL/cmath"
#include "game/sBounds.h"
#include "game/fxMath.h"
#include "game/cWeapon.h"
#include "game/cProjectile.h"
#include "game/cWaterVehiclePhysics.h"
#include "game/cDestroyableObject.h"
#include "game/cCamera.h"
#include "game/cCutsceneSkip.h"

static inline void copyVec(sVector4* out, const sVector4* v) { psCopyVec4(out, v); }
static inline void copyVecPairs(sVector4& out, const sVector4* v) { psCopyVec4Pairs(out, v); }
template <class V> static inline V addXyz(const V& a, const V& b) { return psAdd3XyStoredPairs(a, b); }
template <class V> static inline V subXyz(const V& a, const V& b) { return psSub3XyStoredPairs(a, b); }

// normalizeXyz (zoneProjection.h) through vecLength
static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, vecLength(&v));
}

extern "C" int segmentFindSphereHit(const sSphere* sphere, const sSegment* segment, f32* t, sVector4* hit);

// the face of the box the direction points at most (0 / 1: +x / -x, 2 / 3: y, 4 / 5: z), the direction taken
// relative to the box's size; 2 for a flat box
static inline int faceTowardDirection(const sBounds* box, const sVector4* direction) {
    f32 zero = 0.0f;
    f32 sizeX;
    f32 sizeY;
    f32 sizeZ;
    if ((sizeX = box->mMax.x - box->mMin.x) == zero || (sizeY = box->mMax.y - box->mMin.y) == zero
        || (sizeZ = box->mMax.z - box->mMin.z) == zero) {
        return 2;
    }
    sVector4 scaled = *direction;
    scaled.x = direction->x / sizeX;
    scaled.y = direction->y / sizeY;
    scaled.z = direction->z / sizeZ;
    scaled.x = direction->x > 0.0f ? scaled.x : -scaled.x;
    scaled.y = direction->y > 0.0f ? scaled.y : -scaled.y;
    scaled.z = direction->z > 0.0f ? scaled.z : -scaled.z;
    int axis;
    if (scaled.y > scaled.x) {
        axis = scaled.y > scaled.z ? 2 : 4;
    } else {
        axis = scaled.x > scaled.z ? 1 : 4;
    }
    int face = -1;
    switch (axis) {
    case 1:
        if (direction->x > 0.0f) {
            face = 0;
        } else {
            face = 1;
        }
        break;
    case 2:
        if (direction->y > 0.0f) {
            face = 2;
        } else {
            face = 3;
        }
        break;
    case 4:
        if (direction->z > 0.0f) {
            face = 4;
        } else {
            face = 5;
        }
        break;
    }
    return face;
}

extern "C" void boundsGrowOverPoints(sBounds* box, const sVector3* points, int count) {
    for (; count != 0; --count) {
        if (box->mMin.x > points->x) {
            box->mMin.x = points->x;
        }
        if (box->mMax.x < points->x) {
            box->mMax.x = points->x;
        }
        if (box->mMin.y > points->y) {
            box->mMin.y = points->y;
        }
        if (box->mMax.y < points->y) {
            box->mMax.y = points->y;
        }
        if (box->mMin.z > points->z) {
            box->mMin.z = points->z;
        }
        if (box->mMax.z < points->z) {
            box->mMax.z = points->z;
        }
        ++points;
    }
}

extern "C" void boundsSetFromPoints(sBounds* box, const sVector3* points, int count) {
    box->mMin.x = box->mMax.x = points->x;
    box->mMin.y = box->mMax.y = points->y;
    box->mMin.z = box->mMax.z = points->z;
    boundsGrowOverPoints(box, points + 1, count - 1);
}

extern "C" void boundsSetFromVector4Points(sBounds* box, const sVector4* points, int count) {
    psCopyVec4(&box->mMax, points);
    psCopyVec4(&box->mMin, points);
    boundsGrowOverVector4Points(box, points + 1, count - 1);
}

// where the segment first meets the box (Woo's ray-box test over the segment's length): the start itself
// when it is inside, false when the segment misses
extern "C" bool boundsFindSegmentHit(const sBounds* box, const sSegment* segment, sVector4* hit) {
    sVector4 direction = psSub3(segment->mEnd, segment->mStart);
    f32 maxT[3];
    f32 candidate[3];
    int quadrant[3];
    bool inside = true;
    const f32* origin = &segment->mStart.x;
    const f32* low = &box->mMin.x;
    const f32* high = &box->mMax.x;
    f32* coord = &hit->x;
    const f32* delta = &direction.x;
    int i;
    for (i = 0; i < 3; i++) {
        if (origin[i] < low[i]) {
            quadrant[i] = 1;
            candidate[i] = low[i];
            inside = false;
        } else if (origin[i] > high[i]) {
            quadrant[i] = 0;
            candidate[i] = high[i];
            inside = false;
        } else {
            quadrant[i] = 2;
        }
    }
    if (inside) {
        psCopyVec4(hit, &segment->mStart);
        return true;
    }
    for (i = 0; i < 3; i++) {
        if (quadrant[i] != 2 && delta[i] != 0.0f) {
            maxT[i] = (candidate[i] - origin[i]) / delta[i];
        } else {
            maxT[i] = -1.0f;
        }
    }
    u32 plane = 0;
    for (i = 1; i < 3; i++) {
        if (maxT[plane] < maxT[i]) {
            plane = i;
        }
    }
    if (maxT[plane] < 0.0f || maxT[plane] > 1.0f) {
        return false;
    }
    for (i = 0; i < 3; i++) {
        if (plane != i) {
            coord[i] = origin[i] + maxT[plane] * delta[i];
            if (coord[i] < low[i] || coord[i] > high[i]) {
                return false;
            }
        } else {
            coord[i] = candidate[i];
        }
    }
    hit->w = 1.0f;
    return true;
}

// whether the segment passes within the tolerance of the box: a cheap test against the box's centre and half
// its summed sizes first, then the nearest points (boundsComputeSegmentDistance)
extern "C" bool boundsIsSegmentWithinTolerance(const sBounds* box, const sSegment* segment, sVector4* hit, f32 tolerance) {
    sVector4 centre = psScale4(psAdd3(box->mMin, box->mMax), 0.5f);
    f32 distance = segmentComputeClampedPointDistanceSegmentFirst(segment, &centre, 0);
    f32 halfSize = 0.5f * ((box->mMax.x - box->mMin.x) + (box->mMax.y - box->mMin.y) + (box->mMax.z - box->mMin.z));
    if (distance > tolerance + halfSize) {
        return false;
    }
    sVector4 nearest;
    return boundsComputeSegmentDistance(box, segment, hit, &nearest) <= tolerance;
}

template <class T> static inline T valueOf(const T& value) { return value; }

// the smaller and the larger of two floats
static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

// x and y compared as one 64-bit word, then z
static inline bool samePoint(const sVector4& a, const sVector4& b) {
    if (*(const u64*)&a == *(const u64*)&b && a.z == b.z) {
        return true;
    }
    return false;
}

// cross product a x b, w of a: vector4Cross's text expanded, member by member (x computed first)
static inline sVector4 crossOf(const sVector4& a, const sVector4& b) {
    sVector4 t;
    t.x = a.y * b.z - a.z * b.y;
    t.y = a.z * b.x - a.x * b.z;
    t.z = a.x * b.y - a.y * b.x;
    t.w = a.w;
    return t;
}

// xyz scaled to length 1 (to 0 when shorter than 1e-6); w is kept
static inline void normalize(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

static inline void normalizeNormal(sVector4& v) { normalize(v); }

// boundsComputeSegmentDistance's distance with the contact normal: from the nearest point to the hit turned twice across the
// segment, or (when that is degenerate) from the segment's nearest point to the box's centre; whether within the tolerance
extern "C" bool boundsIsSegmentWithinToleranceWithNormal(const sBounds* box, const sSegment* segment, sVector4* hit, f32 tolerance, sVector4* outNormal) {
    sVector4 nearest;
    f32 distance = boundsComputeSegmentDistance(box, segment, hit, &nearest);
    sVector4 normal = psSub3(*hit, nearest);
    if (!samePoint(nearest, segment->mStart) && !samePoint(nearest, segment->mEnd)) {
        psCopyVec4(&normal, &crossOf(normal, psSub3Pairs(segment->mEnd, segment->mStart)));
        psCopyVec4(&normal, &crossOf(psSub3(segment->mEnd, segment->mStart), normal));
    }
    if (psLengthSq3(&normal) <= 1e-4f) {
        sVector4 centre = psScale4(psAdd3XyStoredPairs(box->mMax, box->mMin), 0.5f);
        f32 t;
        segmentComputePointDistanceSegmentFirst(segment, &centre, &t);
        f64 along = clampInPlace(t, 0.0f, 1.0f);    // a double
        psCopyVec4(&normal, &psSub3Pairs(centre, psLerp3ValueZInC(segment->mStart, segment->mEnd, along)));
    }
    normalizeNormal(normal);
    psCopyVec4(outNormal, &normal);
    return distance <= tolerance;
}

// whether the sphere (in the box's frame) touches the box: the squared distance from its centre to the box
// against its radius, then the segment from the centre to the box's centre (boundsFindSegmentHit) for the point
extern "C" bool boundsIntersectSphere(const sBounds* box, const sSphere* sphere, sVector4* nearest) {
    f32 radiusSq = sphere->w * sphere->w;
    f32 distanceSq = 0.0f;
    const f32* p = &sphere->x;
    const f32* lo = &box->mMin.x;
    const f32* hi = &box->mMax.x;
    for (int i = 0; i < 3; i++) {
        if (p[i] < lo[i]) {
            f32 d = p[i] - lo[i];
            distanceSq += d * d;
        } else if (p[i] > hi[i]) {
            f32 d = p[i] - hi[i];
            distanceSq += d * d;
        }
    }
    if (distanceSq <= radiusSq) {
        sSegment segment;
        psCopyVec4Pairs(segment.mStart, sphere);
        sVector4 centre = psScale4(psAdd3(box->mMin, box->mMax), 0.5f);
        psCopyVec4(&segment.mEnd, &centre);
        return boundsFindSegmentHit(box, &segment, nearest);
    }
    return false;
}

extern "C" u32 boundsGetOutcode(const sBounds* box, const sVector3* point) {
    u32 code = 0;
    if (point->x < box->mMin.x) {
        code |= 1;
    }
    if (point->x > box->mMax.x) {
        code |= 2;
    }
    if (point->y < box->mMin.y) {
        code |= 4;
    }
    if (point->y > box->mMax.y) {
        code |= 8;
    }
    if (point->z < box->mMin.z) {
        code |= 0x10;
    }
    if (point->z > box->mMax.z) {
        code |= 0x20;
    }
    return code;
}

// the box corner chosen by the low three bits (bit 0: x of the max, bit 1: y, bit 2: z)
static inline void boundsCorner(sVector4& corner, const sBounds* box, const u8& mask) {
    corner.x = (mask & 1) ? box->mMax.x : box->mMin.x;
    corner.y = (mask & 2) ? box->mMax.y : box->mMin.y;
    corner.z = (mask & 4) ? box->mMax.z : box->mMin.z;
}

// whether two placed boxes meet: the twelve edges of box A (put in box B's frame) against box B, then those of
// box B (put in box A's frame) against box A; *point is the mean of the hits (in the world, through matrix A)
extern "C" bool boundsIntersectBoxesByEdges(const sBounds* boxB, const sMatrix* matrixB, const sBounds* boxA, const sMatrix* matrixA,
                            sVector4* point) {
    sSegment segment;
    sSegmentConstruct(&segment);
    sVector4 corner;
    __ct__8sVector4Fv(&corner);
    sMatrix aToB;
    __ct__10cMatrix4x4Fv(&aToB);
    sMatrix inverseB;
    __ct__10cMatrix4x4Fv(&inverseB);
    const u8 edges[12][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {4, 5}, {4, 6}, {5, 7}, {6, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    matrixInvertRigid(&inverseB, matrixB);
    matrixMultiply(&aToB, matrixA, &inverseB);
    sVector4 sum;
    vec4CopyByFloats(&sum, &gOrigin);
    f32 count = 0.0f;
    const u8* edge = edges[0];
    for (u32 i = 0; i < 12; i++) {
        boundsCorner(corner, boxA, edge[0]);
        matrixTransformPoint(&corner, &aToB, &segment.mStart);
        boundsCorner(corner, boxA, edge[1]);
        matrixTransformPoint(&corner, &aToB, &segment.mEnd);
        if (boundsFindSegmentHit(boxB, &segment, point)) {
            matrixInverseTransformPoint(point, &aToB, &corner);
            matrixTransformPoint(&corner, matrixA, point);
            vec3AddInPlace(&sum, point);
            count += 1.0f;
        }
        edge += 2;
    }
    if (count > 0.0f) {
        sVector4 mean = vec3Divide(sum, count);
        vec4Copy(point, &mean);
        return true;
    }
    vec4Copy(&sum, &gOrigin);
    count = 0.0f;
    sMatrix bToA;
    __ct__10cMatrix4x4Fv(&bToA);
    matrixInvertRigid(&bToA, &aToB);
    edge = edges[0];
    for (u32 i = 0; i < 12; i++) {
        boundsCorner(corner, boxB, edge[0]);
        matrixTransformPoint(&corner, &bToA, &segment.mStart);
        boundsCorner(corner, boxB, edge[1]);
        matrixTransformPoint(&corner, &bToA, &segment.mEnd);
        if (boundsFindSegmentHit(boxA, &segment, point)) {
            matrixTransformPoint(point, matrixA, &corner);
            vec3AddInPlace(&sum, &corner);
            count += 1.0f;
        }
        edge += 2;
    }
    if (count > 0.0f) {
        sVector4 mean = vec3Divide(sum, count);
        vec4Copy(point, &mean);
        return true;
    }
    return false;
}

// matrix A's inverse with the rows read and the inverse written through post-incremented pointers; the turn per row pair
static inline void invertRigidStepped(sVector4* inverse, const sVector4* m) {
    f32* d = &inverse[0].x;
    const sVector4* r = m;
    *d++ = (r++)->x; *d++ = (r++)->x; *d++ = (r++)->x; *d++ = 0.0f;
    r = m;
    *d++ = (r++)->y; *d++ = (r++)->y; *d++ = (r++)->y; *d++ = 0.0f;
    r = m;
    *d++ = (r++)->z; *d++ = (r++)->z; *d++ = (r++)->z; *d++ = 0.0f;
    psXformDirWAfterHighPairs(&inverse[3], &m[3], inverse);
    const f32* s = &inverse[3].x;
    f32* n = &inverse[3].x;
    *n++ = -*s++;
    *n++ = -*s++;
    *n++ = -*s++;
}

// false when all eight corners of one box, put in the other's frame, are outside the same face of it (either
// way round); true otherwise (the boxes may meet)
extern "C" bool boundsAreBoxesIntersecting(const sBounds* boxA, const sMatrix* matrixA, const sBounds* boxB,
                                           const sMatrix* matrixB) {
    sMatrix bToA;
    sMatrix inverseA;
    invertRigidStepped(inverseA.mRow, matrixA->mRow);
    matrixMultiply(&bToA, matrixB, &inverseA);
    u32 i;
    u32 outside = 0x3F;
    for (i = 0; outside != 0 && i < 8; i++) {
        sVector4 corner;
        corner.x = (i & 1) ? boxB->mMax.x : boxB->mMin.x;
        corner.y = (i & 2) ? boxB->mMax.y : boxB->mMin.y;
        corner.z = (i & 4) ? boxB->mMax.z : boxB->mMin.z;
        sVector4 point;
        psXformPoint(&point, &corner, &bToA);
        outside &= boundsGetOutcode(boxA, (const sVector3*)&point);
    }
    if (outside != 0) {
        return false;
    }
    sMatrix aToB;
    invertRigid(aToB.mRow, bToA.mRow);
    outside = 0x3F;
    for (u32 i = 0; outside != 0 && i < 8; i++) {
        sVector4 corner;
        corner.x = (i & 1) ? boxA->mMax.x : boxA->mMin.x;
        corner.y = (i & 2) ? boxA->mMax.y : boxA->mMin.y;
        corner.z = (i & 4) ? boxA->mMax.z : boxA->mMin.z;
        sVector4 point;
        psXformPoint(&point, &corner, &aToB);
        outside &= boundsGetOutcode(boxB, (const sVector3*)&point);
    }
    if (outside != 0) {
        return false;
    }
    return true;
}

// the rotation rows of the general inverse: a singular 3x3 part leaves out's rotation rows as they were. The identity
// is written first.
static inline void invertRotation(sMatrix* out, const sMatrix* m) {
    f32 det = m->mRow[2].z * (m->mRow[0].x * m->mRow[1].y) - m->mRow[1].z * (m->mRow[0].x * m->mRow[2].y)
        - m->mRow[2].z * (m->mRow[1].x * m->mRow[0].y) + m->mRow[0].z * (m->mRow[1].x * m->mRow[2].y)
        + m->mRow[1].z * (m->mRow[2].x * m->mRow[0].y) - m->mRow[0].z * (m->mRow[2].x * m->mRow[1].y);
    if (det != 0.0f) {
        f32 inverse = 1.0f / det;
        out->mRow[0].z = 0.0f;
        out->mRow[0].y = 0.0f;
        out->mRow[0].x = 1.0f;
        out->mRow[0].w = 0.0f;
        out->mRow[1].z = 0.0f;
        out->mRow[1].y = 1.0f;
        out->mRow[1].x = 0.0f;
        out->mRow[1].w = 0.0f;
        out->mRow[2].z = 1.0f;
        out->mRow[2].y = 0.0f;
        out->mRow[2].x = 0.0f;
        out->mRow[2].w = 0.0f;
        out->mRow[3].z = 0.0f;
        out->mRow[3].y = 0.0f;
        out->mRow[3].x = 0.0f;
        out->mRow[3].w = 1.0f;
        out->mRow[0].x = m->mRow[1].y * m->mRow[2].z - m->mRow[1].z * m->mRow[2].y;
        out->mRow[0].y = m->mRow[2].y * m->mRow[0].z - m->mRow[2].z * m->mRow[0].y;
        out->mRow[0].z = m->mRow[0].y * m->mRow[1].z - m->mRow[0].z * m->mRow[1].y;
        out->mRow[1].x = m->mRow[1].z * m->mRow[2].x - m->mRow[2].z * m->mRow[1].x;
        out->mRow[1].y = m->mRow[2].z * m->mRow[0].x - m->mRow[2].x * m->mRow[0].z;
        out->mRow[1].z = m->mRow[0].z * m->mRow[1].x - m->mRow[0].x * m->mRow[1].z;
        out->mRow[2].x = m->mRow[1].x * m->mRow[2].y - m->mRow[2].x * m->mRow[1].y;
        out->mRow[2].y = m->mRow[2].x * m->mRow[0].y - m->mRow[2].y * m->mRow[0].x;
        out->mRow[2].z = m->mRow[0].x * m->mRow[1].y - m->mRow[1].x * m->mRow[0].y;
        psScaleVec4Pairs(&out->mRow[0], &out->mRow[0], inverse);
        psScaleVec4Pairs(&out->mRow[1], &out->mRow[1], inverse);
        psScaleVec4Pairs(&out->mRow[2], &out->mRow[2], inverse);
    }
}

// invertRotation
static inline void rotationInverse(sMatrix* out, const sMatrix* m) { invertRotation(out, m); }

// the general inverse
static inline void invertMatrix(sMatrix* out, const sMatrix* m) {
    rotationInverse(out, m);
    turnDirection(&out->mRow[3], &m->mRow[3], out);
    psScaleVec4Pairs(&out->mRow[3], &out->mRow[3], -1.0f);
}

// false when all eight corners of the other box, placed by the matrix, are outside the same face of the box, or
// all eight of the box, put in the other's frame, outside the same face of the other; true otherwise
extern "C" bool boundsAreBoxesIntersectingThroughMatrix(const sBounds* box, const sBounds* other, const sMatrix* matrix) {
    u32 outside = 0x3F;
    u32 i;
    for (i = 0; outside != 0 && i < 8; i++) {
        sVector4 corner;
        corner.x = (i & 1) ? other->mMax.x : other->mMin.x;
        corner.y = (i & 2) ? other->mMax.y : other->mMin.y;
        corner.z = (i & 4) ? other->mMax.z : other->mMin.z;
        sVector4 point;
        psXformPoint(&point, &corner, matrix);
        outside &= boundsGetOutcode(box, (const sVector3*)&point);
    }
    if (outside != 0) {
        return false;
    }
    sMatrix inverse;
    outside = 0x3F;
    invertMatrix(&inverse, matrix);
    for (i = 0; outside != 0 && i < 8; i++) {
        sVector4 corner;
        corner.x = (i & 1) ? box->mMax.x : box->mMin.x;
        corner.y = (i & 2) ? box->mMax.y : box->mMin.y;
        corner.z = (i & 4) ? box->mMax.z : box->mMin.z;
        sVector4 point;
        psXformPoint(&point, &corner, &inverse);
        outside &= boundsGetOutcode(other, (const sVector3*)&point);
    }
    if (outside != 0) {
        return false;
    }
    return true;
}

// where the segment (in the world) first meets the box placed by the rigid matrix; the hit in the box's frame
extern "C" bool boundsIntersectSegment(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit) {
    sMatrix inverse;
    invertRigid(inverse.mRow, matrix->mRow);
    sSegment local;
    psXformPoint(&local.mStart, &segment->mStart, &inverse);
    psXformPoint(&local.mEnd, &segment->mEnd, &inverse);
    return boundsFindSegmentHit(box, &local, hit);
}

// boundsIntersectSegment through the general inverse of the matrix
extern "C" bool boundsIntersectSegmentThroughInverse(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit) {
    sMatrix inverse;
    invertMatrix(&inverse, matrix);
    sSegment local;
    psXformPoint(&local.mStart, &segment->mStart, &inverse);
    psXformPoint(&local.mEnd, &segment->mEnd, &inverse);
    return boundsFindSegmentHit(box, &local, hit);
}

// boundsIsSegmentWithinTolerance (the segment within the tolerance of the box) with the segment in the world and the box placed by
// the rigid matrix; the hit in the box's frame
extern "C" bool boundsIsSegmentWithinToleranceThroughMatrix(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit, f32 tolerance) {
    sMatrix inverse;
    invertRigid(inverse.mRow, matrix->mRow);
    sSegment local;
    psXformPoint(&local.mStart, &segment->mStart, &inverse);
    psXformPoint(&local.mEnd, &segment->mEnd, &inverse);
    return boundsIsSegmentWithinTolerance(box, &local, hit, tolerance);
}

// boundsIsSegmentWithinToleranceWithNormal (the distance within the tolerance and the contact normal) with the segment in the world and the
// box placed by the rigid matrix; the hit in the box's frame, the normal turned into the world
extern "C" bool boundsIsSegmentWithinToleranceWithNormalThroughMatrix(const sBounds* box, const sSegment* segment, const sMatrix* matrix, sVector4* hit, f32 tolerance,
                            sVector4* normal) {
    sMatrix inverse;
    invertRigid(inverse.mRow, matrix->mRow);
    sSegment local;
    psXformPoint(&local.mStart, &segment->mStart, &inverse);
    psXformPoint(&local.mEnd, &segment->mEnd, &inverse);
    bool result = boundsIsSegmentWithinToleranceWithNormal(box, &local, hit, tolerance, normal);
    turnDirection(normal, normal, matrix);
    return result;
}

// point in the frame of the rigid matrix (its inverse a local of this inline)
template <class D> static inline void pointInRigidFrame(D* out, const void* point, const sMatrix* matrix) {
    sMatrix inverse;
    invertRigidStepped(inverse.mRow, matrix->mRow);
    psXformPoint(out, point, &inverse);
}

// boundsIntersectSphere with the sphere in the world and the box placed by the rigid matrix; the point in the
// box's frame
extern "C" bool boundsIntersectSphereThroughMatrix(const sBounds* box, const sSphere* sphere, const sMatrix* matrix, sVector4* nearest) {
    sSphere local;
    pointInRigidFrame(&local, sphere, matrix);
    local.w = sphere->w;
    return boundsIntersectSphere(box, &local, nearest);
}

extern "C" bool boundsIsPointInside(const sBounds* box, const sVector3* point) {
    if (point->x >= box->mMin.x && point->y >= box->mMin.y && point->z >= box->mMin.z
        && point->x <= box->mMax.x && point->y <= box->mMax.y && point->z <= box->mMax.z) {
        return true;
    }
    return false;
}

extern "C" void boundsMarkFacesExcept(u32 face, u8* faces, u8* pairFlags, u8* corners) {
    boundsMarkFace(face ^ 1, faces, pairFlags, corners);
    u32 pair = (face >> 1) << 2;
    pairFlags[pair] = 1;
    pairFlags[pair + 1] = 1;
    pairFlags[pair + 2] = 1;
    pairFlags[pair + 3] = 1;
    for (u32 i = 0; i < 6; ++i) {
        if (i != face) {
            faces[i] = 1;
        }
    }
}

// marks the face, its four corners (the corner index's bit of the face's axis is the face's side) and its four
// edges (edges[axis * 4 + k]: k from the face's side and the corner on the other axis)
#pragma opt_common_subs off
extern "C" void boundsMarkFace(u32 face, u8* faces, u8* edges, u8* corners) {
    u32 next;
    u32 axis = face >> 1;
    faces[face] = 1;
    u32 corner = (face & 1) ? (1 << axis) : 0;
    for (u32 i = 0; i < 4; i++) {
        corners[corner] = 1;
        // the next corner, stepping over the axis bit
        next = corner + 1;
        if ((next & (1 << axis)) != (corner & (1 << axis))) {
            corner = next + (1 << axis);
        } else {
            corner = next;
        }
        u32 j = i >> 1;
        u32 other = j >= axis ? j + 1 : j;
        u32 high = axis + j > 1;
        edges[other * 4 + (((face & 1) << high) | ((i & 1) << (1 - high)))] = 1;
    }
}
#pragma opt_common_subs reset

// the distance from a to b over xyz
static inline f32 distanceTo(const sVector4& a, const sVector4& b) {
    sVector4 offset = psSub3(a, b);
    return psSqrtNewton(psLengthSq3(&offset));
}

// the distance between the box and the segment; *hit the nearest point of the box, *nearest that of the
// segment (0 with both at an end inside the box, or at the first point where the segment crosses a face); otherwise the
// nearest of the box's corners, edges and faces that the crossing tests did not rule out
extern "C" f32 boundsComputeSegmentDistance(const sBounds* box, const sSegment* segment, sVector4* hit, sVector4* nearest) {
    const sVector4* segEnd = &segment->mEnd;
    const f32* high = &box->mMax.x;
    sVector4 direction = psSub3(*segEnd, segment->mStart);
    f32 segMin[3];
    f32 segMax[3];
    f32 extent[3];
    segMin[0] = minf(segment->mStart.x, segEnd->x);
    segMin[1] = minf(segment->mStart.y, segEnd->y);
    segMin[2] = minf(segment->mStart.z, segEnd->z);
    segMax[0] = maxf(segment->mStart.x, segEnd->x);
    segMax[1] = maxf(segment->mStart.y, segEnd->y);
    segMax[2] = maxf(segment->mStart.z, segEnd->z);
    extent[0] = segMax[0] - segMin[0];
    extent[1] = segMax[1] - segMin[1];
    extent[2] = segMax[2] - segMin[2];
    u8 faces[6] = {0, 0, 0, 0, 0, 0};
    u8 edges[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    u8 corners[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    f32 best = 3.402823466e+38f;
    f32 crossT = 2.0f;
    if (boundsIsPointInside(box, (const sVector3*)&segment->mStart)) {
        psCopyVec4(hit, &segment->mStart);
        psCopyVec4(nearest, &segment->mStart);
        hit->w = 1.0f;
        nearest->w = 1.0f;
        return 0.0f;
    }
    if (boundsIsPointInside(box, (const sVector3*)segEnd)) {
        psCopyVec4(hit, &segment->mEnd);
        psCopyVec4(nearest, &segment->mEnd);
        hit->w = 1.0f;
        nearest->w = 1.0f;
        return 0.0f;
    }
    const f32* low = &box->mMin.x;
    const f32* start = &segment->mStart.x;
    for (u32 i = 0; i < 3; i++) {
        u32 opposite = i * 2 + 1;
        if (segMax[i] <= low[i]) {
            boundsMarkFacesExcept(i * 2, faces, edges, corners);
            continue;
        }
        if (segMin[i] >= high[i]) {
            boundsMarkFacesExcept(opposite, faces, edges, corners);
            continue;
        }
        if (segMax[i] <= high[i]) {
            boundsMarkFace(opposite, faces, edges, corners);
        } else {
            f32 t = std::fabs(high[i] - start[i]) / extent[i];
            sVector4 point = psAdd3(segment->mStart, psScale4XyFirst(direction, t));
            (&point.x)[i] = high[i];
            if (boundsIsPointInside(box, (const sVector3*)&point) && t < crossT) {
                crossT = t;
                best = 0.0f;
                psCopyVec4Twice(hit, nearest, &point);
                hit->w = 1.0f;
                nearest->w = 1.0f;
            }
        }
        if (segMin[i] >= low[i]) {
            boundsMarkFace(i * 2, faces, edges, corners);
        } else {
            f32 gap = std::fabs(start[i] - low[i]);
            f32 t = gap / extent[i];
            sVector4 point = psAdd3(segment->mStart, psScale4XyFirst(direction, t));
            (&point.x)[i] = low[i];
            if (boundsIsPointInside(box, (const sVector3*)&point) && t < crossT) {
                crossT = t;
                best = 0.0f;
                psCopyVec4Twice(hit, nearest, &point);
                hit->w = 1.0f;
                nearest->w = 1.0f;
            }
        }
    }
    if (crossT <= 1.0f) {
        return 0.0f;
    }
    f32 bestT = 2.0f;
    for (u32 c = 0; c < 8; c++) {
        if (corners[c] == 0) {
            sVector4 corner((c & 1) ? box->mMax.x : box->mMin.x, (c & 2) ? box->mMax.y : box->mMin.y,
                            (c & 4) ? box->mMax.z : box->mMin.z, 0.0f);
            f32 t;
            f32 distance = segmentComputePointDistanceSegmentFirst(segment, &corner, &t);
            if (distance < 0.0f) {
                const sVector4* end;
                if (t < 0.0f) {
                    t = 0.0f;
                    distance = sqrtOf(psLengthSq3(&psSub3(segment->mStart, corner)));
                    end = &segment->mStart;
                } else {
                    t = 1.0f;
                    distance = fastSqrt(vecLengthSq(&psSub3(segment->mEnd, corner)));
                    end = &segment->mEnd;
                }
                if (distance < best || (distance == best && t < bestT)) {
                    best = distance;
                    psCopyVec4(nearest, end);
                    psCopyVec4(hit, &corner);
                    bestT = t;
                }
            } else if (distance < best || (distance == best && t < bestT)) {
                best = distance;
                psCopyVec4(nearest, &psAdd3(segment->mStart, psScale4(direction, t)));
                psCopyVec4(hit, &corner);
                bestT = t;
            }
        }
    }
    sSegment edge;
    u32 e;
    for (e = 0; e < 12; e++) {
        if (edges[e] == 0) {
            f32* edgeStart = &edge.mStart.x;
            f32* edgeEnd = &edge.mEnd.x;
            u32 axis = e >> 2;
            edgeStart[axis] = low[axis];
            edgeEnd[axis] = high[axis];
            for (u32 j = 0, bit = 1; j < 3; j++, bit++) {
                if (j == axis) {
                    j++;
                }
                f32 value = (bit & e) ? high[j] : low[j];
                edgeEnd[j] = value;
                edgeStart[j] = value;
            }
            f32 s;
            f32 t;
            f32 distance = segmentComputeSegmentDistance(&edge, segment, &s, &t);
            t = clampInPlace(t, 0.0f, 1.0f);
            if (distance < best || (distance == best && t < bestT)) {
                best = distance;
                s = clampInPlace(s, 0.0f, 1.0f);
                const sVector4* point = &psAdd3(segment->mStart, psScale4XyFirst(direction, t));
                bestT = t;
                psCopyVec4(nearest, point);
                psCopyVec4(hit, &psLerp3ValueZInC(edge.mStart, edge.mEnd, s));
                hit->w = 1.0f;
                nearest->w = 1.0f;
            }
        }
    }
    for (u32 f = 0; f < 6; f++) {
        if (faces[f] == 0) {
            u32 axis = f >> 1;
            f32 plane = (f & 1) ? high[axis] : low[axis];
            u32 u = axis == 0;
            u32 v = axis == 2 ? 1 : 2;
            const f32* end = &segEnd->x;
            f32 distance = std::fabs(start[axis] - plane);
            if (start[u] >= low[u] && start[u] <= high[u] && start[v] >= low[v] && start[v] <= high[v] && distance <= best) {
                best = distance;
                psCopyVec4(nearest, &segment->mStart);
                psCopyVec4(hit, &segment->mStart);
                (&hit->x)[axis] = plane;
                hit->w = 1.0f;
            }
            distance = std::fabs(end[axis] - plane);
            if (end[u] >= low[u] && end[u] <= high[u] && end[v] >= low[v] && end[v] <= high[v] && distance < best) {
                best = distance;
                psCopyVec4(nearest, &segment->mEnd);
                psCopyVec4(hit, &segment->mEnd);
                hit->w = 1.0f;
                (&hit->x)[axis] = plane;
            }
        }
    }
    return best;
}

extern "C" int boundsFindFaceTowardDirection(const sBounds* box, const sVector4* direction) {
    return faceTowardDirection(box, direction);
}

extern "C" void boundsGetLowestCornerThroughMatrix(const sVector4* box, const sVector4* matrix, sVector4* out) {
    sVector4 corner;       // w stays uninitialised
    corner.x = matrix[0].y < 0.0f ? box[1].x : box[0].x;
    corner.y = matrix[1].y < 0.0f ? box[1].y : box[0].y;
    corner.z = matrix[2].y < 0.0f ? box[1].z : box[0].z;
    psXformDirWAfterHigh(out, &corner, matrix);
}

extern "C" void boundsGetHighestCornerThroughMatrix(const sVector4* box, const sVector4* matrix, sVector4* out) {
    sVector4 corner;
    corner.x = matrix[0].y > 0.0f ? box[1].x : box[0].x;
    corner.y = matrix[1].y > 0.0f ? box[1].y : box[0].y;
    corner.z = matrix[2].y > 0.0f ? box[1].z : box[0].z;
    psXformDirWAfterHigh(out, &corner, matrix);
}

// half of hi - lo
inline f32 halfSpan(f32 lo, f32 hi) {
    f32 half = 0.5f;
    return half * (hi - lo);
}

extern "C" f32 boundsComputeXZHalfDiagonalScaled(const sBounds* box) {
    f32 maxX = box->mMax.x;
    f32 halfX = halfSpan(box->mMin.x, maxX);
    f32 halfZ = 0.5f * (box->mMax.z - box->mMin.z);
    return 0.707f * psSqrtNewton(halfX * halfX + halfZ * halfZ);
}

extern "C" void boundsGrowOverVector4Points(sBounds* box, const sVector4* points, int count) {
    for (; count != 0; --count) {
        if (box->mMin.x > points->x) {
            box->mMin.x = points->x;
        }
        if (box->mMax.x < points->x) {
            box->mMax.x = points->x;
        }
        if (box->mMin.y > points->y) {
            box->mMin.y = points->y;
        }
        if (box->mMax.y < points->y) {
            box->mMax.y = points->y;
        }
        if (box->mMin.z > points->z) {
            box->mMin.z = points->z;
        }
        if (box->mMax.z < points->z) {
            box->mMax.z = points->z;
        }
        ++points;
    }
}

// capsuleIntersectSegment (the segment against the capsule) with the segment in the world and the capsule placed by the
// rigid matrix; the point turned back into the world
// the inverse and the ends as boundsIntersectSegment
extern "C" bool capsuleIntersectSegmentThroughMatrix(const sCapsule* capsule, const sSegment* segment, const sMatrix* __restrict matrix, sVector4* point) {
    sMatrix inverse;
    invertRigid(inverse.mRow, matrix->mRow);
    sSegment local;
    psXformPoint(&local.mStart, &segment->mStart, &inverse);
    psXformPoint(&local.mEnd, &segment->mEnd, &inverse);
    sVector4 localPoint;
    bool result = capsuleIntersectSegment(capsule, &local, &localPoint);
    psXformPoint(point, &localPoint, matrix);
    return result;
}

// the byte order of value reversed, through its bytes in memory
static inline u64 swapU64(u64 value) {
    return (u64)((u8*)&value)[0] | ((u64)((u8*)&value)[1] << 8) | ((u64)((u8*)&value)[2] << 16) |
           ((u64)((u8*)&value)[3] << 24) | ((u64)((u8*)&value)[4] << 32) | ((u64)((u8*)&value)[5] << 40) |
           ((u64)((u8*)&value)[6] << 48) | ((u64)((u8*)&value)[7] << 56);
}

static inline u32 swapU32(u32 value) {
    return ((u8*)&value)[0] | (((u8*)&value)[1] << 8) | (((u8*)&value)[2] << 16) | (((u8*)&value)[3] << 24);
}

static inline u16 swapU16(u16 value) {
    return ((u8*)&value)[0] | (((u8*)&value)[1] << 8);
}

// does the segment touch the capsule (the radius of the top end)? Rejected when both ends are beyond the
// capsule's extent in x, z or y; else the side: the segment parameter where the distance to the axis is the radius
// (the axis parameter from the first coordinate in which the axis moves, y then z then x), the nearer of the two
// 0..1 on both; else the end spheres, the nearer hit along the segment
extern "C" bool capsuleIntersectSegment(const sCapsule* __restrict capsule, const sSegment* segment, sVector4* hit) {
    f32 radius = capsule->mTop.w;
    f32 limit = radius + mathMax(capsule->mTop.x, capsule->mBottom.x);
    if (segment->mStart.x > limit && segment->mEnd.x > limit) {
        return false;
    }
    limit = -radius + mathMin(capsule->mTop.x, capsule->mBottom.x);
    if (segment->mStart.x < limit && segment->mEnd.x < limit) {
        return false;
    }
    limit = radius + mathMax(capsule->mTop.z, capsule->mBottom.z);
    if (segment->mStart.z > limit && segment->mEnd.z > limit) {
        return false;
    }
    limit = -radius + mathMin(capsule->mTop.z, capsule->mBottom.z);
    if (segment->mStart.z < limit && segment->mEnd.z < limit) {
        return false;
    }
    limit = radius + mathMax(capsule->mTop.y, capsule->mBottom.y);
    if (segment->mStart.y > limit && segment->mEnd.y > limit) {
        return false;
    }
    limit = -radius + mathMin(capsule->mTop.y, capsule->mBottom.y);
    if (segment->mStart.y < limit && segment->mEnd.y < limit) {
        return false;
    }
    f32 slope = 0.0f;
    f32 offset = slope;
    bool flat = false;
    if (capsule->mTop.y == capsule->mBottom.y) {
        if (capsule->mTop.z == capsule->mBottom.z) {
            if (capsule->mTop.x == capsule->mBottom.x) {
                flat = true;
            } else {
                f32 inverse = 1.0f / (capsule->mBottom.x - capsule->mTop.x);
                slope = inverse * (segment->mEnd.x - segment->mStart.x);
                offset = inverse * (segment->mStart.x - capsule->mTop.x);
            }
        } else {
            f32 inverse = 1.0f / (capsule->mBottom.z - capsule->mTop.z);
            slope = inverse * (segment->mEnd.z - segment->mStart.z);
            offset = inverse * (segment->mStart.z - capsule->mTop.z);
        }
    } else {
        f32 inverse = 1.0f / (capsule->mBottom.y - capsule->mTop.y);
        slope = inverse * (segment->mEnd.y - segment->mStart.y);
        offset = inverse * (segment->mStart.y - capsule->mTop.y);
    }
    if (!flat) {
        sVector4 direction = vec3Sub(segment->mEnd, segment->mStart);
        direction.w = 0.0f;
        sVector4 axis = vec3Sub(capsule->mBottom, capsule->mTop);
        axis.w = 0.0f;
        sVector4 a = vec3Sub(direction, vec4Scale(axis, slope));
        a.w = 0.0f;
        sVector4 b = vec3Sub(vec3Sub(segment->mStart, capsule->mTop), vec4Scale(axis, offset));
        b.w = 0.0f;
        f32 aa = vec3Dot(&a, &a);
        if (aa != 0.0f) {
            f32 ab = 2.0f * vec3Dot(&a, &b);
            f32 discriminant = ab * ab - 4.0f * aa * (vec3Dot(&b, &b) - radius * radius);
            if (discriminant >= 0.0f) {
                f32 root = mathFastSqrt(discriminant);
                f32 u0 = (-ab + root) / (2.0f * aa);
                f32 u1 = (-ab - root) / (2.0f * aa);
                f32 v0 = slope * u0 + offset;
                f32 v1 = slope * u1 + offset;
                f32 u = -1.0f;
                if (u0 >= 0.0f && u0 <= 1.0f && v0 >= 0.0f && v0 <= 1.0f) {
                    if (u1 < u0 && u1 >= 0.0f && u1 <= 1.0f && v1 >= 0.0f && v1 <= 1.0f) {
                        u = u1;
                    } else {
                        u = u0;
                    }
                } else if (u1 >= 0.0f && u1 <= 1.0f && v1 >= 0.0f && v1 <= 1.0f) {
                    u = u1;
                }
                if (u != -1.0f) {
                    assignVector(hit, vec3Add(segment->mStart, vec4Scale(direction, u)));
                    return true;
                }
            }
        }
    }
    sVector4 topHit;
    __ct__8sVector4Fv(&topHit);
    sVector4 bottomHit;
    __ct__8sVector4Fv(&bottomHit);
    f32 topT = 0.0f;
    f32 bottomT = 0.0f;
    int top = segmentFindSphereHit(&capsule->mTop, segment, &topT, &topHit);
    int bottom = segmentFindSphereHit(&capsule->mBottom, segment, &bottomT, &bottomHit);
    if (top) {
        if (bottom && bottomT < topT) {
            vec4Copy(hit, &bottomHit);
            return true;
        }
        vec4Copy(hit, &topHit);
        return true;
    }
    if (bottom) {
        vec4Copy(hit, &bottomHit);
        return true;
    }
    return false;
}

static inline bool spheresTouch(const sVector4& a, const sVector4& b) {
    f32 d = psDistSq3(&a, &b);
    f32 r = a.w + b.w;
    f32 rr = r * r;
    return d < rr;
}

// does the sphere touch the capsule (its two end spheres and the segment between them, the radius of the top
// end)? The point is on the line from the nearest point of the segment (or the end sphere touched) to the sphere's
// centre, at the capsule's share of the two radii
extern "C" bool capsuleIntersectSphere(sCapsule* capsule, const sSphere* sphere, sVector4* point) {
    sSegment segment;
    f32 reach = capsule->mTop.w + sphere->w;
    psCopyVec4HiSplit(&segment.mStart, &capsule->mTop);
    psCopyVec4HiSplit(&segment.mEnd, &capsule->mBottom);
    f32 t;
    f32 distance = segmentComputePointDistanceSegmentFirst(&segment, sphere, &t);
    if (distance >= 0.0f && distance < reach) {
        sVector4 at = psAdd3XyStoredPairs(segment.mStart, psScale4(subXyz(segment.mEnd, segment.mStart), t));
        psCopyVec4(point, &psAdd3<sVector4>(at, psScale4XyFirst(psSub3<sVector4>(*sphere, at), capsule->mTop.w / reach)));
        return true;
    }
    if (spheresTouch(capsule->mTop, *sphere)) {
        psCopyVec4(point, &psAdd3<sVector4>(capsule->mTop, psScale4XyFirst(psSub3<sVector4>(*sphere, capsule->mTop), capsule->mTop.w / reach)));
        return true;
    }
    if (spheresTouch(capsule->mBottom, *sphere)) {
        psCopyVec4(point, &psAdd3<sVector4>(capsule->mBottom, psScale4XyFirst(psSub3<sVector4>(*sphere, capsule->mBottom), capsule->mBottom.w / reach)));
        return true;
    }
    return false;
}

// do the two capsules touch (the segments' distance within the sum of the top radii)? The point is on the
// line between the segments' nearest points at a's share of the two radii, the normal the unit direction from b's
// nearest point to a's
extern "C" bool capsuleIntersectCapsule(sCapsule* a, const sCapsule* b, sVector4* point, sVector4* normal) {
    sVector4 originA = a->mTop;
    sVector4 lineA = psSub3<sVector4>(a->mBottom, a->mTop);
    sVector4 originB = b->mTop;
    sVector4 lineB = psSub3<sVector4>(b->mBottom, b->mTop);
    originA.w = lineA.w = originB.w = lineB.w = 0.0f;
    f32 s;
    f32 t;
    f32 distance = segmentsClosestDistanceSq(&originA, &lineA, &originB, &lineB, &s, &t);
    const sVector4& startA = originA;
    const sVector4& dirA = lineA;
    const sVector4& startB = originB;
    const sVector4& dirB = lineB;
    f32 radii = a->mTop.w + b->mTop.w;
    if (distance > radii * radii) {
        return false;
    }
    sVector4 nearestA = psAdd3(startA, psScale4(dirA, s));
    sVector4 nearestB = psAdd3(startB, psScale4(dirB, t));
    psCopyVec4(normal, &psSub3(nearestB, nearestA));
    psCopyVec4(point, &psAdd3(nearestA, psScale4XyFirst(*normal, a->mTop.w / radii)));
    normalizeXyzNewton(*normal);
    psCopyVec4(normal, &psNeg3Pairs(*normal));
    return true;
}

// does the capsule touch the box placed by the matrix? The segment within the top radius (the normal
// there), else either end sphere (the normal the unit direction from the point to that end's centre); the point turned
// into the world
extern "C" bool capsuleIntersectBounds(const sCapsule* __restrict capsule, const sBounds* box, const sMatrix* matrix, sVector4* point, sVector4* normal) {
    sSegment segment;
    psCopyVec4Pairs(segment.mStart, &capsule->mTop);
    psCopyVec4(&segment.mEnd, &capsule->mBottom);
    if (boundsIsSegmentWithinToleranceWithNormalThroughMatrix(box, &segment, matrix, point, capsule->mTop.w, normal)) {
        point->w = 1.0f;
        psXformPoint(point, point, matrix);
        return true;
    }
    if (boundsIntersectSphereThroughMatrix(box, &capsule->mTop, matrix, point)) {
        point->w = 1.0f;
        psXformPoint(point, point, matrix);
        psCopyVec4(normal, &psSub3<sVector4>(capsule->mTop, *point));
        normalizeXyzNewton(*normal);
        psCopyVec4(normal, normal);
        return true;
    }
    if (boundsIntersectSphereThroughMatrix(box, &capsule->mBottom, matrix, point)) {
        point->w = 1.0f;
        psXformPoint(point, point, matrix);
        psCopyVec4(normal, &psSub3<sVector4>(capsule->mBottom, *point));
        normalizeXyzNewton(*normal);
        psCopyVec4(normal, normal);
        return true;
    }
    return false;
}

// the squared distance between the segments origin0 + s dir0 and origin1 + t dir1 (s, t in 0..1) by the
// region case analysis of the closest points (parallel segments apart), the two parameters to s and t
extern "C" f32 segmentsClosestDistanceSq(const sVector4* origin0, const sVector4* dir0, const sVector4* origin1, const sVector4* dir1,
                           f32* s, f32* t) {
    sVector4 diff = psSub3(*origin0, *origin1);
    f32 a00 = psLengthSq3(dir0);
    sVector4 negative = psNeg3Pairs(*dir0);
    f32 a01 = psDot3BzEarly(&negative, dir1);
    f32 a11 = psLengthSq3(dir1);
    f32 b0 = psDot3(&diff, dir0);
    f32 c = psLengthSq3(&diff);
    f32 cross = a00 * a11 - a01 * a01;
    f32 det = absf(cross);
    f32 b1, fs, ft, distance, tmp;
    if (det >= 1e-5f) {
        b1 = -psDot3(&diff, dir1);
        fs = a01 * b1 - a11 * b0;
        ft = a01 * b0 - a00 * b1;
        if (fs >= 0.0f) {
            if (fs <= det) {
                if (ft >= 0.0f) {
                    if (ft <= det) {
                        f32 inverse = 1.0f / det;
                        fs *= inverse;
                        ft *= inverse;
                        distance = fs * (a00 * fs + a01 * ft + 2.0f * b0) + ft * (a01 * fs + a11 * ft + 2.0f * b1) + c;
                    } else {
                        ft = 1.0f;
                        tmp = a01 + b0;
                        if (tmp >= 0.0f) {
                            fs = 0.0f;
                            distance = a11 + 2.0f * b1 + c;
                        } else if (-tmp >= a00) {
                            fs = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            fs = -tmp / a00;
                            distance = tmp * fs + a11 + 2.0f * b1 + c;
                        }
                    }
                } else {
                    ft = 0.0f;
                    if (b0 >= 0.0f) {
                        fs = 0.0f;
                        distance = c;
                    } else if (-b0 >= a00) {
                        fs = 1.0f;
                        distance = a00 + 2.0f * b0 + c;
                    } else {
                        fs = -b0 / a00;
                        distance = b0 * fs + c;
                    }
                }
            } else {
                if (ft >= 0.0f) {
                    if (ft <= det) {
                        fs = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            ft = 0.0f;
                            distance = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            ft = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            ft = -tmp / a11;
                            distance = tmp * ft + a00 + 2.0f * b0 + c;
                        }
                    } else {
                        tmp = a01 + b0;
                        if (-tmp <= a00) {
                            ft = 1.0f;
                            if (tmp >= 0.0f) {
                                fs = 0.0f;
                                distance = a11 + 2.0f * b1 + c;
                            } else {
                                fs = -tmp / a00;
                                distance = tmp * fs + a11 + 2.0f * b1 + c;
                            }
                        } else {
                            fs = 1.0f;
                            tmp = a01 + b1;
                            if (tmp >= 0.0f) {
                                ft = 0.0f;
                                distance = a00 + 2.0f * b0 + c;
                            } else if (-tmp >= a11) {
                                ft = 1.0f;
                                distance = a00 + a11 + c + 2.0f * (b0 + tmp);
                            } else {
                                ft = -tmp / a11;
                                distance = tmp * ft + a00 + 2.0f * b0 + c;
                            }
                        }
                    }
                } else {
                    if (-b0 < a00) {
                        ft = 0.0f;
                        if (b0 >= 0.0f) {
                            fs = 0.0f;
                            distance = c;
                        } else {
                            fs = -b0 / a00;
                            distance = b0 * fs + c;
                        }
                    } else {
                        fs = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            ft = 0.0f;
                            distance = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            ft = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            ft = -tmp / a11;
                            distance = tmp * ft + a00 + 2.0f * b0 + c;
                        }
                    }
                }
            }
        } else {
            if (ft >= 0.0f) {
                if (ft <= det) {
                    fs = 0.0f;
                    if (b1 >= 0.0f) {
                        ft = 0.0f;
                        distance = c;
                    } else if (-b1 >= a11) {
                        ft = 1.0f;
                        distance = a11 + 2.0f * b1 + c;
                    } else {
                        ft = -b1 / a11;
                        distance = b1 * ft + c;
                    }
                } else {
                    tmp = a01 + b0;
                    if (tmp < 0.0f) {
                        ft = 1.0f;
                        if (-tmp >= a00) {
                            fs = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            fs = -tmp / a00;
                            distance = tmp * fs + a11 + 2.0f * b1 + c;
                        }
                    } else {
                        fs = 0.0f;
                        if (b1 >= 0.0f) {
                            ft = 0.0f;
                            distance = c;
                        } else if (-b1 >= a11) {
                            ft = 1.0f;
                            distance = a11 + 2.0f * b1 + c;
                        } else {
                            ft = -b1 / a11;
                            distance = b1 * ft + c;
                        }
                    }
                }
            } else {
                if (b0 < 0.0f) {
                    ft = 0.0f;
                    if (-b0 >= a00) {
                        fs = 1.0f;
                        distance = a00 + 2.0f * b0 + c;
                    } else {
                        fs = -b0 / a00;
                        distance = b0 * fs + c;
                    }
                } else {
                    fs = 0.0f;
                    if (b1 >= 0.0f) {
                        ft = 0.0f;
                        distance = c;
                    } else if (-b1 >= a11) {
                        ft = 1.0f;
                        distance = a11 + 2.0f * b1 + c;
                    } else {
                        ft = -b1 / a11;
                        distance = b1 * ft + c;
                    }
                }
            }
        }
    } else {
        if (a01 > 0.0f) {
            if (b0 >= 0.0f) {
                fs = 0.0f;
                ft = 0.0f;
                distance = c;
            } else if (-b0 <= a00) {
                fs = -b0 / a00;
                ft = 0.0f;
                distance = b0 * fs + c;
            } else {
                b1 = -psDot3(&diff, dir1);
                fs = 1.0f;
                tmp = a00 + b0;
                if (-tmp >= a01) {
                    ft = 1.0f;
                    distance = a00 + a11 + c + 2.0f * (a01 + b0 + b1);
                } else {
                    ft = -tmp / a01;
                    distance = a00 + 2.0f * b0 + c + ft * (a11 * ft + 2.0f * (a01 + b1));
                }
            }
        } else {
            if (-b0 >= a00) {
                fs = 1.0f;
                ft = 0.0f;
                distance = a00 + 2.0f * b0 + c;
            } else if (b0 <= 0.0f) {
                fs = -b0 / a00;
                ft = 0.0f;
                distance = b0 * fs + c;
            } else {
                b1 = -psDot3(&diff, dir1);
                fs = 0.0f;
                if (b0 >= -a01) {
                    ft = 1.0f;
                    distance = a11 + 2.0f * b1 + c;
                } else {
                    ft = -b0 / a01;
                    distance = c + ft * (2.0f * b1 + a11 * ft);
                }
            }
        }
    }
    if (s) {
        *s = fs;
    }
    if (t) {
        *t = ft;
    }
    return absf(distance);
}

// swaps the byte order of count 64-bit words in place
extern "C" void byteSwapU64Array(void* data, u32 count) {
    u64* words = (u64*)data;
    for (u32 i = 0; i < count; i++) {
        words[i] = swapU64(words[i]);
    }
}

// swaps the byte order of count 32-bit words in place
extern "C" void byteSwapU32Array(void* data, u32 count) {
    u32* words = (u32*)data;
    for (u32 i = 0; i < count; i++) {
        words[i] = swapU32(words[i]);
    }
}

// swaps the byte order of count 16-bit halves in place
extern "C" void byteSwapU16Array(void* data, u32 count) {
    u16* halves = (u16*)data;
    for (u32 i = 0; i < count; i++) {
        halves[i] = swapU16(halves[i]);
    }
}
