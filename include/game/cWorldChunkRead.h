// One of the 16 records at the end of the world's water block.
#ifndef GAME_CWORLDCHUNKREAD_H
#define GAME_CWORLDCHUNKREAD_H

#include "game/gtypes.h"

class cStreamingBufferAllocation;

// a cell of the world's 64 x 64 grid, as cWorld::linkCell takes it
union sCellCoord {
    struct {
  u8 x;
  u8 z;
    };
    u16 mPacked;
};

struct cWorldChunkRead {
    cWorldChunkRead();
    ~cWorldChunkRead();

  f32 mCornerX;                      // the (x, z) corner of the record in world units: 64 per step, from -2048
  f32 mCornerZ;
  cStreamingBufferAllocation* mpRequest;   // the read of the record's data (queueFileRead), 0 when none
  sCellCoord mCell;                // the first cell of the read
  u8 mCount;                       // cells read, in a row or a column from mCell
  u8 mColumn;                      // 1: the cells run along z (the 'KNHC' copy), 0: along x
  u8 mDoneCount;                       // counter
  u8 mHasTable : 1;                // the data is already in the table (no read)
  u8 mInUse : 1;                   // set by the set-up, cleared by the release
  u8 mRetryCount : 6;
  u8 pad_12[2];
  void* mpChunks[24];
};

#endif
