// A running effect made by a cTaggedEffectBase.
#ifndef GAME_CTAGGEDEFFECT_H
#define GAME_CTAGGEDEFFECT_H

#include "game/cSizeClassPool.h"
#include "game/cAttachPoint.h"
#include "game/cPoolItem.h"

class cObject;

class cTaggedEffect : public cPoolItem {
public:
    cTaggedEffect();
    virtual ~cTaggedEffect();
    virtual void update(cObject*);                      // cTaggedEffectList::update passes the object
    virtual void stop(cObject*);                         // cTaggedEffectList::stop passes the object

    static void* operator new(unsigned long size, cSizeClassPool& pool) { return pool.alloc(size); }
    static void operator delete(void* block) {
        cSizeClassPool* pool = *(cSizeClassPool**)((char*)block - 8);
        pool->free(block);
    }

  cAttachPoint* mpAttach;
  u8 mTagType;                 // the node tag it was made for (cTaggedEffectList::createEffects, find)
  u8 mbStopped;
  cTaggedEffect* mpNext;       // the next effect of the list (cTaggedEffectList)
  u32 pad_10;
};

#endif
