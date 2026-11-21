// NxGroupsMask: a four-word group mask. Shapes keep one, and the scene's filter constants are of the same type.
#ifndef PHYSX_NXGROUPSMASK_H
#define PHYSX_NXGROUPSMASK_H

#include "physx/px_types.h"

class NxGroupsMask {
public:
  u32 bits0;
  u32 bits1;
  u32 bits2;
  u32 bits3;
};

#endif
