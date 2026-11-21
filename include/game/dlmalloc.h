// The functions of dlmalloc.cpp that other files call.
#ifndef GAME_DLMALLOC_H
#define GAME_DLMALLOC_H

#include "game/gtypes.h"

extern "C" {
void dlFree(void* memory);
u32 dlMallocUsableSize(void* memory);
void* dlMalloc(u32 bytes);
void* dlMemalign(u32 alignment, u32 bytes);
void* dlRealloc(void* oldMemory, u32 bytes);
}

#endif
