#ifndef GAME_FASTSQRT_H
#define GAME_FASTSQRT_H

#include "game/gtypes.h"
#include "game/kuju_ps.h"

// The square root by one Newton step from the reciprocal square root estimate (0 for tiny values).
inline f32 fastSqrt(f32 x) {
    f32 estimate;
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    estimate = (three - square * x) * (estimate * half);
    return x * (estimate >= 0.0f ? estimate : x);
}

// fastSqrt, with the result written back into x
inline f32 fastSqrtIntoX(f32 x) {
    f32 estimate;
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    if (x <= 1.24726e-37f) {
        x = 0.0f;
    } else {
        estimate = rsqrtEstimate(x);
        square = estimate * estimate;
        estimate = (three - square * x) * (estimate * half);
        x = x * (estimate >= 0.0f ? estimate : x);
    }
    return x;
}

// fastSqrt with the constants assigned after their declarations
inline f32 fastSqrtAssigned(f32 x) {
    f32 result;
    f32 estimate;
    f32 square;
    f32 three, half;
    half = 0.5f;
    three = 3.0f;
    if (x <= 1.24726e-37f) {
        result = 0.0f;
    } else {
        estimate = rsqrtEstimate(x);
        square = estimate * estimate;
        estimate = (three - square * x) * (estimate * half);
        result = x * (estimate >= 0.0f ? estimate : x);
    }
    return result;
}

// |v|^2 of xyz
inline f32 vecLengthSq(const void* v) {
    return psLengthSq3(v);
}

// the square root as an inline of its own
inline f32 squareRoot(f32 x) {
    return psSqrtNewton(x);
}

// fastSqrt as an inline of its own
inline f32 sqrtOf(f32 x) {
    return fastSqrt(x);
}

// |v| of xyz
inline f32 vecLength(const void* v) {
    return psSqrtNewton(psLengthSq3(v));
}

// a lerp, t from a to b
inline f32 lerpf(f32 a, f32 b, f32 t) {
    return (b - a) * t + a;
}

// |v|^2 of xyz, z added last
inline f32 vecLengthZLateSq(const void* v) {
    return psLengthSq3ZInC(v);
}

inline f32 vecLengthZLate(const void* v) {
    return psSqrtNewtonHalfFirst(vecLengthZLateSq(v));
}

#endif
