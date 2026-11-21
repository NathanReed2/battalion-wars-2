// One piece of the skinning buffer (cSkinningBuffer) handed out for a mesh's skinned vertices, from the
// freelist "Skinning Allocations".
#ifndef GAME_CSKINNINGALLOCATION_H
#define GAME_CSKINNINGALLOCATION_H

#include "game/gtypes.h"

class cFreelist;

class cSkinningAllocation {
public:
    cSkinningAllocation()
        : mpNext(0), mStart(0), mEnd(0), mSize(0), mpData(0), mToken(0), mFlags(0) {}

    static void* operator new(u32 size);                // an element of sPool
    static void operator delete(void* allocation);      // gives it back
    static void createPool(u32 count);
    static void destroyPool();

  cSkinningAllocation* mpNext;             // list link
  u32 mStart;                              // where it starts in the buffer
  u32 mEnd;                                // the buffer's read position once it is released
  u32 mSize;                               // bytes taken, with the tail skipped at a wrap
  u8* mpData;                              // mStart bytes into the buffer
  u16 mToken;                              // draw-sync token that tells the GPU is done with it
  u16 mFlags;                              // only cleared

    static cFreelist* sPool;
};

#endif
