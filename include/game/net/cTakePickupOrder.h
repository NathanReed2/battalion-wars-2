// An order that takes a unit to a cPickup it signs up with:
// the pickup keeps the unit in the slot of its army, the order ends when the unit is close or the object changes hands.
// Two message handlers.
#ifndef GAME_CTAKEPICKUPORDER_H
#define GAME_CTAKEPICKUPORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cPickupClaimLostMessage;
class cObjectInReachMessage;

extern cMsgClassId gTakePickupOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cTakePickupOrder : public cOrder {
public:
    cTakePickupOrder(cOrderUnit* owner, cOrderUnit* target, f32 height);
    virtual ~cTakePickupOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual void onReplaced();
    virtual int getLinkGroup();
    virtual int getOrderType() const;

    MSG_HANDLER(cTakePickupOrder, cPickupClaimLostMessage, onMessage)
    MSG_HANDLER(cTakePickupOrder, cObjectInReachMessage, onMessage)
};

#endif
