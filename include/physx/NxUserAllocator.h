// NxUserAllocator: the allocator interface. The SDK allocates through malloc(size, type) and frees through
// free, both through gPxAllocator. The two debug mallocs are never called by the SDK.
#ifndef PHYSX_NXUSERALLOCATOR_H
#define PHYSX_NXUSERALLOCATOR_H

#include "physx/px_types.h"

class NxUserAllocator {
public:
    virtual void* mallocDEBUG(u32, const char*, int) = 0;           // size, then two unused parameters
    virtual void* mallocDEBUG(u32, const char*, int, int, int) = 0; // size, four unused parameters
    virtual void* malloc(u32) = 0;
    virtual void* malloc(u32, int) = 0;                                     // size, type number
    virtual void* realloc(void*, u32) = 0;
    virtual void free(void*) = 0;
    virtual void checkDEBUG() {}
};

// The allocator the island uses: set by the foundation function (its argument, or gPxDefaultAllocator).
extern NxUserAllocator* gPxAllocator;

#endif
