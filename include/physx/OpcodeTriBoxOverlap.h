// OPCODE's OPC_TriBoxOverlap.h: the separating-axis macros and the plane test of the AABB and OBB colliders'
// TriBoxOverlap (OPC_AABBCollider, OPC_LSSCollider).
#ifndef PHYSX_OPCODETRIBOXOVERLAP_H
#define PHYSX_OPCODETRIBOXOVERLAP_H

#include "physx/OpcodeHelpers.h"

#define FINDMINMAX(x0, x1, x2, min, max) \
    min = max = x0;                      \
    if (x1 < min)                        \
        min = x1;                        \
    if (x1 > max)                        \
        max = x1;                        \
    if (x2 < min)                        \
        min = x2;                        \
    if (x2 > max)                        \
        max = x2;

// OPCODE's separating axis tests of an edge (a, b) against the box (fa, fb: their absolute values).
#define AXISTEST_X01(a, b, fa, fb)       \
    min = a * v0.y - b * v0.z;           \
    max = a * v2.y - b * v2.z;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.y + fb * extents.z; \
    if (min > rad || max < -rad)         \
        return FALSE;

#define AXISTEST_X2(a, b, fa, fb)        \
    min = a * v0.y - b * v0.z;           \
    max = a * v1.y - b * v1.z;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.y + fb * extents.z; \
    if (min > rad || max < -rad)         \
        return FALSE;

#define AXISTEST_Y02(a, b, fa, fb)       \
    min = b * v0.z - a * v0.x;           \
    max = b * v2.z - a * v2.x;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.x + fb * extents.z; \
    if (min > rad || max < -rad)         \
        return FALSE;

#define AXISTEST_Y1(a, b, fa, fb)        \
    min = b * v0.z - a * v0.x;           \
    max = b * v1.z - a * v1.x;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.x + fb * extents.z; \
    if (min > rad || max < -rad)         \
        return FALSE;

#define AXISTEST_Z12(a, b, fa, fb)       \
    min = a * v1.x - b * v1.y;           \
    max = a * v2.x - b * v2.y;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.x + fb * extents.y; \
    if (min > rad || max < -rad)         \
        return FALSE;

#define AXISTEST_Z0(a, b, fa, fb)        \
    min = a * v0.x - b * v0.y;           \
    max = a * v1.x - b * v1.y;           \
    if (min > max) {                     \
        const f32 tmp = max;             \
        max = min;                       \
        min = tmp;                       \
    }                                    \
    rad = fa * extents.x + fb * extents.y; \
    if (min > rad || max < -rad)         \
        return FALSE;

// The box against the plane through the origin with this normal at distance d.
inline BOOL planeBoxOverlap(const Point& normal, const f32 d, const Point& maxbox)
{
    Point vmin, vmax;
    for (udword q = 0; q <= 2; q++) {
        if (normal[q] > 0.0f) {
            (&vmin.x)[q] = -maxbox[q];
            (&vmax.x)[q] = maxbox[q];
        } else {
            (&vmin.x)[q] = maxbox[q];
            (&vmax.x)[q] = -maxbox[q];
        }
    }
    if ((normal | vmin) + d > 0.0f) {
        return FALSE;
    }
    if ((normal | vmax) + d >= 0.0f) {
        return TRUE;
    }
    return FALSE;
}

#endif
