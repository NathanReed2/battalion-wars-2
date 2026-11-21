// NxBounds3: an axis-aligned box as two corners, min and max.
#ifndef PHYSX_NXBOUNDS3_H
#define PHYSX_NXBOUNDS3_H

#include "physx/NxVec3.h"

class NxMat33;

class NxBounds3 {
public:
    NxBounds3() { setEmpty(); }
    ~NxBounds3() {}
    void setEmpty()
    {
        min.x = 3.402823466e+38f;
        min.y = 3.402823466e+38f;
        min.z = 3.402823466e+38f;
        max.x = NX_MIN_REAL;
        max.y = NX_MIN_REAL;
        max.z = NX_MIN_REAL;
    }

    // The SDK's inlines
    void getCenter(NxVec3& center) const;
    void getExtents(NxVec3& extents) const;
    void setCenterExtents(const NxVec3& center, const NxVec3& extents);
    // the SDK's NxBounds3::set
    void set(f32 minx, f32 miny, f32 minz, f32 maxx, f32 maxy, f32 maxz)
    {
        min.x = minx;
        min.y = miny;
        min.z = minz;
        max.x = maxx;
        max.y = maxy;
        max.z = maxz;
    }
    void transform(const NxMat33& orientation, const NxVec3& translation);
    void boundsOfOBB(const NxMat33& orientation, const NxVec3& translation, const NxVec3& halfDims); // PhysicsCoreShared.h

  NxVec3 min;
  NxVec3 max;
};

#endif
