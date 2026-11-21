// An order that walks a unit up to an object: it keeps the object
// in the controller's contact field, starts moving to it while it is far and, once in reach, starts the order that fits (enter it, board
// it, follow the player's unit). cMoveToTargetOrder is its base; the small slots it inherits are defined by cFollowObjectOrder.
#ifndef GAME_CENTERVEHICLEORDER_H
#define GAME_CENTERVEHICLEORDER_H

#include "game/gtypes.h"
#include "game/net/cMoveToTargetOrder.h"

class cEnterVehicleOrder : public cMoveToTargetOrder {
public:
    cEnterVehicleOrder(cOrderUnit* owner, int kind, cOrderUnit* target, f32 height);
    virtual ~cEnterVehicleOrder();
    virtual bool update(f32);
    virtual int getOrderType() const;
    virtual int sendOrderTo(cWorldObject* receiver) const;
    virtual bool onReachedTarget();

    cOrder* createOrder();

  cOrderUnit* mpTarget;                         // the object to reach
  u8 pad_64[4];
};

#endif
