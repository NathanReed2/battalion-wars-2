// The nodes of the path search (cPathSearch) and the lists over them. The links of a node are indices into the
// pool, 0xFFFF for none.
#ifndef GAME_CPATHSEARCHNODE_H
#define GAME_CPATHSEARCHNODE_H

#include "game/gtypes.h"
#include "game/cMemTag.h"
#include "game/sPathKey.h"

extern cMemTag gLevelTag;

// the empty key (kind 0, id -1), and whether two keys are the same
inline void emptyKey(sPathKey& key) {
    key.mType = 0;
    key.mId = -1;
}

inline bool sameKey(const sPathKey& a, const sPathKey& b) {
    return a.mType == b.mType && a.mId == b.mId;
}

// A node of the open list.
class cPathSearchNode {
public:
    cPathSearchNode();
    ~cPathSearchNode();

    // the state of a node that is given back (as the constructor)
    void reset() {
        mParentIndex = 0xFFFF;
        mPrev = 0xFFFF;
        mNext = 0xFFFF;
        emptyKey(mKey);
        mCost = 3.402823466e+38f;
        mHeuristic = 3.402823466e+38f;
    }

  u16 mParentIndex;                      // the node it was reached from (pathSearchEnd follows it)
  u16 mNext;
  u16 mPrev;
  sPathKey mKey;
  f32 mCost;
  f32 mHeuristic;
};

// The nodes of the open lists: an array of nodes; the links of a node are indices into it.
struct sPathSearchNodePool {
    sPathSearchNodePool(u16 count) {
        mCount = count;
        mpNodes = new (gLevelTag, 1) cPathSearchNode[count];
    }
    ~sPathSearchNodePool() {
        delete[] mpNodes;
        mCount = 0;
    }

  cPathSearchNode* mpNodes;
  u16 mCount;

    cPathSearchNode* at(u16 index) const {
        return index == 0xFFFF ? 0 : mpNodes + index;
    }

    int indexOf(const cPathSearchNode* node) const {
        return node == 0 ? 0xFFFF : node - mpNodes;
    }
};

// A doubly linked list over a pool, by index (front and back as pointers).
struct sPathSearchList {
    sPathSearchList(sPathSearchNodePool* pool) : mpPool(pool), mpFront(0), mpBack(0) {}
    ~sPathSearchList() {
        mpFront = 0;
        mpBack = 0;
    }

  sPathSearchNodePool* mpPool;
  cPathSearchNode* mpFront;
  cPathSearchNode* mpBack;

    // puts a node in front
    void pushFront(cPathSearchNode* node) {
        if (mpFront) {
            cPathSearchNode* front = mpFront;
            sPathSearchNodePool* pool = mpPool;
            const u16 prevIndex = front->mPrev;
            cPathSearchNode* prev = pool->at(prevIndex);
            u16 index = pool->indexOf(node);
            if (prev) {
                prev->mNext = index;
                node->mPrev = front->mPrev;
            }
            front->mPrev = index;
            node->mNext = pool->indexOf(front);
            mpFront = node;
        } else {
            mpFront = node;
            mpBack = node;
        }
    }

    // puts a node behind the back
    void pushBack(cPathSearchNode* node) {
        sPathSearchNodePool* pool = mpPool;
        cPathSearchNode* back = mpBack;
        if (back) {
            cPathSearchNode* next = pool->at(back->mNext);
            u16 index = pool->indexOf(node);
            if (next) {
                next->mPrev = index;
                node->mNext = back->mNext;
            }
            back->mNext = index;
            node->mPrev = pool->indexOf(back);
        }
        mpBack = node;
    }

    // links a node in before another one (the list's front is the caller's)
    void insertBefore(cPathSearchNode* at, cPathSearchNode* node) {
        sPathSearchNodePool* pool = mpPool;
        cPathSearchNode* prev = pool->at(at->mPrev);
        u16 index = pool->indexOf(node);
        if (prev) {
            prev->mNext = index;
            node->mPrev = at->mPrev;
        }
        at->mPrev = index;
        node->mNext = pool->indexOf(at);
    }

    // puts a node before the first one that costs at least as much (cost + estimate), else at the back
    void insertSorted(cPathSearchNode* node) {
        cPathSearchNode* at = mpFront;
        if (at == 0) {
            pushFront(node);
            return;
        }
        for (; at; at = mpPool->at(at->mNext)) {
            f32 atTotal = at->mCost + at->mHeuristic;
            if (node->mCost + node->mHeuristic <= atTotal) {
                insertBefore(at, node);
                if (at == mpFront) {
                    mpFront = node;
                }
                return;
            }
        }
        pushBack(node);
    }

    // takes a node out of the list
    void remove(cPathSearchNode* node) {
        if (node == mpFront) {
            mpFront = mpPool->at(node->mNext);
        }
        if (node == mpBack) {
            mpBack = mpPool->at(node->mPrev);
        }
        sPathSearchNodePool* pool = mpPool;
        if (node->mPrev != 0xFFFF) {
            pool->at(node->mPrev)->mNext = node->mNext;
        }
        if (node->mNext != 0xFFFF) {
            pool->at(node->mNext)->mPrev = node->mPrev;
        }
    }

    // the node with the key (null for the empty key)
    cPathSearchNode* find(const sPathKey* key) const {
        if (key->mType == 0) {
            return 0;
        }
        for (cPathSearchNode* node = mpFront; node; node = mpPool->at(node->mNext)) {
            if (sameKey(node->mKey, *key)) {
                return node;
            }
        }
        return 0;
    }

    // every node of the pool is free
    void fillFromPool() {
        mpBack = 0;
        mpFront = 0;
        const u16 count = mpPool->mCount;
        for (u16 i = 0; i < count; i++) {
            cPathSearchNode* node = mpPool->at(i);
            node->reset();
            pushFront(node);
        }
    }

    // gives every node to another list
    void drainInto(sPathSearchList* to) {
        cPathSearchNode* node = mpFront;
        while (node) {
            u16 nextIndex = node->mNext;
            cPathSearchNode* next = mpPool->at(nextIndex);
            node->reset();
            to->pushFront(node);
            node = next;
        }
        mpBack = 0;
        mpFront = 0;
    }
};

// 500 lists, a node goes to the one of its key's hash (the closed nodes)
struct sPathSearchHashTable {
    sPathSearchHashTable(u32 count, sPathSearchNodePool* pool) {
        mCount = count;
        mpLists = new (gLevelTag, 1) sPathSearchList*[count];
        for (u32 i = 0; i < mCount; i++) {
            mpLists[i] = new (gLevelTag, 1) sPathSearchList(pool);
        }
    }
    ~sPathSearchHashTable() {
        for (u32 i = 0; i < mCount; i++) {
            delete mpLists[i];
        }
        delete[] mpLists;
    }

  sPathSearchList** mpLists;
  u32 mCount;

    sPathSearchList* listOf(u32 hash) const {
        return mpLists[(u16)hash % mCount];
    }
};

#endif
