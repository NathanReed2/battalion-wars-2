// NxCapsule: a segment (start, end) with a radius.
#ifndef PHYSX_NXCAPSULE_H
#define PHYSX_NXCAPSULE_H

#include "physx/NxVec3.h"

class NxCapsule {
public:
    // NxSegment::computeDirection(dir) (inline, defined in NxVecOps.h)
    inline void computeDirection(NxVec3& dir) const;

  NxVec3 start;
  NxVec3 end;
  f32 radius;
};

#endif
