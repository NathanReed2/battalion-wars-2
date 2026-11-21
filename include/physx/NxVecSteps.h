// The small vector steps the row and contact code spells out component by component, shared by every unit that
// expands the joint rows (JointRows.h).
#ifndef PHYSX_NXVECSTEPS_H
#define PHYSX_NXVECSTEPS_H

#include "physx/NxVec3.h"
#include "physx/px_types.h"

// scale with the components declared x, y, z and computed z, y, x
static inline void scaleZyxDeclXyz(NxVec3& result, const NxVec3& v, f32 s)
{
    f32 x, y, z;
    z = v.z * s;
    y = v.y * s;
    x = v.x * s;
    result.x = x;
    result.y = y;
    result.z = z;
}

static inline void addTo(NxVec3& a, const NxVec3& b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
}

static inline void copy(NxVec3& to, const NxVec3& from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// The SDK's three-float constructor: the arguments are computed before the stores
static inline void assign(NxVec3& result, f32 x, f32 y, f32 z)
{
    result.x = x;
    result.y = y;
    result.z = z;
}

static inline void sum(NxVec3& result, const NxVec3& a, const NxVec3& b)
{
    assign(result, a.x + b.x, a.y + b.y, a.z + b.z);
}

#endif
