// One cell of the world's 64 x 64 terrain grid.
#ifndef GAME_CWORLDCELL_H
#define GAME_CWORLDCELL_H

#include "game/gtypes.h"

struct cWorldCell {
    cWorldCell();                             // bytes 0..0x1F = 0xFF, pointer and flag cleared
    ~cWorldCell();
    static void operator delete(void*);         // empty: the destructor has no delete path
    bool ensureData();                          // makes the chunk when there is none
    void release();                             // deletes the chunk

  u8 mBezierDecalHeads[0x20];
  void* mpData;                    // loaded cell data
  u8 mbReadQueued;
  u8 pad_25[3];
};

#endif
