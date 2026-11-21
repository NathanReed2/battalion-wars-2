// NxUserAllocatorDefault: the default allocator (object gPxDefaultAllocator), used when the SDK is given no
// allocator. The debug pair returns 0, the others forward to the C library.
#ifndef PHYSX_NXUSERALLOCATORDEFAULT_H
#define PHYSX_NXUSERALLOCATORDEFAULT_H

#include "physx/NxUserAllocator.h"
#include "physx/px_libc.h"

class NxUserAllocatorDefault : public NxUserAllocator {
public:
    virtual void* malloc(u32 bytes, int) { return ::malloc(bytes); }
    virtual void* malloc(u32 bytes) { return ::malloc(bytes); }
    virtual void* mallocDEBUG(u32, const char*, int, int, int) { return 0; }
    virtual void* mallocDEBUG(u32, const char*, int) { return 0; }
    virtual void* realloc(void* block, u32 bytes) { return ::realloc(block, bytes); }
    virtual void free(void* block) { ::free(block); }
};

extern NxUserAllocatorDefault gPxDefaultAllocator;

#endif
