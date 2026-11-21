// NxSegment: two end points (the SDK's NxSegment).
#ifndef PHYSX_NXSEGMENT_H
#define PHYSX_NXSEGMENT_H

#include "physx/NxVec3.h"

class NxSegment {
public:
    // the SDK's
    NxSegment() {}
    NxSegment(const NxVec3& p0, const NxVec3& p1)
        : start(p0), end(p1)
    {
    }
    ~NxSegment() {}
    // the SDK's computeDirection(): end - start by value (inline, defined in NxVecOps.h)
    inline NxVec3 computeDirection() const;

  NxVec3 start;
  NxVec3 end;
};

#endif
