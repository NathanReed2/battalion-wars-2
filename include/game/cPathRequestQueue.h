// The owner of the movement orders and the pool its orders come from. An order waits in list A,
// becomes the current one and is kept in list B.
#ifndef GAME_CPATHREQUESTQUEUE_H
#define GAME_CPATHREQUESTQUEUE_H

#include "game/cFixedPoolList.h"
#include "game/cPathWorldQuery.h"
#include "game/sControlOrder.h"
#include "game/sAllocHeader.h"
#include "game/cMemTag.h"
#include "game/fxString.h"

struct sTileRef;
struct sVector4;

class cPathWorldQuery;
struct sControlOrder;
struct sOrderFollower;

extern cMemTag gLevelTag;

extern "C" {
void circularListUnlinkAll(void* list, int linkOffset);           // takes every node out of an intrusive list (the nodes' links are at linkOffset)
}

class cPathRequest;

// A list header: the links of the first and last element (elements are listed by their links;
// the header stands for the end).
struct sOrderNodeLinks {
    cPathRequest* mpNext;
    cPathRequest* mpPrev;
};
struct sOrderNodeListHeader : public sOrderNodeLinks {
    ~sOrderNodeListHeader() {
        mpNext = 0;
        mpPrev = 0;
    }
};
struct sOrderNodeList : public sOrderNodeListHeader {
    // empty: both links at the head's own element
    sOrderNodeList() {
        mpPrev = mpNext = reinterpret_cast<cPathRequest*>(reinterpret_cast<char*>(this) - 4);
    }
    ~sOrderNodeList() { circularListUnlinkAll(this, 4); }
};

// An element of the pool: the links to its neighbours in list A or B and the order itself.
class cPathRequest : public cPoolItem {
public:
    cPathRequest(cPathWorldQuery* query, int age) : mpNext(0), mpPrev(0), mOrder(query) {
        mAge = age;
        mWaitCount = 0;
    }
    virtual ~cPathRequest();
    static void operator delete(void* element) {             // gives the element back to the list that owns its node
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cPathRequest* mpNext;
  cPathRequest* mpPrev;
  u8 pad_0C[4];
  sControlOrder mOrder;
  int mAge;                                   // orderOwnerTakeNextWaiting counts the picks that passed it over
  int mWaitCount;
};

class cPathRequestPool : public cFixedPoolList<cPathRequest> {
public:
    cPathRequestPool() { clear(); }
    virtual ~cPathRequestPool();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

class cPathRequestQueue {
public:
    cPathRequestQueue();
    virtual ~cPathRequestQueue();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gLevelTag.mValue, size, 1);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  sOrderNodeList mListA;                       // orders waiting
  sOrderNodeList mListB;                       // orders that have been the current one
  cPathRequest* mpCurrent;
  cPathRequestPool mPool;
};

extern "C" {
int orderOwnerDeleteFromList(cPathRequestQueue* owner, sControlOrder* order, sOrderNodeList* list);
sControlOrder* orderOwnerCreateOrder(cPathRequestQueue* owner, cPathWorldQuery* query, int age);
sControlOrder* orderOwnerTakeNextWaiting(cPathRequestQueue* owner);
void orderFollowerReleaseSlot(sOrderFollower* follower, int index);
void orderFollowerRenewSlotOrder(sOrderFollower* follower, int index);
void orderOwnerMoveCurrentToListB(cPathRequestQueue* owner);
void orderOwnerPushWaiting(cPathRequestQueue* owner, cPathRequest* element);
void orderOwnerReleaseOrder(cPathRequestQueue* owner, sControlOrder* order);
int orderFollowerUpdatePosition(sOrderFollower* const follower, u16 index, const sVector4* position, const sVector4* aim, const sTileRef* ground, int arg);
void orderFollowerCopyQuery(sOrderFollower* follower, const cPathWorldQuery* query, int arg);
}

#endif
