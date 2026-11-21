// A pool list that takes new elements from a heap when its free ring is empty (15 instances in cPoolListRegistry). The
// elements are polymorphic: they accept a visitor, have a hook and return the sort key.
#ifndef GAME_CGROWPOOLLIST_H
#define GAME_CGROWPOOLLIST_H

#include "game/cGrowPoolListBase.h"
#include "game/cListHead.h"
#include "game/cPoolItem.h"
#include "game/sAllocHeader.h"

// cGame.cpp (CGROWPOOLLIST_INLINE_USE) has push / remove / getUsed inline.
#ifdef CGROWPOOLLIST_INLINE_USE
#define CGROWPOOLLIST_USE_INLINE inline
#else
#define CGROWPOOLLIST_USE_INLINE
#endif

// The implementation for elements of type T.
template <class T>
class cGrowPoolList : public cGrowPoolListBase {
public:
    cGrowPoolList() {}                      // the level's lists specialise it (cLevelDescription.h)
    cGrowPoolList(cMemTag* tag);
    virtual void push(void* element);
    virtual void remove(void* element);
    virtual void* alloc(int size);
    virtual void free(void* element);
    virtual void forEach(cPoolVisitor* visitor);
    virtual void deleteAll();
    virtual u32 getUsed();
    virtual u32 getFree();
    virtual u32 getElementSize();
    virtual void swapAdjacent(void* first, void* second);
    virtual void sort();                    // the level's lists define it (cLevelLoader); the others override it

    cListHead<T>* head() { return reinterpret_cast<cListHead<T>*>(this); }
};

// An empty list with its heap tag.
template <class T>
inline cGrowPoolList<T>::cGrowPoolList(cMemTag* tag) {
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
    mTotal = 0;
    mCount = 0;
    mpTag = tag;
    mHeapId = 0;
    mRing.mFree.mpNext = &mRing.mFree;
    mRing.mFree.mpPrev = &mRing.mFree;
    mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mUsed.mpPrev = &mRing.mUsed;
    mRing.mpEnd = mRing.mpBegin = &mRing.mFree;
}

// The members. A unit that only names the lists (cPoolListRegistry) defines
// POOL_LIST_MEMBERS_ELSEWHERE and makes no copies of them (they are in cFixedPoolLists.cpp).
#ifndef POOL_LIST_MEMBERS_ELSEWHERE
template <class T>
CGROWPOOLLIST_USE_INLINE void cGrowPoolList<T>::push(void* element) {
    sPoolNode* node = sPoolRing::nodeOf(element);
    sPoolRing::linkFront(&mRing.mUsed, node);
    mRing.mpBegin = element;
    mCount++;
    mTotal++;
}

template <class T>
CGROWPOOLLIST_USE_INLINE void cGrowPoolList<T>::remove(void* element) {
    sPoolNode* node = sPoolRing::nodeOf(element);
    sPoolRing::unlink(node);
    node->mpNext = 0;
    node->mpPrev = 0;
    mRing.setBegin();
    mTotal--;
    mCount--;
}

template <class T>
void* cGrowPoolList<T>::alloc(int size) {
    int blocks = (size + 0x10) / 64;
    sPoolNode* node = mRing.mFree.mpNext;
    if (node == &mRing.mFree) {
        node = (sPoolNode*)heapAllocWithHeader(mpTag->mValue, (blocks + 1) * 64, mHeapId);
        if (node) {
            node->mpNext = 0;
            node->mpPrev = 0;
            node->mpOwner = this;
            node->mSize = size + 0x10;
        }
        mTotal++;
    } else {
        sPoolRing::unlink(node);
    }
    sPoolRing::linkFront(&mRing.mUsed, node);
    node->mSize = size + 0x10;
    void* element = node + 1;
    mRing.mpBegin = element;
    mCount++;
    return element;
}

template <class T>
void cGrowPoolList<T>::free(void* element) {
    if (element) {
        sPoolNode* node = sPoolRing::nodeOf(element);
        sPoolRing::unlink(node);
        sPoolRing::linkFront(&mRing.mFree, node);
        mCount--;
        mRing.setBegin();
    }
}

template <class T>
void cGrowPoolList<T>::forEach(cPoolVisitor* visitor) {
    T* end;
    T* it = (T*)mRing.mpBegin;
    end = (T*)mRing.mpEnd;
    if (!isEmpty()) {
        do {
            T* cur = it;
            it = (T*)(sPoolRing::nodeOf(cur)->mpNext + 1);
            cur->acceptVisitor(visitor);
        } while (it != end);
    }
}

template <class T>
void cGrowPoolList<T>::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        T* element = (T*)mRing.mpBegin;
        delete element;
    }
}

template <class T>
CGROWPOOLLIST_USE_INLINE u32 cGrowPoolList<T>::getUsed() {
    return mCount;
}

template <class T>
u32 cGrowPoolList<T>::getFree() {
    return mTotal - mCount;
}

template <class T>
u32 cGrowPoolList<T>::getElementSize() {
    return sizeof(T) + sizeof(sPoolNode);     // the node stride, as alloc() adds it
}

template <class T>
void cGrowPoolList<T>::swapAdjacent(void* first, void* second) {
    if (mRing.mpBegin == first) {
        mRing.mpBegin = second;
    } else if (mRing.mpEnd == second) {
        mRing.mpEnd = first;
    }
    sPoolNode* a = sPoolRing::nodeOf(first);
    sPoolNode* b = sPoolRing::nodeOf(second);
    a->mpPrev->mpNext = b;
    b->mpNext->mpPrev = a;
    a->mpNext = b->mpNext;
    b->mpPrev = a->mpPrev;
    a->mpPrev = b;
    b->mpNext = a;
}
#endif

#endif
