// The memory arenas (MEM1 and MEM2): each holds a stack of up to five heaps (slots) and a range that hands out marks
// from one end (flag 1: from the top down). A mark is written into the range's own memory in front of its block.
#ifndef GAME_SHEAPARENA_H
#define GAME_SHEAPARENA_H

#include "game/gtypes.h"

// One heap of the stack: id -1 while unused
struct sHeapSlot {
    sHeapSlot() {
        mId = -1;
        mBase = 0;
        mTop = 0;
    }
    ~sHeapSlot() {}

  int mId;
  int mBase;                    // where the heap began
  int mTop;                     // its end; moved up for alignment
};

// What is written in front of a block: the marks form a stack
struct sHeapMark {
  sHeapMark* mpNext;
  int mId;
  int mStart;                   // the block
  int mEnd;
};

struct sHeapRange {
    void clear();                           // zeroes the six words
    void set(int start, int end, u32 flags, u32 align);
    int alignedSize(int bytes) const;                                   // bytes rounded up to the alignment, plus the alignment
    int getFree() const;                                                // -1 when unlimited
    bool isFree(int id) const;                                          // no mark has that id
    sHeapMark* push(int id, int size);                                  // a new mark, 0 when it does not fit
    bool pop(int id);                                                   // removes the first mark when it has that id

  sHeapMark* mpMarks;
  u32 mFlags;                  // bit 0: grows down; bit 1: unlimited; bit 31: set up
  int mStart;
  int mEnd;
  int mCursor;
  u32 mAlign;
};

struct sHeapArena {
    sHeapArena() {                          // constructs the slots, then clears the range
        mRange.clear();
    }
    ~sHeapArena() {}

  sHeapSlot mSlots[5];
  sHeapRange mRange;
};

extern sHeapArena gHeapArenas[2];

extern "C" {
u32 heapGetBytesLeft(u32);                                  // mask: 2 MEM1, 4 MEM2
u32 heapGetFirstArenaIndex(u32);
u32 heapAlignTop(u32 alignment, int heapId, int mask);
void* heapAlloc(u32 size, int heap, int kind);
int heapPushSlot(int);
int heapPopSlot(int);
int heapSetUpArenas();                                      // returns 1
int heapShutDown();
int heapSetUpArena(int index, u32 start, u32 size);
void arenaPopBlock(u32 key, u32);
void heapReportFailure();
void heapReleaseNoop(void*, u32, int, int);
void* arenaPushBlock(u32 key, u32 size, u32);
void* mem2ArenaTake(u32 size);
}

extern u8 gPlatformInitDone;

#endif
