// The functions of physicsAllocator.cpp that other files call.
#ifndef GAME_PHYSICSALLOCATOR_H
#define GAME_PHYSICSALLOCATOR_H

#include "game/gtypes.h"

extern "C" {
void physicsFree(void* block, int);
void* physicsAllocDebug(u32 size, const char*, int, int, int);
void* physicsRealloc(void* oldBlock, u32, u32 newSize);
void* physicsAlloc(u32 size);
}

#endif
