// One block of a one-voice stream: the element of the pool list cMonoStreamBlockList; the stream keeps the used ones
// as a chain.
#ifndef GAME_CMONOSTREAMBLOCK_H
#define GAME_CMONOSTREAMBLOCK_H

#include "game/cPoolItem.h"
#include "game/cFixedPoolListBase.h"

class cStreamingBufferAllocation;
class cStreamReadRange;
class cMonoAdpcmStream;

class cMonoStreamBlock;

struct sStreamBlockCall1 {
  cMonoStreamBlock* mBlock;
  cMonoAdpcmStream* mOwner;
};

class cMonoStreamBlock : public cPoolItem {
public:
    virtual ~cMonoStreamBlock() {}
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cStreamingBufferAllocation* mRequest;
  u8 mStarted;
  u8 mBusy;
  u8* mData;
  u32 mField10;
  u32 mSize;
  cStreamReadRange* mRange;
  sStreamBlockCall1 mCall;
  u8 mField24;                            // the last argument of monoStreamQueueBlock: the block starts the second file
  u8 pad_25[3];
  cMonoStreamBlock* mNext;
};

#endif
