// A unit's target-lock behaviour: the state it receives from the
// lobby message cNetUnitStateMessage (mode, elevation, target id, level) and the handler list of the 16 messages it listens to.
// The derived behaviours (cRemoteMovingUnitOrder ...) share its message list gRemoteOrderMsgClassId as their parent list.
#ifndef GAME_CREMOTEORDER_H
#define GAME_CREMOTEORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/cOrder.h"
#include "game/net/cMsgNode.h"

class cNetUnitStateMessage;
struct sNetByteList;

// the 16 message classes of the handler list
class cFallingMessage;
class cPassengerEnteredMessage;
class cPassengerLeftMessage;
class cFollowObjectOrderMessage;
class cGoToAreaOrderMessage;
class cFollowWaypointOrderMessage;
class cEnterVehicleOrderMessage;
class cEnterCapturePointOrderMessage;
class cAttackTargetOrderMessage;
class cIncomingProjectileMessage;
class cPushMessage;
class cUnusedOrderMessageA;
class cEnemyNotificationEvent;
class cBoardRequestMessage;
class cOutOfBoundsMessage;
class cObjectInReachMessage;

extern cMsgClassId gRemoteOrderMsgClassId;                // handler list of this class (parent: the base's list)

class cRemoteOrder : public cOrder {
public:
    cRemoteOrder(cOrderUnit* owner, int kind);
    virtual ~cRemoteOrder() {}
    virtual void* getClassId();
    virtual int getOrderType() const;
    virtual void applyWeaponTargets(const sNetByteList* targets); // hands the per-slot target ids to the owner's weapon list

    void applyState(const cNetUnitStateMessage* msg);       // the derived behaviours' lobby-message handlers call it

    // the handlers of the 16 messages
    MSG_HANDLER(cRemoteOrder, cFallingMessage, onFallingMessage)
    MSG_HANDLER(cRemoteOrder, cPassengerEnteredMessage, onPassengerEnteredMessage)
    MSG_HANDLER(cRemoteOrder, cPassengerLeftMessage, onPassengerLeftMessage)
    MSG_HANDLER(cRemoteOrder, cFollowObjectOrderMessage, onFollowObjectOrderMessage)
    MSG_HANDLER(cRemoteOrder, cGoToAreaOrderMessage, onGoToAreaOrderMessage)
    MSG_HANDLER(cRemoteOrder, cFollowWaypointOrderMessage, onFollowWaypointOrderMessage)
    MSG_HANDLER(cRemoteOrder, cEnterVehicleOrderMessage, onEnterVehicleOrderMessage)
    MSG_HANDLER(cRemoteOrder, cEnterCapturePointOrderMessage, onEnterCapturePointOrderMessage)
    MSG_HANDLER(cRemoteOrder, cAttackTargetOrderMessage, onAttackTargetOrderMessage)
    MSG_HANDLER(cRemoteOrder, cIncomingProjectileMessage, onIncomingProjectileMessage)
    MSG_HANDLER(cRemoteOrder, cPushMessage, onPushMessage)
    MSG_HANDLER(cRemoteOrder, cUnusedOrderMessageA, onUnusedOrderMessageA)
    MSG_HANDLER(cRemoteOrder, cEnemyNotificationEvent, onEnemyNotificationEvent)
    MSG_HANDLER(cRemoteOrder, cBoardRequestMessage, onBoardRequestMessage)
    MSG_HANDLER(cRemoteOrder, cOutOfBoundsMessage, onOutOfBoundsMessage)
    MSG_HANDLER(cRemoteOrder, cObjectInReachMessage, onObjectInReachMessage)

  s32 mMode;                          // mode of the last message (cNetUnitStateMessage::mMode; 3 clears it): 1 target id, 2 elevation
  f32 mElevation;                          // elevation (mode 2)
  f32 mAimYaw;                          // 0 in the constructor, not touched here
  u8 pad_5C[4];
  sVector4 mAimPoint;                     // copy of gAxisZ in the constructor
  s32 mTargetId;                       // cObjectHeader::mId of the target (mode 1), else gNoObject's id
  u8 mbFiring;                           // the message's firing flag
};

#endif
