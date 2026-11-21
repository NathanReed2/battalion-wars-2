// The target a unit points at: the unit's current action (cOrder, whose virtuals these mirror).
#ifndef GAME_NET_CNETTARGET_H
#define GAME_NET_CNETTARGET_H

#include "game/gtypes.h"

class cNetTarget {
public:
    virtual void destroy();
    virtual void getClassId();
    virtual void getOwner();
    virtual void getActionMode();
    virtual void update();
    virtual void getDamageScale();
    virtual void onReplaced();
    virtual void onTargetSwapped();
    virtual void isPlayerCommanded();
    virtual void allowsRevive();
    virtual void allowsPassingAttacks();
    virtual void findCoverAgainst();
    virtual void isInHighCover();
    virtual void getCoverProgress();
    virtual void mayRecordPosition();
    virtual void isInJump();
    virtual void isFalling();
    virtual void isFollowingWaypoints();
    virtual void runsLocalMovement();
    virtual void checksSteepSlopes();
    virtual void getMarkerState();
    virtual void getActionWeight();
    virtual void getLinkGroup();
    virtual void getOrderType();
    virtual void isDefensive();
    virtual void getPriority();
    virtual void sendOrderTo();
    virtual void setCoverValue();
    virtual void requestJump(const f32* block);   // cOrder::requestJump
};

struct sNetTargetRef {
  cNetTarget* mpTarget;
};

#endif
