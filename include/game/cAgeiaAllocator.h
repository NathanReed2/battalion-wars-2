// The physics engine's memory allocator (an NxUserAllocator): every function forwards
// to the engine heap. The one object is gAgeiaAllocator, built
// by the unit's static initialiser.
#ifndef GAME_CAGEIAALLOCATOR_H
#define GAME_CAGEIAALLOCATOR_H

#include "game/gtypes.h"
#include "physx/NxUserAllocator.h"

class cAgeiaAllocator : public NxUserAllocator {
public:
    cAgeiaAllocator();                                                            // inline, cAgeiaEngine.cpp
    virtual void* mallocDEBUG(u32 size, const char* file, int line, int a, int b);
    virtual void* mallocDEBUG(u32 size, const char* file, int line);
    virtual void* malloc(u32 size);
    virtual void* malloc(u32 size, int type);                                     // forwards to the other malloc
    virtual void* realloc(void* memory, u32 newSize);
    virtual void free(void* memory);
};

extern cAgeiaAllocator gAgeiaAllocator;

#endif
