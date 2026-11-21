// A behaviour of cMoveToTargetOrder that
// heads for the first point of its current move order's path and answers three messages.
#ifndef GAME_CSWIMORDER_H
#define GAME_CSWIMORDER_H

#include "game/gtypes.h"
#include "game/net/cMoveToTargetOrder.h"
#include "game/net/cMsgNode.h"

class cIncomingProjectileMessage;
class cEnemyNotificationEvent;
class cDrowningMessage;

extern cMsgClassId gSwimOrderMsgClassId;                // handler list of this class (parent: gOrderMsgClassId, the base class's list)

// The creators of cSwimOrder see handleIncomingProjectile .. handleDrowning as plain virtuals; cSwimOrder itself
// defines SWIM_ORDER_HANDLERS_VTABLE and sees them pure.
#ifdef SWIM_ORDER_HANDLERS_VTABLE
#define SWIM_ORDER_HANDLERS_PURE = 0
#else
#define SWIM_ORDER_HANDLERS_PURE
#endif

class cSwimOrder : public cMoveToTargetOrder {
public:
    cSwimOrder(cOrderUnit* owner, int kind, f32, bool flag);
    virtual ~cSwimOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual bool ignoresOrders();
    virtual void handleIncomingProjectile() SWIM_ORDER_HANDLERS_PURE;          // see above
    virtual void handleEnemyNotification() SWIM_ORDER_HANDLERS_PURE;
    virtual void handleDrowning() SWIM_ORDER_HANDLERS_PURE;

    MSG_HANDLER(cSwimOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)
    MSG_HANDLER(cSwimOrder, cEnemyNotificationEvent, onEnemyNotificationEvent)
    MSG_HANDLER(cSwimOrder, cDrowningMessage, onDrowningMessage)

  bool mbDrowning;                         // the constructor's last argument; set by cDrowningMessage
};

#endif
