// One piece of the streaming buffer handed to a read, and the request that fills it. The pool
// "StreamingBufferAllocations" holds them; the file thread services the ones
// that are queued. They sit in two doubly linked lists between a head and a tail node (the outer links stay 0):
// by buffer address and by request, newest first.
#ifndef GAME_CSTREAMINGBUFFERALLOCATION_H
#define GAME_CSTREAMINGBUFFERALLOCATION_H

#include "game/gtypes.h"
#include "game/cGameFile.h"

class cStreamingBufferAllocation {
public:
    enum eKind {
        KIND_FILE = 0,  // ranged read of a game file's stream
        KIND_RAW = 1,   // read of an opaque source
    };

  void* mSource;                           // KIND_RAW: what reads
  u32 mRawSize;                            // KIND_RAW: bytes to read
  cAsyncFile* mFile;                       // KIND_FILE: the file's stream
  u32 mFirstWord;                          // KIND_FILE: offset / 4
  u32 mWordCount;                          // KIND_FILE: words from there
  int mKind;
  void* mData;                             // where the caller finds the bytes (mBuffer, + offset & 3 for KIND_FILE)
  volatile u8 mFinished;                    // volatile: the file thread sets it
  u8 mSucceeded;
  u8 mQueued;                              // waiting for or in the file thread
  cStreamingBufferAllocation* mNext;       // by buffer address
  cStreamingBufferAllocation* mPrev;
  cStreamingBufferAllocation* mQueueNext;  // by request, newest first
  cStreamingBufferAllocation* mQueuePrev;
  u8* mBuffer;                             // start in the streaming buffer
  u32 mSize;                               // bytes reserved there, a multiple of 0x40
};

#endif
