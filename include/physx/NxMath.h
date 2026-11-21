// NxMath: the SDK's scalar helpers (NxMath.h), inline.
#ifndef PHYSX_NXMATH_H
#define PHYSX_NXMATH_H

#include "physx/px_types.h"
#include "physx/px_libc.h"
#include "physx/MSLFabs.h"

class NxMath {
public:
    // the SDK's inlines
    static f32 sqrt(f32 a);
    static f32 abs(f32 a);
    static f32 acos(f32 f);
    static f32 recipSqrt(f32 a);
};

inline f32 NxMath::sqrt(f32 a)
{
    return PxFastSqrt(a);
}

inline f32 NxMath::abs(f32 a)
{
    return fabsf(a);
}

// MSL's acosf (math_double.h), an inline over acos
extern "C" inline f32 acosf(f32 x)
{
    return acos(x);
}

// NxPiF32 (NxMath.h)
static const f32 NxPiF32 = 3.141592653589793f;

inline f32 NxMath::acos(f32 f)
{
    // FPU inaccuracies
    if (f >= 1.0f) {
        return 0.0f;
    }
    if (f <= -1.0f) {
        return NxPiF32;
    }
    return ::acosf(f);
}

inline f32 NxMath::recipSqrt(f32 a)
{
    return 1.0f / PxFastSqrt(a);
}

#endif
