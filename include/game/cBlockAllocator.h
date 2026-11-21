// First-fit allocator over one address range: a list of blocks (from a named freelist) splits the
// range into used and free parts. Users: sAdpcmVoice's object,
// the globals sAramHeap and gSampleAramHeap.
#ifndef GAME_CBLOCKALLOCATOR_H
#define GAME_CBLOCKALLOCATOR_H

#include "game/gtypes.h"

class cFreelist;

struct sAllocBlock {
  sAllocBlock* mpNext;
  u32 mAddress;
  u32 mSize;
  u32 mFlags;                 // bit 0: in use
};

class cBlockAllocator {
public:
    cBlockAllocator() : mpHead(0), mpBlocks(0) {}   // inline: the static initialisers clear the two words (mUsed is left alone)
    bool init(u32 blockCount, u32 start, u32 end, int heap, const char* name);
    bool setRange(u32 start, u32 end);
    void destroy();
    u32 allocate(u32 size);                                                      // -1 when nothing fits
    void freeAll();
    u32 getUsed() const;
    ~cBlockAllocator() {}                                                        // empty and inline
    static void operator delete(void*) {}                                        // empty

  sAllocBlock* mpHead;
  cFreelist* mpBlocks;
  u32 mUsed;                  // bytes handed out
};

#endif
