// A behaviour of cMoveToTargetOrder that follows an object: cGuardOrder::update
// starts it when the object it watches is out of reach; it ends when the unit's current action has the same target.
#ifndef GAME_CGUARDFOLLOWORDER_H
#define GAME_CGUARDFOLLOWORDER_H

#include "game/gtypes.h"
#include "game/net/cMoveToTargetOrder.h"

class cGuardFollowOrder : public cMoveToTargetOrder {
public:
    cGuardFollowOrder(cOrderUnit* owner, int kind, cReflect* object, f32 radius);
    virtual ~cGuardFollowOrder();
    virtual bool update(f32 dt);
    virtual int getOrderType() const;                             // the animation state (10 for a local player's unit, 25, 9)
};

#endif
