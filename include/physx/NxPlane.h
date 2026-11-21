// NxPlane: a normal and a distance.
#ifndef PHYSX_NXPLANE_H
#define PHYSX_NXPLANE_H

#include "physx/NxVec3.h"

class NxPlane {
public:
  NxVec3 normal;
    f32 distance;  // normal . p + distance == 0 on the plane
};

#endif
