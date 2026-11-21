#ifndef GAME_CSIZECLASSPOOL_H
#define GAME_CSIZECLASSPOOL_H

#include "game/gtypes.h"
#include "game/cPoolNode.h"

class cPoolVisitor;
struct cMemTag;

// A pointer that starts out null (the ring pointers of the pool's buckets).
struct sPoolSlot {
    sPoolSlot();
    void* mpElement;
};

// A pool node that starts out empty.
struct sPoolBucketNode : public sPoolNode {
    sPoolBucketNode();
};

// Allocator of pooled objects in 64 rings of 64-byte size classes, each block a sPoolNode followed by the element
// (like the grow pool lists, which have a single ring). gEffectPool is one; the level loader resets them.
// An element's node holds its pool.
class cSizeClassPool {
public:
    cSizeClassPool(cMemTag*, u32);
    virtual void* alloc(int size);                        // size class (size + 0x10) / 64
    virtual void free(void* block);
    virtual void forEach(cPoolVisitor*);                // acceptVisitor of every used element
    virtual u32 getUsed();
    virtual u32 getFree();
    virtual void deleteAll();
    virtual u32 getElementSize();
    virtual void push(void*);
    virtual void remove(void*);
    virtual void swapAdjacent(void*, void*);

    void reset();                                       // every ring empty again, the counts 0
    void resetBucket(int);

  sPoolSlot mpBegin[64];                  // per size class: first used element (mpEnd[i] when the class has none)
  sPoolSlot mpEnd[64];                    // &mUsed[i] + 1 (the element after the used sentinel)
  sPoolBucketNode mUsed[64];              // sentinel of the used ring
  sPoolBucketNode mFree[64];              // sentinel of the free ring
    cMemTag* mpTag;                         // the heap the blocks come from
    u32 mPoolId;                            // heapAllocWithHeader's pool argument: 0 for gEffectPool, 1 for the others
    u32 mTotal;                             // blocks ever made
    u32 mCount;                             // blocks in use
};
extern cSizeClassPool gEffectPool;

#endif
