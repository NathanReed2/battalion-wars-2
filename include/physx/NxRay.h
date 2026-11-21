// NxRay: an origin and a direction. A point's squared distance to it uses the parameter
// (point - origin) . direction, clamped at 0 only.
#ifndef PHYSX_NXRAY_H
#define PHYSX_NXRAY_H

#include "physx/NxVec3.h"

class NxRay {
public:
    NxRay() {}
    NxRay(const NxVec3& _origin, const NxVec3& _direction)
        : origin(_origin), direction(_direction)
    {
    }
    ~NxRay() {}

  NxVec3 origin;
  NxVec3 direction;
};

#endif
