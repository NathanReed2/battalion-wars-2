// A behaviour: it acts on a target, then
// registers the unit's kill with the score board and runs the unit down (states 0 to 3). It listens to 19 message classes;
// the node lists are built by the static initialiser of cDeathOrder.
#ifndef GAME_CDEATHORDER_H
#define GAME_CDEATHORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

// The 19 message classes, in the order of the nodes.
class cFallingMessage;
class cIncomingProjectileMessage;
class cDamagedMessage;
class cPushMessage;
class cAttackTargetOrderMessage;
class cEnemyNotificationMessage;
class cPassengerLeftMessage;
class cControlTransferMessage;
class cBoardRequestMessage;
class cObjectInReachMessage;
class cFollowObjectOrderMessage;
class cGoToAreaOrderMessage;
class cFollowWaypointOrderMessage;
class cEnterVehicleOrderMessage;
class cDeathIgnoredOrderMessage;
class cEnterCapturePointOrderMessage;
class cUnitRevivedMessage;
class cPassengerEnteredMessage;
class cNetCharacterStateMessage;

extern cMsgClassId gOrderMsgClassId;               // handler list of the base class
extern cMsgClassId gDeathOrderMsgClassId;               // handler list of this class

class cDeathOrder : public cOrder {
public:
    cDeathOrder(cOrderUnit* owner, cReflect* target, bool flagA, u8 flagB);
    virtual ~cDeathOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual bool allowsRevive();
    virtual int getMarkerState() const;
    virtual int getLinkGroup();
    virtual int getOrderType() const;

    // the handlers, one per message class
    MSG_HANDLER(cDeathOrder, cFallingMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cFollowObjectOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cGoToAreaOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cFollowWaypointOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cEnterVehicleOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cEnterCapturePointOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cAttackTargetOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cIncomingProjectileMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cDamagedMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cPushMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cObjectInReachMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cDeathIgnoredOrderMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cEnemyNotificationMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cPassengerEnteredMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cPassengerLeftMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cControlTransferMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cBoardRequestMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cUnitRevivedMessage, onMessage)
    MSG_HANDLER(cDeathOrder, cNetCharacterStateMessage, onMessage)

  bool mFlagA;                     // the constructor's third argument
  u8 mFlagB;                       // the fourth: with mDone and gMissionData->mbCaptureBonusAwarded it decides the capture bonus
  u8 mDone;                        // set once the kill is registered
  u8 pad_53[5];
};

#endif
