// cDefeatLamentOrder: a behaviour of a unit (update treats a cCharacter owner specially), and its message handler list.
#include "game/net/cDefeatLamentOrder.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cGame.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacter.h"
#include "game/net/cHillSlideOrder.h"

// type ids of the messages (the statics live with the message senders)
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gBoardRequestMessageTypeIdGuard;
extern s32 gBoardRequestMessageTypeId;
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;
extern s8 gPassengerLeftMessageTypeIdGuard;
extern s32 gPassengerLeftMessageTypeId;

extern "C" {
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
void* unitGetWeapons(cOrderUnit* entity);
int unitCanFireSelectedWeapon(cOrderUnit* entity);
void unitSetIdleAnimation(void* block, int value);
int unitStopMovement(void* block, int reset);
void weaponTableBlockAllFiring(void* weapons);
}

bool cDefeatLamentOrder::onMessage(sFallingMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sPushMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cAttackTargetOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sEnemyNotificationMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sPassengerLeftMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sBoardRequestMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cObjectInReachMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cFollowObjectOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cGoToAreaOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cFollowWaypointOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cEnterVehicleOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(sUnusedOrderMessageARef* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cDefeatLamentOrder::onMessage(cEnterCapturePointOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cDefeatLamentOrder::cDefeatLamentOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, -1) {
    weaponTableBlockAllFiring(unitGetWeapons(mpOwner));
}

bool cDefeatLamentOrder::update(f32) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        if (mpOwner->getAnimationStateMachine()) {
            if (unitCanFireSelectedWeapon(mpOwner)) {
                unitSetIdleAnimation(unitGetAnimation(mpOwner), 10);
            } else {
                unitPlayAnimation(unitGetAnimation(mpOwner), 9);
                mActionMode = 11;
            }
        }
        unitStopMovement(unitGetMovement(mpOwner), 0);
    } else if (mpOwner->getMoveController()) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
    }
    return false;
}

bool cDefeatLamentOrder::onMessage(cDamagedMessage*) {
    switch (gGame.mVictoryArmy) {
    default:
        return false;
    case -1:
        return true;
    }
}

void* cDefeatLamentOrder::getClassId() {
    return &gDefeatLamentOrderMsgClassId;
}

int cDefeatLamentOrder::getOrderType() const {
    return 0x1D;
}

cDefeatLamentOrder::~cDefeatLamentOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself.
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// The message classes' type ids: the guard and id statics of each class (event_ids.h and above; the others keep theirs in typeId()).
template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline s32 msgTypeId<sFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline s32 msgTypeId<sIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<sPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline s32 msgTypeId<sEnemyNotificationMessage>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<sPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline s32 msgTypeId<sBoardRequestMessage>() { return getMsgTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline s32 msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }
template <> inline s32 msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline s32 msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline s32 msgTypeId<sUnusedOrderMessageARef>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline s32 msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }

// the message class id and the handler nodes
cMsgClassId gDefeatLamentOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cDefeatLamentOrder, cDamagedMessage> sDamagedMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sFallingMessage> sFallingMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sIncomingProjectileMessage> sIncomingProjectileMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sPushMessage> sPushMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sEnemyNotificationMessage> sEnemyNotificationMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sPassengerLeftMessage> sPassengerLeftMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sBoardRequestMessage> sBoardRequestMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cObjectInReachMessage> sObjectInReachMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, sUnusedOrderMessageARef> sUnusedOrderMessageARefNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
static cMsgNode<cDefeatLamentOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gDefeatLamentOrderMsgClassId, &cDefeatLamentOrder::onMessage);
