// An id pool of the scene: the next new id and a list of freed ids. Its destructor is inline (NxArray's: the
// elements not destroyed, the block freed through the allocator).
#ifndef PHYSX_NPIDPOOL_H
#define PHYSX_NPIDPOOL_H

#include "physx/px_types.h"
#include "physx/NxArray.h"

class NpIdPool {
public:
    NpIdPool()
        : mNextId(0)
    {
    }
  u32 mNextId;    // zeroed
  NxArray<u32> mFreeIds;    // freed ids, reused first
};

#endif
