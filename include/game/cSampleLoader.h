// The sample loader: a block allocator over an ARAM heap and the one
// sample file that is being read into it.
#ifndef GAME_CSAMPLELOADER_H
#define GAME_CSAMPLELOADER_H

#include "game/cBlockAllocator.h"
#include "game/cMemTag.h"
#include "game/sAllocHeader.h"

extern cMemTag gResourceTag;

class cStreamingBufferAllocation;
class cSample;

// The read that is going on.
struct sSampleRead {
    sSampleRead();
    ~sSampleRead();

  u8 mActive;
  u8 mOwnsFile;                    // the file is closed when the read ends
  u8 mStarted;
  u8 mDone;
  cStreamingBufferAllocation* mRequest;
  cSample* mSample;
  void* mBuffer;
  int mFile;
};

class cSampleLoader {
public:
    cSampleLoader();
    virtual ~cSampleLoader();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gResourceTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  u32 mHeapSize;
  u32 mHeapStart;
  sSampleRead mRead;
  cBlockAllocator mAllocator;
};

#endif
