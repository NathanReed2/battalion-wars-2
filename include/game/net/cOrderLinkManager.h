// cOrderLinkManager: the object behind cGame::mpOrderLinkManager: the pools of the
// units' linked orders.
#ifndef GAME_CORDERLINKMANAGER_H
#define GAME_CORDERLINKMANAGER_H

#include "game/gtypes.h"
#include "game/cOrderPoolLists.h"

class cFollowLink;
struct sOrderList;

class cUnit;

class cOrderLinkManager {
public:
    cOrderLinkManager();
    virtual ~cOrderLinkManager();
    cFollowerList* createFollowers(cFollowLink*);     // a list for the order from the pool, 0 when it is empty
    sTargetNode* createNode();                              // a waypoint from the node pool, 0 when it is empty
    void reset();
    void tryLink(cUnit* a, cUnit* b);

  cFollowerPoolList mFollowerPool;                  // the pool of the lists
  cTargetNodePoolList mNodePool;                    // the pool of the waypoints (sTargetNode)
  int mUnitsPerFrame;                         // how many units of the world list orderLinksUpdate takes in one call
  class cListedObject* mpCursor;              // where its walk of the world list stands
  u32 mStamp;                                  // the list's stamp when the walk began
};

extern "C" {
int orderHasNearFollowerOfSensorKind3(cFollowLink* order, sOrderList* list);
int orderIsFirstUnitLeader(void* self, cUnit* a, cUnit* b);
int unitsActTogether(cUnit* a, cUnit* b);
int unitsAreWithinRange(cUnit* a, cUnit* b, f32 distance);
void orderJoinList(void* self, cUnit* a, cUnit* b);
void orderLinkLeaderAndFollower(void* self, cUnit* a, cUnit* b);
void orderMergeLists(void* self, cUnit* a, cUnit* b);
void orderLinksUpdate(cOrderLinkManager* links);
}

#endif
