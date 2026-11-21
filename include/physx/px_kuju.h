// The game's functions the physics code calls directly: the physics allocator and the matrix destructors.
#ifndef PHYSX_PX_KUJU_H
#define PHYSX_PX_KUJU_H

#include "physx/px_types.h"

extern "C" void* physicsAllocatorAlloc(u32);         // the physics allocator's alloc
extern "C" void physicsAllocatorFree(void*);        // the physics allocator's free
extern "C" void* __dt__7NxMat33Fv(void*, int);  // NxMat33's deleting destructor
extern "C" void* __dt__7NxMat34Fv(void*, int);  // NxMat34's deleting destructor

#endif
