// The second default allocator: the object gDefaultAllocator, handed out when no other allocator was set.
// No constructor or destructor.
#ifndef PHYSX_PXDEFAULTALLOCATOR_H
#define PHYSX_PXDEFAULTALLOCATOR_H

#include "physx/px_types.h"

class PxDefaultAllocator {
public:
    virtual void* malloc(u32, int);   // malloc; callers pass a type number
    virtual void* realloc(void*, u32); // realloc
    virtual void free(void*);       // free
    virtual int check();             // returns 0
};

extern PxDefaultAllocator gDefaultAllocator;

#endif
