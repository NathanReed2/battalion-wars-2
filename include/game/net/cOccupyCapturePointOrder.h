// A troop's behaviour at a capture point (created for a cCapturePoint
// target): each update it turns the unit towards its seat of the target; engage posts the event cExitCarrierMessage
// (the owner's facing negated) to the owner's queue and queues orders. It handles 4 messages; the node list is built by the
// static initialiser of cOccupyCapturePointOrder.
#ifndef GAME_COCCUPYCAPTUREPOINTORDER_H
#define GAME_COCCUPYCAPTUREPOINTORDER_H

#include "game/gtypes.h"
#include "game/net/cOccupySeatOrder.h"
#include "game/net/cMsgNode.h"

class cIncomingProjectileMessage;
class cMissionEndMessage;
class cPushMessage;
class cEnemyNotificationMessage;

extern cMsgClassId gOccupyCapturePointOrderMsgClassId;               // handler list of this class (parent: gOccupySeatOrderMsgClassId, cOccupySeatOrder's list)

class cOccupyCapturePointOrder : public cOccupySeatOrder {
public:
    cOccupyCapturePointOrder(cOrderUnit*, cOrderUnit*);                  // (owner, target)
    virtual ~cOccupyCapturePointOrder();
    virtual bool update(f32);                         // (runs cOccupySeatOrder::update first)
    virtual void onReplaced();
    virtual int getMarkerState() const;
    virtual int getOrderType() const;
    virtual void noteEnemy(int, int, cOrderUnit*, int);
    virtual void* getClassId();

    // no member of its own

    void playCaptureAnimation();
    void engage(cOrderUnit*, f32, bool);            // (a unit to engage or 0, the event's float, the event's flag)

    MSG_HANDLER(cOccupyCapturePointOrder, cPushMessage, onMessage)
    MSG_HANDLER(cOccupyCapturePointOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cOccupyCapturePointOrder, cEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cOccupyCapturePointOrder, cMissionEndMessage, onMessage)
};

#endif
