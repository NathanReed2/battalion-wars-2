// A pooled element from the grow pool list: the pool item and the world object
// it stands for. Made by cStrategicInstallation::onLevelLoaded.
#ifndef GAME_CINSTALLATIONPOOLENTRY_H
#define GAME_CINSTALLATIONPOOLENTRY_H

#include "game/cGrowPoolListBase.h"
#include "game/cPoolItem.h"

class cInstallationPoolEntry : public cPoolItem {
public:
    cInstallationPoolEntry(void* owner) : mpOwner(owner) {}      // inline in cStrategicInstallation::onLevelLoaded
    virtual ~cInstallationPoolEntry();
    virtual void acceptVisitor(cPoolVisitor*);          // (visitor)
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

  void* mpOwner;
};

#endif
