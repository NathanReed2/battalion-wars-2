// A behaviour.
#ifndef GAME_CIDLEORDER_H
#define GAME_CIDLEORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

struct sVector4;

class cObjectInReachMessage;
class cControlTransferMessage;
class cUnitRevivedMessage;
class cFollowObjectOrderMessage;
class cGoToAreaOrderMessage;
class cFollowWaypointOrderMessage;
class cEnterVehicleOrderMessage;
class cEnterCapturePointOrderMessage;
class cEnemyNotificationEvent;

extern cMsgClassId gIdleOrderMsgClassId;               // handler list of this class (cIdleOrder)

class cIdleOrder : public cOrder {
public:
    cIdleOrder(cOrderUnit*);                           // base ctor with kind 2, flags 0
    virtual ~cIdleOrder();
    virtual bool update(f32);                             // stops the owner's controller, brings a character's animation to 10
    virtual void onIdleUpdate() {}                                         // the one virtual the class adds to the base's
    virtual int getMarkerState() const { return 13; }
    virtual int getLinkGroup() { return 0; }
    virtual int getOrderType() const { return 0x2A; }
    virtual void* getClassId() { return &gIdleOrderMsgClassId; }

    // The handlers of the list; the ones that leave the
    // message to the base return orderIgnoreMessage's 0.
    MSG_HANDLER(cIdleOrder, cFallingMessage, onFallingMessage)
    MSG_HANDLER(cIdleOrder, cFollowObjectOrderMessage, onFollowObjectOrderMessage)
    MSG_HANDLER(cIdleOrder, cGoToAreaOrderMessage, onGoToAreaOrderMessage)
    MSG_HANDLER(cIdleOrder, cFollowWaypointOrderMessage, onFollowWaypointOrderMessage)
    MSG_HANDLER(cIdleOrder, cEnterVehicleOrderMessage, onEnterVehicleOrderMessage)
    MSG_HANDLER(cIdleOrder, cEnterCapturePointOrderMessage, onEnterCapturePointOrderMessage)
    MSG_HANDLER(cIdleOrder, cAttackTargetOrderMessage, onAttackTargetOrderMessage)
    MSG_HANDLER(cIdleOrder, cGuardPositionOrderMessage, onGuardPositionOrderMessage)       // starts the base's shared body when the message's flag is set
    MSG_HANDLER(cIdleOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)
    MSG_HANDLER(cIdleOrder, cPushMessage, onPushMessage)                     // (large)
    MSG_HANDLER(cIdleOrder, cObjectInReachMessage, onObjectInReachMessage)
    MSG_HANDLER(cIdleOrder, cUnusedOrderMessageA, onUnusedOrderMessageA)
    MSG_HANDLER(cIdleOrder, cEnemyNotificationEvent, onEnemyNotificationEvent)
    MSG_HANDLER(cIdleOrder, cPassengerEnteredMessage, onPassengerEnteredMessage)
    MSG_HANDLER(cIdleOrder, cPassengerLeftMessage, onPassengerLeftMessage)
    MSG_HANDLER(cIdleOrder, cControlTransferMessage, onControlTransferMessage)
    MSG_HANDLER(cIdleOrder, cBoardRequestMessage, onBoardRequestMessage)
    MSG_HANDLER(cIdleOrder, cUnitRevivedMessage, onUnitRevivedMessage)
};

extern "C" {
bool hostileTouchDamageCallback(sVector4* sphere, void* user);
}

#endif
