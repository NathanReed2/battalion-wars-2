// NxCCDSkeleton: the CCD skeleton interface: a use count and the core object handed to the core shape.
#ifndef PHYSX_NXCCDSKELETON_H
#define PHYSX_NXCCDSKELETON_H

#include "physx/px_types.h"

// Also the object of a shape descriptor: the actor copies its core object into the core shape and counts the
// shape.
struct NxCCDSkeleton {
    virtual void save() = 0;
    virtual void getDataSize() = 0;
    virtual NxCCDSkeleton* getNxCCDSkeleton() = 0; // gives back the interface whose count drops

  u32 mUseCount;
  u32 mCore;
};

#endif
