// DistancePointBox.cpp: a point's squared distance to a box.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

inline void NxMat33::getColumn(int col, NxVec3& v) const
{
    v.x = m[0][col];
    v.y = m[1][col];
    v.z = m[2][col];
}

// NxMat33 * v
inline NxVec3 NxMat33::operator*(const NxVec3& v) const
{
    f32 z, y, x;
    x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return NxVec3(x, y, z);
}

// the squared distance of a point to a box (centre, extents, rotation), and the closest point in the box's
// frame
// (Magic Software's SqrDistance(point, box))
extern "C" f32 pointBoxSqrDist__FRC6NxVec3RC6NxVec3RC6NxVec3RC7NxMat33P6NxVec3(const NxVec3* point, const NxVec3* center, const NxVec3* extents, const NxMat33* rotation,
                           NxVec3* closest)
{
    NxVec3 diff = *point - *center;
    NxVec3 axis0, axis1, axis2;
    rotation->getColumn(0, axis0);
    rotation->getColumn(1, axis1);
    rotation->getColumn(2, axis2);
    NxVec3 local(diff.dot(axis0), diff.dot(axis1), diff.dot(axis2));
    f32 sqrDistance = 0.0f;
    f32 delta;
    if (local.x < -extents->x) {
        delta = local.x + extents->x;
        sqrDistance += delta * delta;
        local.x = -extents->x;
    } else if (local.x > extents->x) {
        delta = local.x - extents->x;
        sqrDistance += delta * delta;
        local.x = extents->x;
    }
    if (local.y < -extents->y) {
        delta = local.y + extents->y;
        sqrDistance += delta * delta;
        local.y = -extents->y;
    } else if (local.y > extents->y) {
        delta = local.y - extents->y;
        sqrDistance += delta * delta;
        local.y = extents->y;
    }
    if (local.z < -extents->z) {
        delta = local.z + extents->z;
        sqrDistance += delta * delta;
        local.z = -extents->z;
    } else if (local.z > extents->z) {
        delta = local.z - extents->z;
        sqrDistance += delta * delta;
        local.z = extents->z;
    }
    if (closest) {
        *closest = local;
    }
    return sqrDistance;
}
