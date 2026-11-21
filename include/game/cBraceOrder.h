// A character's order;
// cBraceOrder. It waits a random time after it starts, turns the controller to the origin and plays an animation.
#ifndef GAME_CBRACEORDER_H
#define GAME_CBRACEORDER_H

#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cPushMessage;
class cIncomingProjectileMessage;
class cEnemyNotificationMessage;
class cPassengerLeftMessage;
struct sUnusedOrderMessageA;

class cBraceOrder : public cOrder {
public:
    cBraceOrder(cOrderUnit* unit, int kind);                // kind: the base's 3rd argument
    virtual ~cBraceOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual void onReplaced();
    virtual int getOrderType() const;

    MSG_HANDLER(cBraceOrder, cPushMessage, onMessage)
    MSG_HANDLER(cBraceOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cBraceOrder, cEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cBraceOrder, cPassengerLeftMessage, onMessage)
    MSG_HANDLER(cBraceOrder, sUnusedOrderMessageA, onMessage)
};

#endif
