// The heap behind malloc and free: a Doug Lea heap named "SystemMallocHeap" that the
// static initialiser sets up on a buffer of 0x8B000 bytes.
#ifndef GAME_SSYSTEMMALLOCHEAP_H
#define GAME_SSYSTEMMALLOCHEAP_H

#include "game/gtypes.h"
#include "game/net/cFxMemoryHeapDougLea.h"

struct sSystemMallocHeap {
    sSystemMallocHeap();
    ~sSystemMallocHeap() {}                     // the destructor the initialiser registers

  u32 mSize;
  void* mpBuffer;
  cFxMemoryHeapDougLea mHeap;
};

extern sSystemMallocHeap gSystemMallocHeap;

#endif
