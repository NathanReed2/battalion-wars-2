// Scoped allocation: takes a buffer from the scoped allocator under a fresh key and gives it back
// when it goes out of scope.
#ifndef GAME_CSCOPEDALLOCATION_H
#define GAME_CSCOPEDALLOCATION_H

#include "game/gtypes.h"
#include "game/sHeapArena.h"

extern int gScopedAllocationNextKey;     // next key

class cScopedAllocation {
public:
    explicit cScopedAllocation(u32 size) {
        mSize = size;
        mKey = gScopedAllocationNextKey++;
        mBuffer = arenaPushBlock(mKey, mSize, 10);
    }
    inline virtual ~cScopedAllocation();

  void* mBuffer;
  u32 mKey;
  u32 mSize;
};

#endif
