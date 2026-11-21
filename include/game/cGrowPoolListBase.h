// Interface and data of the grow pool lists: a list
// that takes new elements from a heap when its free ring is empty.
#ifndef GAME_CGROWPOOLLISTBASE_H
#define GAME_CGROWPOOLLISTBASE_H

#include "game/cMemTag.h"
#include "game/cPoolItem.h"
#include "game/cPoolList.h"

class cGrowPoolListBase {
public:
    virtual void* alloc(int size) = 0;                  // the new element
    virtual void free(void* element) = 0;
    virtual void forEach(cPoolVisitor* visitor) = 0;    // of every element
    virtual u32 getUsed() = 0;
    virtual u32 getFree() = 0;
    virtual void deleteAll() = 0;
    virtual u32 getElementSize() = 0;
    virtual void push(void* element) = 0;               // front of the used ring
    virtual void remove(void* element) = 0;
    virtual void swapAdjacent(void* first, void* second) = 0;
    virtual void sort() = 0;

    cGrowPoolListBase() {}
    // the ends zeroed
    cGrowPoolListBase(int) {
        mRing.mpEnd = mRing.mpBegin = 0;
    }

    bool isEmpty() const { return mRing.isEmpty(); }

    // operator delete of a pooled element: gives it back to the list that owns its node.
    static void giveBack(void* element) {
        ((cGrowPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  sPoolRing mRing;
  u32 mTotal;                  // nodes ever made
  u32 mCount;                  // nodes in the used ring
  cMemTag* mpTag;             // the heap the nodes come
  u32 mHeapId;
};

#endif
