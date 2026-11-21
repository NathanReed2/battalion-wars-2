// A pooled element that a cBuildingImp creates in its constructor: the pool item and the
// building that owns it. The elements come from the grow pool list, a cGridBlockerPoolList (cPoolListRegistry has the
// element's own code).
#ifndef GAME_CGRIDBLOCKERPOOLENTRY_H
#define GAME_CGRIDBLOCKERPOOLENTRY_H

#include "game/cGrowPoolList.h"
#include "game/cPoolItem.h"
#include "game/cGrowPoolLists.h"

class cWorldObject;

class cGridBlockerPoolEntry : public cPoolItem {
public:
    cGridBlockerPoolEntry(cWorldObject* owner) : mpOwner(owner) {}
    virtual ~cGridBlockerPoolEntry();
    virtual void acceptVisitor(cPoolVisitor* visitor);
    static void* operator new(unsigned long size);      // cGridBlockerPool.h
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  cWorldObject* mpOwner;
};

#endif
