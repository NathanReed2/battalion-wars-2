// The SDK's NxVec3 / NxMat33 / NxBox to ICE conversions (NXToICE): the overlap queries and the box-capsule
// contacts build their OBBs with them.
#ifndef PHYSX_NXTOICE_H
#define PHYSX_NXTOICE_H

#include "physx/IceMaths.h"
#include "physx/NxBox.h"

// The SDK's conversions to ICE (by pointer: none gives zero / the identity); NxMat33 is row major, ICE's Matrix3x3 the
// transpose
static inline void iceFromVec(IceMaths::Point& dst, const NxVec3* src)
{
    if (src) {
        dst.x = src->x;
        dst.y = src->y;
        dst.z = src->z;
    } else {
        dst.x = dst.y = dst.z = 0.0f;
    }
}

static inline void iceFromMat(IceMaths::Matrix3x3& dst, const NxMat33* src)
{
    if (src) {
        dst.m[0][0] = src->m[0][0];
        dst.m[1][0] = src->m[0][1];
        dst.m[2][0] = src->m[0][2];
        dst.m[0][1] = src->m[1][0];
        dst.m[1][1] = src->m[1][1];
        dst.m[2][1] = src->m[1][2];
        dst.m[0][2] = src->m[2][0];
        dst.m[1][2] = src->m[2][1];
        dst.m[2][2] = src->m[2][2];
    } else {
        memset(&dst, 0, sizeof(IceMaths::Matrix3x3));
        dst.m[0][0] = dst.m[1][1] = dst.m[2][2] = 1.0f;
    }
}

static inline void iceFromBox(IceMaths::OBB& dst, const NxBox* box)
{
    dst.mExtents.x = box->extents.x;
    dst.mExtents.y = box->extents.y;
    dst.mExtents.z = box->extents.z;
    iceFromVec(dst.mCenter, &box->center);
    iceFromMat(dst.mRot, &box->rotation);
}

#endif
