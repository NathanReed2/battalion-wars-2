// The implementation of the fixed pool lists for elements of type T.
#ifndef GAME_CFIXEDPOOLLIST_H
#define GAME_CFIXEDPOOLLIST_H

#include "game/cFixedPoolListBase.h"
#include "game/cPoolItem.h"

template <class T>
class cFixedPoolList : public cFixedPoolListBase {
public:
    virtual void* alloc(int size);
    virtual void free(void* element);
    virtual void push(void* element);
    virtual void remove(void* element);
    virtual u32 getUsed();
    virtual u32 getFree();
    virtual void forEach(cPoolVisitor* visitor);
    virtual void swapAdjacent(void* first, void* second);
    virtual u32 getAlignment();
    virtual u32 getElementSize();           // the node stride
};

// The members (see cGrowPoolList.h: POOL_LIST_MEMBERS_ELSEWHERE).
#ifndef POOL_LIST_MEMBERS_ELSEWHERE
template <class T>
void* cFixedPoolList<T>::alloc(int) {
    if (getFree() == 0) {
        return 0;
    }
    sPoolNode* node = mRing.mFree.mpNext;
    sPoolRing::unlink(node);
    sPoolRing::linkFront(&mRing.mUsed, node);
    void* element = node + 1;
    mRing.mpBegin = element;
    mCount++;
    return element;
}

template <class T>
void cFixedPoolList<T>::free(void* element) {
    if (element) {
        sPoolNode* node = sPoolRing::nodeOf(element);
        sPoolRing::unlink(node);
        sPoolRing::linkFront(&mRing.mFree, node);
        mCount--;
        mRing.setBegin();
    }
}

template <class T>
void cFixedPoolList<T>::push(void* element) {
    sPoolNode* node = sPoolRing::nodeOf(element);
    sPoolRing::linkFront(&mRing.mUsed, node);
    mRing.mpBegin = (T*)(cPoolItem*)element;
    mCount++;
    mTotal++;
}

template <class T>
void cFixedPoolList<T>::remove(void* element) {
    sPoolNode* node = sPoolRing::nodeOf(element);
    sPoolRing::unlink(node);
    node->mpNext = 0;
    node->mpPrev = 0;
    mRing.setBegin();
    mTotal--;
    mCount--;
}

template <class T>
u32 cFixedPoolList<T>::getUsed() {
    return mCount;
}

template <class T>
u32 cFixedPoolList<T>::getFree() {
    return mTotal - mCount;
}

template <class T>
void cFixedPoolList<T>::forEach(cPoolVisitor* visitor) {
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
void cFixedPoolList<T>::swapAdjacent(void* first, void* second) {
    if ((cPoolItem*)(T*)mRing.mpBegin == first) {
        mRing.mpBegin = (T*)(cPoolItem*)second;
    } else if ((cPoolItem*)(T*)mRing.mpEnd == second) {
        mRing.mpEnd = (T*)(cPoolItem*)first;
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

template <class T>
u32 cFixedPoolList<T>::getAlignment() {
    return mAlignment;
}
#endif

template <class T>
u32 cFixedPoolList<T>::getElementSize() {
    return mElementSize;
}

#endif
