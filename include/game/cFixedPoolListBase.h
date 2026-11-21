// Interface and data of the fixed pool lists (cPoolListRegistry and cPageManager): a list over a fixed set of
// nodes made up front; alloc() fails when the free ring is empty.
#ifndef GAME_CFIXEDPOOLLISTBASE_H
#define GAME_CFIXEDPOOLLISTBASE_H

#include "game/cPoolVisitor.h"
#include "game/cPoolList.h"

class cFixedPoolListBase {
public:
    virtual void* alloc(int size) = 0;                  // 0: null when no node is free; the size is the caller's (cPageManager passes it)
    virtual void free(void* element) = 0;
    virtual void forEach(cPoolVisitor* visitor) = 0;    // of every element
    virtual u32 getUsed() = 0;
    virtual u32 getFree() = 0;
    virtual void deleteAll() = 0;
    virtual u32 getElementSize() = 0;
    virtual void push(void* element) = 0;               // front of the used ring
    virtual void remove(void* element) = 0;
    virtual void swapAdjacent(void* first, void* second) = 0;
    virtual ~cFixedPoolListBase() {}
    virtual u32 getAlignment() = 0;

    bool isEmpty() const { return mRing.isEmpty(); }

    // A list starts empty and makes its nodes later (create(); for the lists of cPoolListRegistry).
    void clear() {
        mRing.mpBegin = 0;
        mRing.mpEnd = 0;
        mRing.mUsed.mpNext = 0;
        mRing.mUsed.mpPrev = 0;
        mRing.mUsed.mpOwner = 0;
        mRing.mUsed.mSize = 0;
        mRing.mFree.mpNext = 0;
        mRing.mFree.mpPrev = 0;
        mRing.mFree.mpOwner = 0;
        mRing.mFree.mSize = 0;
        mpNodes = 0;
        mTotal = 0;
        mCount = 0;
    }
    void create(int count, u32 size);

  sPoolRing mRing;
  sPoolNode* mpNodes;          // the block of nodes; the destructor calls deleteAll() when set
  u32 mElementSize;
  u32 mAlignment;
  u32 mTotal;                  // nodes in the pool
  u32 mCount;                  // nodes in the used ring
};

// the elements: cPoolItem::operator delete calls free() (cPoolItemDelete.h), so the item header follows the class
#include "game/cPoolItem.h"

#endif
