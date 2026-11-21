// NxBox: an oriented box: a centre, half sizes and a rotation. The geometry helpers build one from a bounds
// pair and a pose, test a point against it, and convert it to and from a capsule.
#ifndef PHYSX_NXBOX_H
#define PHYSX_NXBOX_H

#include "physx/NxMat33.h"
#include "physx/NxVec3.h"

class NxBox {
public:
  NxVec3 center;
  NxVec3 extents;  // half sizes
  NxMat33 rotation;
};

#endif
