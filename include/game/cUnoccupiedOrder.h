// The order a building without seats creates. Base of cUnoccupiedAirVehicleOrder. Its message handlers are
// registered in the class list.
#ifndef GAME_CUNOCCUPIEDORDER_H
#define GAME_CUNOCCUPIEDORDER_H

#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cPassengerEnteredMessage;
class cFollowObjectOrderMessage;
class cGoToAreaOrderMessage;
class cFollowWaypointOrderMessage;
class cEnterVehicleOrderMessage;
class cEnterCapturePointOrderMessage;
class cAttackTargetOrderMessage;
struct sUnusedOrderMessageA;

extern cMsgClassId gUnoccupiedOrderMsgClassId;                        // the class list

class cUnoccupiedOrder : public cOrder {
public:
    cUnoccupiedOrder(cOrderUnit* unit);
    virtual ~cUnoccupiedOrder() {}
    virtual bool update(f32);
    virtual bool allowsRevive() { return true; }
    virtual int getLinkGroup() { return 0; }
    virtual int getOrderType() const { return 7; }
    virtual void* getClassId() { return &gUnoccupiedOrderMsgClassId; }

    MSG_HANDLER(cUnoccupiedOrder, cPassengerEnteredMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cFollowWaypointOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cUnoccupiedOrder, sUnusedOrderMessageA, onMessage)
    bool onOrder();
};

#endif
