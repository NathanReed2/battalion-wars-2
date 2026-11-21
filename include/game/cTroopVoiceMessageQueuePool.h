// The pool of the troop voice message queue items; only
// cTroopVoicePlayer spawns and releases them.
#ifndef GAME_CTROOPVOICEMESSAGEQUEUEPOOL_H
#define GAME_CTROOPVOICEMESSAGEQUEUEPOOL_H

#include "game/gtypes.h"
#include "game/cMemTag.h"
#include "game/cPoolList.h"
#include "game/cFixedPoolList.h"
#include "game/sAllocHeader.h"

extern cMemTag gResourceTag;

// The troop voice message queue items of the pool below: pooled objects with a node in front.
class cTroopVoiceMessageQueueItem : public cPoolItem {
public:
    cTroopVoiceMessageQueueItem();                                 // mMessageId 0x30
    cTroopVoiceMessageQueueItem(int arg);
    virtual ~cTroopVoiceMessageQueueItem() {}
    static void operator delete(void* element) {         // gives the slot back to the list that owns its node
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  int mMessageId;
  f32 mExpireTime;
  cTroopVoiceMessageQueueItem* mpNext;    // next item of a queue
};

class cTroopVoiceMessageQueueItemList : public cFixedPoolList<cTroopVoiceMessageQueueItem> {
public:
    virtual ~cTroopVoiceMessageQueueItemList();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

// The queue item pool (gTroopVoiceMessageQueuePool); as big as the level's numMaxTroopVoiceMessageQueueItems
class cTroopVoiceMessageQueuePool {
public:
    cTroopVoiceMessageQueuePool();
    virtual ~cTroopVoiceMessageQueuePool();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gResourceTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }
    static void create();
    void destroy();                                     // called on the owner, uses the global
    cTroopVoiceMessageQueueItem* spawn(int arg);
    void release(cTroopVoiceMessageQueueItem* item);

  int mSlotCount;
  cTroopVoiceMessageQueueItemList mPool;
};

extern cTroopVoiceMessageQueuePool* gTroopVoiceMessageQueuePool;                      // the one owner

#endif
