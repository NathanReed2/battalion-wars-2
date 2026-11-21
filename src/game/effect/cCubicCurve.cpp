// A cubic curve between two keys (cCubicCurve) and the game's table-driven random numbers.
#include "game/cCubicCurve.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/sHeapArena.h"
#include "MSL/cmath"

cCurveBase::cCurveBase() {
}

// The coefficients are written to the members and read back
// Bezier control points p0 + m0 and p1 + m1 as polynomial coefficients
void cCubicCurve::setBezier(const sVector4& p0, const sVector4& m0, const sVector4& p1, const sVector4& m1) {
    psCutPad(this);
    sVector4 c1 = psAdd3(p0, m0);
    sVector4 c2 = psAdd3(p1, m1);
    psCopyVec4(&mLinear, &psScale4(psSub3(c1, p0), 3.0f));
    psCopyVec4(&mQuadratic, &psSub3(psScale4Pairs(psSub3(c2, c1), 3.0f), mLinear));
    psCopyVec4(&mCubic, &psSub3(psSub3(psSub3(p1, p0), mLinear), mQuadratic));
    psCopyVec4(&mOrigin, &p0);
}

static inline sVector4 scaledPairs(const sVector4& v, f32 s) {
    return psScale4(v, s);
}

static inline sVector4 scaledBy(const sVector4& v, f32 s) {
    return scaledPairs(v, s);
}

static inline sVector4 times(const sVector4& v, f32 s) {
    return scaledBy(v, s);
}

static inline sVector4 cubicSum(const sVector4& origin, const sVector4& cubic, const sVector4& quadratic, const sVector4& linear,
                                f32 t, f32 t2, f32 t3) {
    return psAdd3(psAdd3(psAdd3(origin, times(cubic, t3)), times(quadratic, t2)), times(linear, t));
}

static inline sVector4 cubicAt(const sVector4& origin, const sVector4& cubic, const sVector4& quadratic, const sVector4& linear,
                               f32 t, f32 t2, f32 t3) {
    return cubicSum(origin, cubic, quadratic, linear, t, t2, t3);
}

sVector4 cCubicCurve::position(f32 t) const {
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    return cubicAt(mOrigin, mCubic, mQuadratic, mLinear, t, t2, t3);
}

sVector4 cCubicCurve::velocity(f32 t) const {
    f32 t2 = t * t;
    return psAdd3(psAdd3(psScale4(psScale4(mCubic, 3.0f), t2), psScale4(psScale4(mQuadratic, 2.0f), t)), mLinear);
}

static inline sVector4 secondDerivativeSum(const sVector4& cubic, const sVector4& quadratic, f32 t) {
    return psAdd3(times(times(cubic, 6.0f), t), times(quadratic, 2.0f));
}

static inline sVector4 secondDerivativeAt(const sVector4& cubic, const sVector4& quadratic, f32 t) {
    return secondDerivativeSum(cubic, quadratic, t);
}

sVector4 cCubicCurve::acceleration(f32 t) const {
    return secondDerivativeAt(mCubic, mQuadratic, t);
}

cCubicCurve::cCubicCurve() {
    mTime = 0.0f;
    mDuration = 0.0f;
}

// The straight line's two keys in one inline
static inline void setSpan(cCubicCurve* curve, f32 t0, f32 t1, const sVector4& p0, const sVector4& p1) {
    psCopyVec4(&curve->mStart, &p0);
    curve->mStartTime = t0;
    psCopyVec4(&curve->mEnd, &p1);
    curve->mEndTime = t1;
}

// -m's xyz (w kept)
static inline sVector4 negated(const sVector4& v) {
    return psNeg3Pairs(v);
}

// a straight line when the chord is short against the tangents, else the cubic through both tangents
void cCubicCurve::fit(f32 t0, f32 t1, const sVector4& p0, const sVector4& m0, const sVector4& p1, const sVector4& m1) {
    mTime = t0;
    mDuration = t1 - t0;
    sVector4 tangentDelta = psSub3(m1, m0);
    sVector4 chord = psSub3(p1, p0);
    sVector4 dir = chord;
    f32 chordLengthSq = psLengthSq3(&chord);
    f32 length = psSqrtNewton(psLengthSq3(&dir));
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        dir.x *= inverse;
        dir.y *= inverse;
        dir.z *= inverse;
    } else {
        dir.x = dir.y = dir.z = 0.0f;
    }
    if (chordLengthSq < mDuration * psDot3(&tangentDelta, &dir)) {
        setSpan(this, t0, t1, p0, p1);
        sVector4 velocity;
        if (mDuration > 1e-6f) {
            f32 inverse = 1.0f / mDuration;
            velocity.x = chord.x * inverse;
            velocity.y = chord.y * inverse;
            velocity.z = chord.z * inverse;
        } else {
            velocity.x = velocity.y = velocity.z = 0.0f;
        }
        velocity.w = chord.w;
        psCopyVec4(&mVelocity, &velocity);
        mMode = 0;
    } else {
        f32 speed = vecLength(&chord) / mDuration;
        f32 mean = (vecLength(&m0) + vecLength(&m1)) / 2.0f;
        if (std::fabs(mean) > 0.01f && std::fabs(mean) > 0.01f) {
            mSpeedScale = speed / mean;
        } else {
            mSpeedScale = 1.0f;
        }
        sVector4 out = psScale4PairsZwOwn(m0, mDuration * mSpeedScale / 3.0f);
        sVector4 in = psScale4(negated(m1), mDuration * mSpeedScale / 3.0f);
        setBezier(p0, out, p1, in);
        mMode = 1;
    }
}

// from + (to - from) * u
static inline sVector4 lerpAlong(const sVector4& from, const sVector4& to, f32 u) {
    sVector4 step = psSub3(to, from);
    return psAdd3(from, times(step, u));
}

// the position at time t, from the straight line or the cubic (fit decides the mode)
sVector4 cCubicCurve::positionAt(f32 t) const {
    switch (mMode) {  // any other mode: the result is left unset
    case 1:
        return position((t - mTime) / mDuration);
    case 0:
        if (t >= mEndTime) {
            return mEnd;
        }
        if (t <= mStartTime) {
            return mStart;
        }
        f32 span = mEndTime - mStartTime;
        return lerpAlong(mStart, mEnd, (t - mStartTime) / span);
    }
}

// the velocity at time t; the cubic's derivative is divided by duration * speed scale (not by the duration)
sVector4 cCubicCurve::velocityAt(f32 t) const {
    sVector4 result;
    switch (mMode) {
    case 1: {
        f32 scale = mDuration * mSpeedScale;
        sVector4 slope = velocity((t - mTime) / mDuration);
        if (scale > 1e-6f) {
            f32 inverse = 1.0f / scale;
            result.x = slope.x * inverse;
            result.y = slope.y * inverse;
            result.z = slope.z * inverse;
        } else {
            result.x = result.y = result.z = 0.0f;
        }
        result.w = slope.w;
        break;
    }
    case 0:
        result = mVelocity;
        break;
    }
    return result;
}

// the acceleration at time t, scaled as velocityAt; a straight line has none
sVector4 cCubicCurve::accelerationAt(f32 t) const {
    sVector4 result;
    switch (mMode) {
    case 1: {
        f32 scale = mDuration * mSpeedScale;
        sVector4 slope = acceleration((t - mTime) / mDuration);
        if (scale > 1e-6f) {
            f32 inverse = 1.0f / scale;
            result.x = slope.x * inverse;
            result.y = slope.y * inverse;
            result.z = slope.z * inverse;
        } else {
            result.x = result.y = result.z = 0.0f;
        }
        result.w = slope.w;
        break;
    }
    case 0:
        result.x = 0.0f;
        result.y = 0.0f;
        result.z = 0.0f;
        result.w = 0.0f;
        break;
    }
    return result;
}

// ---- random numbers: a table of floats in [0, 1) from a linear congruential generator, read in order ----
// Free functions (extern "C"): other units call them by these names.

extern u32 gRandomSeed;                                    // the generator's state

static f32* sRandomTable;
static s16 sRandomCount;
static u16 sRandomIndexA;                                   // randomTableNext, randomFloatBelow
static u16 sRandomIndexB;                                   // randomByteBelow, randomU16Below, randomU32Below
static u16 sRandomIndexC;                                   // randomFloatBelowSkipOne

extern "C" void randomTableFill(s16 count) {
    sRandomCount = count;
    sRandomTable = (f32*)heapAlloc(count * 4, 1, 10);
    gRandomSeed = 0xAD789FE6;
    while (count--) {
        gRandomSeed = gRandomSeed * 1664525 + 1013904223;
        sRandomTable[count] = (f32)((gRandomSeed >> 4) & 0x7FFF) / 32768.0f;
    }
}

extern "C" void randomSetIndexA(int seed) {
    sRandomIndexA = seed % sRandomCount;
}

extern "C" f32 randomTableNext() {
    sRandomIndexA = (sRandomIndexA + 1) % sRandomCount;
    return sRandomTable[sRandomIndexA];
}

extern "C" f32 randomFloatBelow(f32 limit) {
    sRandomIndexA = (sRandomIndexA + 1) % sRandomCount;
    return limit * sRandomTable[sRandomIndexA];
}

extern "C" u8 randomByteBelow(u8 limit) {
    sRandomIndexB = (sRandomIndexB + 1) % sRandomCount;
    return (u8)((f32)limit * sRandomTable[sRandomIndexB]);
}

extern "C" u16 randomU16Below(u16 limit) {
    sRandomIndexB = (sRandomIndexB + 1) % sRandomCount;
    return (u16)((f32)limit * sRandomTable[sRandomIndexB]);
}

extern "C" u32 randomU32Below(u32 limit) {
    sRandomIndexB = (sRandomIndexB + 1) % sRandomCount;
    return (u32)((f32)limit * sRandomTable[sRandomIndexB]);
}

extern "C" void randomSetIndexC(int seed) {
    sRandomIndexC = seed % sRandomCount;
}

extern "C" f32 randomFloatBelowSkipOne(f32 limit) {
    sRandomIndexC = (sRandomIndexC + 1) % sRandomCount;
    return limit * sRandomTable[sRandomIndexC++];
}

