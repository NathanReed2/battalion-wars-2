// Engine support code: number formatting, sine and cosine, segments, matrices, quaternions.
#include "game/cLog.h"
#include "game/cFreelist.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/vsprintf.h"
#include "game/sQuaternion.h"
#include "game/sQuatInterp.h"
#include "game/sSegment.h"
#include "game/sVector4.h"
#include "game/cPhysicsObject.h"
#include "game/net/placement_new.h"
#include "game/sFreelistSlot.h"
#include "game/sSlotChain.h"
#include "game/net/sVec2.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/fxMath.h"

extern "C" {

char sRadixDigits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

u32 gRandomSeed;                        // the random number generators' states (their users step them inline)
u32 gVariationRandomSeed;               // the sound and animation variations'

f64 fxMathTimesTen(f64 value) {
    return value * 10.0;
}

wchar_t* wideStrFromUnsigned(u32 value, wchar_t* out, u32 radix) {
    wchar_t* start = out;
    wchar_t digits[36];
    int count = 0;
    do {
        digits[count++] = sRadixDigits[value % radix];
    } while ((value /= radix) != 0);
    while (count > 0) {
        *out++ = digits[--count];
    }
    *out = 0;
    return start;
}

wchar_t* wideStringFromInteger(u64 value, wchar_t* out, u64 radix) {
    wchar_t* start = out;
    wchar_t digits[32];
    int count = 0;
    do {
        digits[count++] = sRadixDigits[value % radix];
    } while ((value /= radix) != 0);
    while (count > 0) {
        *out++ = digits[--count];
    }
    *out = 0;
    return start;
}

// clamped to [-1, 1]
static inline f32 clampUnit(f32 v) {
    f32 d = 1.0f - v;
    v = d >= 0.0f ? v : 1.0f;
    d = v - -1.0f;
    return d >= 0.0f ? v : -1.0f;
}

f32 mathAsinClamped(f32 x) {
    return asin(clampUnit(x));
}

f32 mathAcosClamped(f32 x) {
    return acos(clampUnit(x));
}

// sine by a series on the angle's distance to the nearest multiple of pi/2
extern const f32 kPiPair;                  // pi

f32 mathSine(f32 angle) {
    f32 x = angle >= 0.0f ? angle : kPiPair + -angle;
    int quadrant = (int)(x / 1.570796f);
    f32 r;
    if (quadrant & 1) {
        r = 1.570796f * (quadrant + 1) - x;
    } else {
        r = x - 1.570796f * quadrant;
    }
    f32 r2 = r * r;
    f32 s = r * (1.0f - r2 * (0.16666667f - r2 * (0.008333334f - r2 * (0.0001984127f - r2 * 0.0000027557319f))));
    if ((quadrant & 3) > 1) {
        s *= -1.0f;
    }
    return clampUnit(s);
}

static inline f32 cosine(f32 angle) {
    return mathSine(1.570796f + angle);
}

// cosine
f32 mathCosine(f32 angle) {
    return cosine(angle);
}

void mathSinCos(f32* sinOut, f32* cosOut, f32 angle) {
    *sinOut = mathSine(angle);
    *cosOut = cosine(angle);
}

f32 segmentComputePointDistanceSegmentFirst(const sSegment* segment, const sVector4* point, f32* t) {
    return segmentComputePointDistance(point, segment, t);
}

f32 segmentComputeClampedPointDistanceSegmentFirst(const sSegment* segment, const sVector4* point, f32* t) {
    return segmentComputeClampedPointDistance(point, segment, t);
}

// -1 when the foot is outside, *t its position along the segment
f32 segmentComputePointDistance(const sVector4* point, const sSegment* segment, f32* t) {
    sVector4 foot;
    sVector4 direction = psSub3(segment->mEnd, segment->mStart);
    f32 lengthSq = psLengthSq3(&direction);
    if (lengthSq == 0.0f) {
        sVector4 offset = psSub3(segment->mStart, *point);
        offset.w = 0.0f;
        if (t) {
            *t = 0.0f;
        }
        return vecLength(&offset);
    }
    sVector4 toPoint = psSub3(*point, segment->mStart);
    f32 along = psDot3(&toPoint, &direction) / lengthSq;
    if (t) {
        *t = along;
    }
    if (along < 0.0f || along > 1.0f) {
        return -1.0f;
    }
    psCopyVec4(&foot, &psMadd3XyC(segment->mStart, direction, along));
    f32 gapSq = psLengthSq3(&psSub3(*point, foot));
    if (gapSq > 0.0f) {
        gapSq = psSqrtNewton(gapSq);
    }
    return gapSq;
}

// when the foot is outside, the distance to the nearer end point (t <= 0: the start)
f32 segmentComputeClampedPointDistance(const sVector4* point, const sSegment* segment, f32* t) {
    f32 along;
    f32 distance = segmentComputePointDistance(point, segment, &along);
    if (t) {
        *t = along;
    }
    if (distance >= 0.0f) {
        return distance;
    }
    if (along <= 0.0f) {
        sVector4 offset = psSub3(*point, segment->mStart);
        return psSqrtNewton(psLengthSq3(&offset));
    }
    sVector4 offset = psSub3(*point, segment->mEnd);
    return psSqrtNewton(psLengthSq3(&offset));
}

static inline f32 minf(f32 a, f32 b) {
    if (b - a < 0.0f) {
        a = b;
    }
    return a;
}

// the position on a goes to *s, on b to *t; parallel case: the end points of a against b, then of b against b itself
f32 segmentComputeSegmentDistance(const sSegment* a, const sSegment* b, f32* s, f32* t) {
    sVector4 dirA = psSub3(a->mEnd, a->mStart);
    sVector4 dirB = psSub3(b->mEnd, b->mStart);
    f32 lenSqA = 0.0f;
    f32 dotAB = 0.0f;
    f32 negLenSqB = 0.0f;
    f32 negDotAR = 0.0f;
    f32 negDotBR = 0.0f;
    // per axis
    const f32* da = &dirA.x;
    const f32* db = &dirB.x;
    const f32* startA = &a->mStart.x;
    const f32* startB = &b->mStart.x;
    for (int k = 0; k < 3; k++) {
        lenSqA += da[k] * da[k];
        negLenSqB -= db[k] * db[k];
        dotAB += da[k] * db[k];
        f32 r = startA[k] - startB[k];
        negDotAR -= r * da[k];
        negDotBR -= r * db[k];
    }
    f32 negDotAB = -dotAB;
    f32 sA;
    f32 tB;
    if (lenSqA == 0.0f) {
        // a is a point: its start against b
        *s = 0.0f;
        f32 distance = segmentComputePointDistanceSegmentFirst(b, &a->mStart, t);
        if (distance >= 0.0f) {
            return distance;
        }
        const sVector4* end = *t <= 0.0f ? &b->mStart : &b->mEnd;
        sVector4 offset = psSub3(a->mStart, *end);
        *t = clampInPlace(*t, 0.0f, 1.0f);
        return vecLength(&offset);
    }
    if (negLenSqB == 0.0f) {
        // b is a point: its start against a (*t, not *s, picks the end point of a)
        *t = 0.0f;
        f32 distance = segmentComputePointDistanceSegmentFirst(a, &b->mStart, s);
        if (distance >= 0.0f) {
            return distance;
        }
        const sVector4* end = *t <= 0.0f ? &a->mStart : &a->mEnd;
        sVector4 offset = psSub3(b->mStart, *end);
        *s = clampInPlace(*s, 0.0f, 1.0f);
        return vecLength(&offset);
    }
    if (negDotAB == 0.0f) {
        sA = negDotAR / lenSqA;
        tB = negDotBR / negLenSqB;
    } else {
        f32 denominator = negDotAB * dotAB - lenSqA * negLenSqB;
        if (denominator == 0.0f) {
            // parallel
            *s = 0.0f;
            f32 first = segmentComputePointDistanceSegmentFirst(b, &a->mStart, t);
            if (*t >= 0.0f && *t <= 1.0f) {
                return first;
            }
            *s = 1.0f;
            f32 second = segmentComputePointDistanceSegmentFirst(b, &a->mEnd, t);
            if (*t >= 0.0f && *t <= 1.0f) {
                return second;
            }
            f32 best = minf(second, first);
            *t = 0.0f;
            f32 third = segmentComputePointDistanceSegmentFirst(b, &b->mStart, s);      // b is the segment here too
            if (*s >= 0.0f && *s <= 1.0f) {
                return third;
            }
            best = minf(third, best);
            *t = 1.0f;
            f32 fourth = segmentComputePointDistanceSegmentFirst(b, &b->mEnd, s);       // likewise
            if (*s >= 0.0f && *s <= 1.0f) {
                return fourth;
            }
            return minf(fourth, best);
        }
        tB = (negDotAR * dotAB - negDotBR * lenSqA) / denominator;
        sA = (negDotAR * negLenSqB - negDotBR * negDotAB) / -denominator;
    }
    *s = sA;
    f32 sClamped = clampInPlace(sA, 0.0f, 1.0f);
    f32 tClamped = clampInPlace(tB, 0.0f, 1.0f);
    *t = tB;
    sVector4 footA = psAdd3(a->mStart, scaled(dirA, sClamped));
    sVector4 footB = psAdd3(b->mStart, scaled(dirB, tClamped));
    return fastSqrtAssigned(psLengthSq3(&psSub3Pairs(footA, footB)));
}

// 1 / sin of the angle whose cosine is dot
static inline f32 inverseSine(f32 dot) {
    return psInverseRootNewtonFromCosine(dot);
}

void matrixMultiply(sMatrix* out, const sMatrix* a, const sMatrix* b) {
    psMulMtx44F27(out, a, b);
}

sQuaternion quaternionMultiply(const sQuaternion& a, const sQuaternion& b) {
    sQuaternion r;
    r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    r.y = a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z;
    r.z = a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x;
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
}

// the w column is ww - ww; the six cross products are doubled in place before the sums
void quaternionToRotationMatrix(sVector4* m, const sQuaternion* q) {
    f32 x = q->x;
    f32 y = q->y;
    f32 z = q->z;
    f32 w = q->w;
    f32 xx = x * x;
    f32 yy = y * y;
    f32 zz = z * z;
    f32 ww = w * w;
    f32 xy = x * y;
    f32 wz = w * z;
    f32 xz = x * z;
    f32 wy = w * y;
    f32 yz = y * z;
    f32 wx = w * x;
    f32 zero = ww - ww;
    xy += xy;
    wz += wz;
    xz += xz;
    wy += wy;
    yz += yz;
    wx += wx;
    m[0].x = ww + xx - yy - zz;
    m[0].y = xy + wz;
    m[0].z = xz - wy;
    m[0].w = zero;
    m[1].x = xy - wz;
    m[1].y = ww - xx + yy - zz;
    m[1].z = yz + wx;
    m[1].w = zero;
    m[2].x = xz + wy;
    m[2].y = yz - wx;
    m[2].z = ww - xx - yy + zz;
    m[2].w = zero;
}

void quaternionInterpEvaluate(sQuaternion* out, sQuatInterp* __restrict interp, f32 t) {
    switch (interp->mMode) {
    case 0: {
        f32 angle, sinAngle, sinFrom;
        sinFrom = sin((1.0f - t) * interp->mAngle);
        angle = interp->mAngle;
        sinAngle = interp->mSinAngle;
        f32 weightFrom = sinAngle * sinFrom;
        f32 weightTo = interp->mSinAngle * sinf(t * angle);
        register f32 fromXy, fromZw, toXy, toZw;
        register const void* from = &interp->mFrom.x;
        register const void* fromHigh = &interp->mFrom.z;
        register const void* to = &interp->mTo.x;
        register const void* toHigh = &interp->mTo.z;
        PS_LOAD_PAIR_INTO(fromXy, from);
        PS_LOAD_PAIR_INTO(fromZw, fromHigh);
        PS_LOAD_PAIR_INTO(toXy, to);
        PS_LOAD_PAIR_INTO(toZw, toHigh);
        psLerpPairs(out, toXy, toZw, fromXy, fromZw, weightTo, weightFrom);
        break;
    }
    default: {
        f32 weightTo = t;
        f32 weightFrom = 1.0f - t;
        register f32 fromXy, fromZw, toXy, toZw;
        register const void* from = &interp->mFrom.x;
        register const void* fromHigh = &interp->mFrom.z;
        register const void* to = &interp->mTo.x;
        register const void* toHigh = &interp->mTo.z;
        PS_LOAD_PAIR_INTO(fromXy, from);
        PS_LOAD_PAIR_INTO(fromZw, fromHigh);
        PS_LOAD_PAIR_INTO(toXy, to);
        PS_LOAD_PAIR_INTO(toZw, toHigh);
        psLerpPairs(out, toXy, toZw, fromXy, fromZw, weightTo, weightFrom);
        break;
    }
    case 2: {
        out->x = -interp->mFrom.y;
        out->y = interp->mFrom.x;
        out->z = -interp->mFrom.w;
        out->w = interp->mFrom.z;
        f32 weightFrom = sin(1.5707964f * (1.0f - t));
        f32 weightTo = sin(1.5707964f * t);
        *out = psAdd4(psScale4XyFirst(interp->mFrom, weightFrom), psScale4(*out, weightTo));
        break;
    }
    }
}

extern const f32 kNearlyOne;                  // 0.95

void quaternionInterpInit(const sQuaternion* from, const sQuaternion* to, sQuatInterp* interp) {
    f32 dot = psQuatInterpPrepareC(from, to, interp);
    if (dot > -0.95f) {
        if (dot < kNearlyOne) {
            f32 angle = (f32)acos(dot);
            interp->mAngle = angle;
            interp->mMode = 0;
            interp->mSinAngle = inverseSine(dot);
        } else {
            interp->mMode = 1;
            interp->mAngle = 0.0f;
            interp->mSinAngle = 0.0f;
        }
    } else {
        f32 angle = (f32)acos(dot);
        interp->mAngle = angle;
        interp->mMode = 2;
        interp->mSinAngle = inverseSine(dot);
    }
}

// xyz scaled to length 1 (to 0 when shorter than 1e-6); w is kept
// normalize with the length through psSqrtNewton
static inline void normalizeNewton(sVector4& v) {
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

// normalize through fastSqrt of psLengthSq3's sum
static inline void normalizeAssigned(sVector4& v) {
    f32 length = fastSqrt(psLengthSq3(&v));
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

// xyz scaled to length 1 through fastSqrt
static inline void normalize(sVector4& v) {
    f32 length = fastSqrt(vecLengthSq(&v));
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

// out = a x b, the components into locals first, then stored (w left)
static inline void crossInto(sVector4& out, const sVector4& a, const sVector4& b) {
    f32 x = a.y * b.z - a.z * b.y;
    f32 y = a.z * b.x - a.x * b.z;
    f32 z = a.x * b.y - a.y * b.x;
    out.x = x;
    out.y = y;
    out.z = z;
}

// out = a x b written straight into out's members (out must not be a or b)
static inline void crossIntoMembers(sVector4& out, const sVector4& a, const sVector4& b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

// a frame axis scaled to length 1
static inline void normalizeAxis(sVector4& v) {
    normalizeNewton(v);
}

// Both side rows take w from row 2 before it is set to 0, as the up row and the first cross.
void matrixBuildFrameKeepingUp(sMatrix* m, const sVector4* forward) {
    psCopyVec4(&m->mRow[2], forward);
    m->mRow[2].w = 0.0f;
    normalizeAxis(m->mRow[2]);
    crossInto(m->mRow[0], m->mRow[1], m->mRow[2]);
    m->mRow[0].w = m->mRow[2].w;
    m->mRow[0].y = 0.0f;
    m->mRow[0].w = 0.0f;
    normalizeAxis(m->mRow[0]);
    crossIntoMembers(m->mRow[1], m->mRow[2], m->mRow[0]);
    m->mRow[1].w = m->mRow[2].w;
    m->mRow[1].w = 0.0f;
    normalizeAxis(m->mRow[1]);
    if (m->mRow[1].y < 0.0f) {
        sVector4 n;
        psNeg3(&n, m->mRow[1]);
        psCopyVec4(&m->mRow[1], &n);
    }
}

// (a, b) scaled to length 1, to 0 when shorter than 1e-6
static inline void normalize2(sVec2& v) {
    f32 length = squareRoot(v.x * v.x + v.y * v.y);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    } else {
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// returns the angle still to go, 0 when the matrix already points there
f32 matrixTurnForwardToward(sMatrix* matrix, f32 maxAngle, const sVector4* direction) {
    sVec2 wanted;
    wanted.x = direction->x;
    wanted.y = direction->z;
    f32 wantedLevel = sqrtOf(wanted.x * wanted.x + wanted.y * wanted.y);
    wanted.y = wantedLevel;
    wanted.x = direction->y;
    normalize2(wanted);
    sVec2 current;
    current.x = matrix->mRow[2].x;
    current.y = matrix->mRow[2].z;
    f32 currentLevel = sqrtOf(current.x * current.x + current.y * current.y);
    current.y = currentLevel;
    current.x = matrix->mRow[2].y;
    normalize2(current);
    f32 remaining = (f32)acos(current.x * wanted.x + current.y * wanted.y);
    if (remaining) {
        if (remaining < maxAngle) {
            maxAngle = remaining;
            remaining = 0.0f;
        }
        if (current.y * wanted.x + -current.x * wanted.y < 0.0f) {
            f32 sine = sin(maxAngle);
            f32 cosine = cos(maxAngle);
            psRotateX(matrix, sine, cosine);
        } else {
            maxAngle = -maxAngle;
            f32 sine = sin(maxAngle);
            f32 cosine = cos(maxAngle);
            psRotateX(matrix, sine, cosine);
        }
    }
    return remaining;
}

// rows 0 and 2 rotate
f32 matrixTurnAboutYToward(sMatrix* matrix, f32 maxAngle, const sVector4* direction) {
    sVec2 wanted;
    wanted.x = direction->x;
    wanted.y = direction->z;
    normalize2(wanted);
    sVec2 current;
    current.x = matrix->mRow[2].x;
    current.y = matrix->mRow[2].z;
    normalize2(current);
    f32 remaining = (f32)acos(current.x * wanted.x + current.y * wanted.y);
    if (remaining) {
        if (remaining < maxAngle) {
            maxAngle = remaining;
            remaining = 0.0f;
        }
        if (current.y * wanted.x + -current.x * wanted.y < 0.0f) {
            maxAngle = -maxAngle;
            f32 sine = sin(maxAngle);
            f32 cosine = cos(maxAngle);
            psRotateYRow2First(*matrix, sine, cosine);
        } else {
            f32 sine = sin(maxAngle);
            f32 cosine = cos(maxAngle);
            psRotateYRow2First(*matrix, sine, cosine);
        }
    }
    return remaining;
}

// a x b built member by member into a local
static inline sVector4 crossByMembers(const sVector4& a, const sVector4& b, const f32& w) {
    sVector4 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.w = w;
    return r;
}

// the up reference (y, or -z / +z when the forward is almost vertical), right = up x forward,
// up = forward x right, both normalized.
static inline void buildAxes(sVector4& right, sVector4& reference, const sVector4& forward) {
    psCopyVec4HiSplit(&reference, &sVector4(0.0f, 1.0f, 0.0f, 0.0f));
    f32 alignment = psDot3(&forward, &reference);
    if (alignment > 0.9999f) {
        psCopyVec4HiSplit(&reference, &sVector4(0.0f, 0.0f, -1.0f, 0.0f));
    } else if (alignment < -0.9999f) {
        psCopyVec4HiSplit(&reference, &sVector4(0.0f, 0.0f, 1.0f, 0.0f));
    }
    psCopyVec4(&right, &crossByMembers(reference, forward, reference.w));
    normalize(right);
    psCopyVec4HiFirst(&reference, &crossByMembers(forward, right, forward.w));
    normalize(reference);
}

void matrixBuildRightUpForward(sVector4* matrix, const sVector4* direction) {
    sVector4 forward;
    forward.x = direction->x;
    forward.y = direction->y;
    forward.z = direction->z;
    forward.w = 0.0f;
    sVector4 right;
    sVector4 reference;
    sVector4* up = &reference;
    normalize(forward);
    buildAxes(right, *up, forward);
    psCopyVec4(&matrix[0], &right);
    psCopyVec4(&matrix[1], &reference);
    psCopyVec4(&matrix[2], &forward);
}

void matrixBuildUpForwardRight(sMatrix* matrix, const sVector4* direction) {
    sVector4 forward;
    forward.x = direction->x;
    forward.y = direction->y;
    forward.z = direction->z;
    forward.w = 0.0f;
    sVector4 right;
    sVector4 reference;
    sVector4* up = &reference;
    normalizeAssigned(forward);
    buildAxes(right, *up, forward);
    psCopyVec4(&matrix->mRow[0], &reference);
    psCopyVec4(&matrix->mRow[1], &forward);
    psCopyVec4(&matrix->mRow[2], &right);
}

// the new forward copied from the cross's temporary into the old forward's slot
void matrixLayOnSurface(sVector4* matrix, const sVector4* normal) {
    f32 zero = 0.0f;
    sVector4 up;
    up.x = normal->x;
    up.y = normal->y;
    up.z = normal->z;
    up.w = zero;
    sVector4 forward = matrix[2];
    f32 alignment = psDot3(&forward, &up);
    if (!(alignment > 0.9999f || alignment < -0.9999f)) {
        sVector4 right = crossByMembers(up, forward, zero);
        normalizeAxis(right);
        psCopyVec4(&forward, &crossByMembers(right, up, right.w));
        normalizeAxis(forward);
        psCopyVec4(&matrix[0], &right);
        psCopyVec4(&matrix[1], &up);
        psCopyVec4(&matrix[2], &forward);
    }
}

}

// the identity matrix, built by the static initialiser (the rows are made in temporaries first)
sMatrix gIdentityMatrix = {sVector4(1.0f, 0.0f, 0.0f, 0.0f), sVector4(0.0f, 1.0f, 0.0f, 0.0f), sVector4(0.0f, 0.0f, 1.0f, 0.0f), sVector4(0.0f, 0.0f, 0.0f, 1.0f)};
