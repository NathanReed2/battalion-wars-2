// The 0x10 bytes in front of every block that heapAllocWithHeader hands out (init fills them).
#ifndef GAME_SALLOCHEADER_H
#define GAME_SALLOCHEADER_H

#include "game/gtypes.h"

struct sAllocHeader {
    // The first word as bit fields: the size in bits 0-23 and the state flags.
  u32 mSize : 24;
    u32 mReleased : 1;          // set by heapMarkBlockReleased (operator delete), and after the frame shutdown destroyed the object
    u32 mConstructed : 1;       // set by the owners' operator new
    u32 mReserved : 6;
  sAllocHeader* mpNext;     // next block of the same heap (list in gMemoryFrames: first, last per heap)
  int mHeap;
  u32 mGuard;

    void init(u32, u32);                // size and heap, appended to the heap's list
};

extern "C" void* heapAllocWithHeader(u32 heap, u32 size, u32 pool);
extern "C" void heapMarkBlockReleased(void* object);                    // operator delete of those blocks

#endif
