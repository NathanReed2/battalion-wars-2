// A behaviour of a unit that follows the order list's current point (created by the
// event class's create): it walks to the point, keeps a copy of the last one it reached, and asks the unit's
// movement block to go there or stop.
#ifndef GAME_CFOLLOWLEADERORDER_H
#define GAME_CFOLLOWLEADERORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/sTargetNode.h"

struct sActionData;

class cFollowLeaderOrder : public cOrder {
public:
    cFollowLeaderOrder(cOrderUnit* owner, int kind);
    virtual ~cFollowLeaderOrder();
    virtual bool update(f32);
    virtual bool isPlayerCommanded();
    virtual int getMarkerState() const;
    virtual int getOrderType() const;
    virtual sActionData* getActionData() const;

    int getMode();
    bool isClear();

  u32 mFailedTries;                                  // failed tries (compared unsigned by getMode)
  s32 mRetryDelay;
  sTargetNode mPoint;                         // the copy of the order list's point
  u8 mHasPoint;
  u8 pad_81[7];
};

#endif
