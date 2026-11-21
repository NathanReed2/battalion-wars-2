// Vector inlines expanded in every caller.
#ifndef GAME_VEC_INLINES_H
#define GAME_VEC_INLINES_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"

// Scales the vector to the length; a vector of no length becomes zero. The Newton step is the asm block (square and
// estimate in place).
static inline void setLength(sVector4& v, f32 length) {
    f32 wanted = length;
    f32 lengthSq = vecLengthSq(&v);
    if (lengthSq > 1e-7f) {
        f32 estimate = psInverseRootNewton(lengthSq);
        f32 inverse = estimate >= 0.0f ? estimate : lengthSq;
        f32 scale = wanted * inverse;
        const f32& z = v.z;
        v.x *= scale;
        v.y *= scale;
        v.z = z * scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// 1 / sqrt(x) by one Newton step from the estimate (x itself where the step turns negative)
inline f32 inverseRoot(f32 x) {
    f32 estimate;
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    estimate = (three - square * x) * (estimate * half);
    return estimate >= 0.0f ? estimate : x;
}

// setLength with the Newton step as a callee of its own.
static inline void setLengthIpa(sVector4& v, f32 length) {
    f32 lengthSq = psLengthSq3(&v);
    if (lengthSq > 1e-7f) {
        f32 scale = length * inverseRoot(lengthSq);
        const f32& z = v.z;
        v.x *= scale;
        v.y *= scale;
        v.z = z * scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

#endif
