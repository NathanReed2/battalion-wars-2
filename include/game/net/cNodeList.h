// Doubly linked list whose nodes (prev, next, then the payload) come from a cNetPool; erased nodes go to a free list
// first and are returned to the pool by releaseFree(). The cursor is the list's iterator.
#ifndef GAME_NET_CNODELIST_H
#define GAME_NET_CNODELIST_H

#include "game/gtypes.h"
#include "game/net/placement_new.h"

class cNetPool;

struct sListNode {
    sListNode(sListNode* prevNode, sListNode* nextNode) : prev(prevNode), next(nextNode) {}
  sListNode* prev;
  sListNode* next;
  // payload
};

class cNodeList {
public:
    cNodeList(cNetPool* pool);
    ~cNodeList();
    void clear();
    int getCount() const;
    void* append(u32 payloadSize);                                      // returns the payload
    void removeHead();
    void removeTail();
    void* removeCursor();                                               // erases the cursor node, returns the next payload
    int hasCursor() const;
    void freeNodes();
    void* first() {
        mCursor = mHead;
        return mCursor ? (u8*)mCursor + 8 : 0;
    }
    void* next() {
        if (mCursor) {
            mCursor = mCursor->next;
            if (mCursor) {
                return (u8*)mCursor + 8;
            }
            return 0;
        }
        return 0;
    }
    void* last() {
        mCursor = mTail;
        return mCursor ? (u8*)mCursor + 8 : 0;
    }
    void pushFree(sListNode* node);
    sListNode* popFree(sListNode* prev, sListNode* next);
    void releaseFree();
    sListNode* newNode(sListNode* prev, sListNode* next, u32 payloadSize);

  sListNode* mHead;
  sListNode* mTail;
  sListNode* mCursor;
  sListNode* mFree;
  int mCount;
  cNetPool* mPool;
};

#endif
