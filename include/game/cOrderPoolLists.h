// The two fixed pool lists inside cOrderLinkManager.
#ifndef GAME_CORDERPOOLLISTS_H
#define GAME_CORDERPOOLLISTS_H

#include "game/cFixedPoolList.h"
#include "game/cFollowerList.h"

class cTargetNodePoolItem : public cPoolItem {
public:
    virtual ~cTargetNodePoolItem();
};

// The lists of followers (cFollowerList) that cOrderLinkManager::createFollowers hands out.
class cFollowerPoolList : public cFixedPoolList<cFollowerList> {
public:
    cFollowerPoolList();
    virtual ~cFollowerPoolList();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

class cTargetNodePoolList : public cFixedPoolList<cTargetNodePoolItem> {
public:
    cTargetNodePoolList();
    virtual ~cTargetNodePoolList();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

#endif
