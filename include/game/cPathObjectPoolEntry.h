// A pooled element that a cDestroyableObject creates when it can be picked or attacked: the
// pool item and the object that owns it. The elements come from a cPathObjectPoolList.
#ifndef GAME_CPATHOBJECTPOOLENTRY_H
#define GAME_CPATHOBJECTPOOLENTRY_H

#include "game/cGrowPoolList.h"
#include "game/cPoolItem.h"
#include "game/cGrowPoolLists.h"

class cDestroyableObject;

class cPathObjectPoolEntry : public cPoolItem {
public:
    cPathObjectPoolEntry(cDestroyableObject* owner) : mpOwner(owner) {}
    virtual ~cPathObjectPoolEntry();
    virtual void acceptVisitor(cPoolVisitor* visitor);
    static void* operator new(unsigned long size);      // cPathObjectPool.h
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  cDestroyableObject* mpOwner;
};

#endif
