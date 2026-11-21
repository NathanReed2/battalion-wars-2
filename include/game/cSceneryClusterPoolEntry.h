// A pooled element from the grow pool list: the pool item and the object it stands
// for. Made by cSceneryCluster::onLevelLoaded.
#ifndef GAME_CSCENERYCLUSTERPOOLENTRY_H
#define GAME_CSCENERYCLUSTERPOOLENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"

class cSceneryClusterPoolEntry : public cPoolItem {
public:
    cSceneryClusterPoolEntry(void* owner);
    virtual ~cSceneryClusterPoolEntry();
    virtual void acceptVisitor(cPoolVisitor*);
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  void* mpOwner;
};

#endif
