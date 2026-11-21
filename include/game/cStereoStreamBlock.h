// One block of a two-voice stream: the two file reads that fill its halves and what the voices
// are told once both are in. The element of the pool list cStereoStreamBlockList; the player keeps the used ones as a chain.
#ifndef GAME_CSTEREOSTREAMBLOCK_H
#define GAME_CSTEREOSTREAMBLOCK_H

#include "game/cPoolItem.h"
#include "game/cFixedPoolListBase.h"

class cStreamingBufferAllocation;
class cStreamReadRange;
class cStereoAdpcmStream;

class cStereoStreamBlock;

// What the file thread's callback gets: the block and the voice pair it belongs to.
struct sStreamBlockCall {
  cStereoStreamBlock* mBlock;
  cStereoAdpcmStream* mOwner;
};

class cStereoStreamBlock : public cPoolItem {
public:
    virtual ~cStereoStreamBlock();
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cStreamingBufferAllocation* mRequest[2];  // the reads of the left and the right voice
  u8 mStarted;                         // both reads were in and the voices got their data
  volatile u8 mBusy;                   // the copy to ARAM is going on (stereoStreamWaitBlock polls it, the copy callback
                                                    // clears it)
  u8* mData[2];                        // where the bytes are
  u32 mField18;
  u32 mField1C;
  u32 mSize;
  cStreamReadRange* mRange[2];             // the raw ranges, when a read could not be queued
  sStreamBlockCall mCall;
  u8 mField34;
  cStereoStreamBlock* mNext;
};

#endif
