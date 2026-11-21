// Named memory pool of KNET ("KNETObjectPool", "KNETPacketPool", "KNETGuaranteedPool", "KNETGuaranteedOrderedPool" are the
// names its instances get): a cFxMemoryHeapDougLea carved out of a parent pool, plus an allocation counter.
#ifndef GAME_NET_CNETPOOL_H
#define GAME_NET_CNETPOOL_H

#include "game/gtypes.h"

class cFxMemoryHeapDougLea;
class cNetAllocator;
struct sListNode;

// Name and sizes of a heap, as getInfo fills them (0x54 bytes).
struct sHeapInfo {
  char name[0x40];
  u32 usedSize;
  u32 freeSize;
  u32 peakUsedSize;                  // the largest used size so far
  u32 mBlockCount;
  cNetAllocator* mpParent;     // the allocator the heap's memory came from
};

extern "C" {
sHeapInfo* heapInfoInit(sHeapInfo* info);                                     // sHeapInfo constructor
sHeapInfo* heapInfoDelete(sHeapInfo* info, int flag);                           // sHeapInfo destructor
void heapInfoSetUp(sHeapInfo* info, const char* name, u32 size, cNetAllocator* parent);   // name (at most 63), size, parent
void heapWalkCountBlock(void* context, u32 size);                              // countBlocks' walk callback: counts the blocks and bytes
}

// Allocator interface the pools and the heap are built on.
class cNetAllocator {
public:
    cNetAllocator();
    virtual ~cNetAllocator();
    virtual void* alloc(u32 size) = 0;
    virtual void free(void* block, u32 size) = 0;
    virtual void* realloc(void*, u32, u32) = 0;
    virtual void* allocAligned(u32, u32) = 0;                                  // size, alignment
    virtual void freeAligned(void*, u32) = 0;                                 // block, size
    virtual void* reallocAligned(void* block, int size, int newSize, u32 alignment) = 0;    // moves a block to a new size
    virtual int canWalkBlocks() = 0;                                            // whether countBlocks may walk the heap
    virtual void getInfo(sHeapInfo* info);
    virtual void dumpInfo();
    virtual void countBlocks(int value);                                     // counts the blocks through walkBlocks
    virtual void walkBlocks(void (*callback)(void*, u32), void* context) = 0;   // calls back per block

    void noteAlloc(u32 size);                                           // the used, free and peak sizes
    void noteFree(u32 size);

  u8 mbCountBlocks;
  u8 pad_05[3];
  sHeapInfo mInfo;
  int mCountTag;                  // countBlocks' value
};

// cNetPool's polymorphic base, all inline. No name or other member is known.
class cNetPoolBase {
public:
    cNetPoolBase() : mLiveBlocks(0) {}
    virtual ~cNetPoolBase() {}

  int mLiveBlocks;
};

class cNetPool : public cNetPoolBase {
public:
    cNetPool(u32 size, const char* name, cNetAllocator* parent);
    virtual ~cNetPool();
    virtual void* doAlloc(u32 size);
    virtual void doFree(void* block);
    virtual void reset();

    void* alloc(u32 size);                                              // counts the live allocations
    void free(void* block);
    sListNode* allocNode(sListNode* prev, sListNode* next, u32 payloadSize);   // a list node plus its payload

  cFxMemoryHeapDougLea* mHeap;
    cNetAllocator* mParent;
};

#endif
