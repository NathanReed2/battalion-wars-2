// The read-ahead buffer of a game file: four blocks of 0x8000 bytes and the state of the read in flight.
// A pool ("GCN File buffers") hands them out.
#ifndef GAME_CGAMEFILEBUFFER_H
#define GAME_CGAMEFILEBUFFER_H

#include "game/gtypes.h"

class cAsyncFile;

class cGameFileBuffer {
public:
    enum {
        BLOCK_COUNT = 4,
        BLOCK_SIZE = 0x8000,
    };

  u8 mData[BLOCK_COUNT * BLOCK_SIZE];
  volatile s32 mBlock[BLOCK_COUNT];  // file block held by each slot, -1 while empty (the DVD callback sets it)
  volatile s32 mLoadSlot;   // first slot of the read in flight, -1 when none
  u32 mLoadCount;           // slots of that read
  int mReadSlot;            // slot the reader is in
  u32 mReadOffset;          // bytes the reader has used in that slot
  u32 mLoadPos;             // file offset of the next read
  u32 mLoadEnd;             // file offset where the read in flight ends
  u32 mFileSize;
  u8 mPaused;               // set while the owner cancels or restarts the loading
  u8 mAtEnd;                // the read reaches the end of the file

    void startLoad(cAsyncFile*, int);   // stream, first slot
    void readAhead(cAsyncFile*, int);   // stream, first slot
    bool peek(cAsyncFile*, u32&);       // stream, bytes available
    void releaseBlocks(cAsyncFile*);    // stream

    void init() {
        mLoadSlot = -1;
        mReadSlot = 0;
        mLoadCount = 0;
        mReadOffset = 0;
        mLoadPos = 0;
        mLoadEnd = 0;
        mPaused = 0;
        mBlock[0] = -1;
        mBlock[1] = -1;
        mBlock[2] = -1;
        mBlock[3] = -1;
        mAtEnd = 0;
        mFileSize = 0;
    }
};

#endif
