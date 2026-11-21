// MSL's fabs pair, as <cmath>'s std::fabs(float) -> fabs_wrapper (NxMath::abs's body). fabsf has C linkage as in
// MSL's math.h.
#ifndef PHYSX_MSLFABS_H
#define PHYSX_MSLFABS_H

#include "physx/px_types.h"

extern "C" double __fabs(double); // the fabs instruction

inline double fabs(double x)
{
    return __fabs(x);
}

extern "C" inline f32 fabsf(f32 x)
{
    return (f32)fabs((double)x);
}

#endif
