// A member object of PxPrunable: a virtual destructor and a constructor. Size 0x14.
#ifndef PHYSX_PXOCTREEOBJECT_H
#define PHYSX_PXOCTREEOBJECT_H

#include "physx/px_types.h"

class PxOctreeObject {
public:
    virtual ~PxOctreeObject();

  u32 mpOwner;
  u32 mpNext;
  u32 mpPrev;
  u32 mCellIndex;
};

#endif
