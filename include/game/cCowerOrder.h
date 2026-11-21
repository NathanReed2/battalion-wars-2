// A troop's order: the troop
// counterpart of cBraceOrder. It waits a random time, turns the controller to the origin and plays an animation. Its five message
// handlers are registered by the static initialiser of cCowerOrder.
#ifndef GAME_CCOWERORDER_H
#define GAME_CCOWERORDER_H

#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cIncomingProjectileMessage;
class cDamagedMessage;
class cEnemyNotificationMessage;
class cPassengerLeftMessage;
struct sUnusedOrderMessageA;

class cCowerOrder : public cOrder {
public:
    cCowerOrder(cOrderUnit* unit, int kind);                // kind: the base's 3rd argument
    virtual ~cCowerOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual void onReplaced();
    virtual int getOrderType() const;

    MSG_HANDLER(cCowerOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cCowerOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cCowerOrder, cEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cCowerOrder, cPassengerLeftMessage, onMessage)
    MSG_HANDLER(cCowerOrder, sUnusedOrderMessageA, onMessage)

  f32 mTimer50;                                // set to 0 by the constructor; adds a random time, counts it down by the frame time
  u8 pad_54[4];
};

#endif
