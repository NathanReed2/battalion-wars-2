// A behaviour attached to a unit. It handles 15 messages;
// the node lists are built by the static initialiser of cDefeatLamentOrder.
#ifndef GAME_CDEFEATLAMENTORDER_H
#define GAME_CDEFEATLAMENTORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cDamagedMessage;
class cObjectInReachMessage;
class cEnterCapturePointOrderMessage;
class cFollowWaypointOrderMessage;
class cGoToAreaOrderMessage;
class cEnterVehicleOrderMessage;
class cFollowObjectOrderMessage;
class cAttackTargetOrderMessage;
// messages whose class has no name of its own
struct sIncomingProjectileMessage;
struct sBoardRequestMessage;
struct sPushMessage;
struct sFallingMessage;
struct sUnusedOrderMessageARef;
struct sEnemyNotificationMessage;
struct sPassengerLeftMessage;

extern cMsgClassId gDefeatLamentOrderMsgClassId;               // handler list of this class (parent: gOrderMsgClassId, the base class's list)

// The handlers, one per message class
class cDefeatLamentOrder : public cOrder {
public:
    cDefeatLamentOrder(cOrderUnit*, int);
    virtual ~cDefeatLamentOrder();
    virtual bool update(f32);                         // the frame time is not read
    virtual void* getClassId();
    virtual int getOrderType() const;

    // each one passes the message to orderIgnoreMessage (the base's "not handled": returns 0)
    MSG_HANDLER(cDefeatLamentOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sFallingMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cFollowWaypointOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sPushMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, cObjectInReachMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sUnusedOrderMessageARef, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sPassengerLeftMessage, onMessage)
    MSG_HANDLER(cDefeatLamentOrder, sBoardRequestMessage, onMessage)
};

#endif
