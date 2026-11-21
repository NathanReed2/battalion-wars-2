// cRemoteOrder: a unit's target-lock behaviour and the static handler list of its 16 messages.
#include "game/net/cRemoteOrder.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cNetUnitStateMessage.h"
#include "game/net/sNetByteList.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cNetObject.h"
#include "game/net/cGame.h"
#include "game/cDestroyableMaterial.h"
#include "game/net/event_ids.h"
#include "game/cCapturePoint.h"
#include "game/cProbeHit.h"                     // gNoObject

extern sVector4 gAxisZ;

// type ids of the messages (the statics live with the senders)
extern s8 gFallingMessageTypeIdGuard;
extern s32 gFallingMessageTypeId;
extern s8 gPassengerEnteredMessageTypeIdGuard;
extern s32 gPassengerEnteredMessageTypeId;
extern s8 gPassengerLeftMessageTypeIdGuard;
extern s32 gPassengerLeftMessageTypeId;
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;
extern s8 gBoardRequestMessageTypeIdGuard;
extern s32 gBoardRequestMessageTypeId;
extern s8 gOutOfBoundsMessageTypeIdGuard;
extern s32 gOutOfBoundsMessageTypeId;

// the type id of a message class M, specialised for each class with its statics
template <class M> int msgTypeId();

template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline int msgTypeId<cPassengerEnteredMessage>() { return getMsgTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline int msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline int msgTypeId<cFollowObjectOrderMessage>() { return getMsgTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline int msgTypeId<cGoToAreaOrderMessage>() { return getMsgTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline int msgTypeId<cFollowWaypointOrderMessage>() { return getMsgTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline int msgTypeId<cEnterVehicleOrderMessage>() { return getMsgTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline int msgTypeId<cEnterCapturePointOrderMessage>() { return getMsgTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline int msgTypeId<cAttackTargetOrderMessage>() { return getMsgTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline int msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline int msgTypeId<cUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline int msgTypeId<cEnemyNotificationEvent>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline int msgTypeId<cBoardRequestMessage>() { return getMsgTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline int msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }

extern "C" {
void weaponTableReadSlotTargetIds(void* weapons, const sNetByteList* targets);
void* unitGetWeapons(cOrderUnit* unit);
int unitIsActive(cOrderUnit* unit);
void unitSetActive(cOrderUnit* unit, int a, int b, int c);
}

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the handlers that leave a message to the base class
bool cRemoteOrder::onFallingMessage(cFallingMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onFollowObjectOrderMessage(cFollowObjectOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onGoToAreaOrderMessage(cGoToAreaOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onFollowWaypointOrderMessage(cFollowWaypointOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onEnterVehicleOrderMessage(cEnterVehicleOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onEnterCapturePointOrderMessage(cEnterCapturePointOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onAttackTargetOrderMessage(cAttackTargetOrderMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onPushMessage(cPushMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onUnusedOrderMessageA(cUnusedOrderMessageA* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onEnemyNotificationEvent(cEnemyNotificationEvent* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onBoardRequestMessage(cBoardRequestMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) { return orderIgnoreMessage(this, msg); }
bool cRemoteOrder::onObjectInReachMessage(cObjectInReachMessage* msg) { return orderIgnoreMessage(this, msg); }

cRemoteOrder::cRemoteOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, -1) {
    mMode = 0;
    mElevation = 0.0f;
    mAimYaw = 0.0f;
    mAimPoint = gAxisZ;
    mTargetId = gNoObject[0];
    mbFiring = 0;
    unitSetActive(mpOwner, 0, 1, 0);
}

void cRemoteOrder::applyWeaponTargets(const sNetByteList* targets) {
    weaponTableReadSlotTargetIds(unitGetWeapons(mpOwner), targets);
}

bool cRemoteOrder::onPassengerEnteredMessage(cPassengerEnteredMessage* __restrict msg) {
    if (msg->mpUnit == mpOwner) {
        msg->mpObject->isKindOf(&cCapturePoint::sClass);        // the call's result is dropped
    }
    if (msg->mpObject->isKindOf(&cCapturePoint::sClass)) {
        capturePointStartCapture(reinterpret_cast<cCapturePoint*>(msg->mpObject), reinterpret_cast<cUnit*>(msg->mpUnit));
    }
    return false;
}

bool cRemoteOrder::onPassengerLeftMessage(cPassengerLeftMessage* msg) {
    return false;
}

void cRemoteOrder::applyState(const cNetUnitStateMessage* msg) {
    int mode = msg->mMode;
    if (mode == 3) {
        mMode = 0;
        mbFiring = 0;
        if (unitIsActive(mpOwner)) {
            unitSetActive(mpOwner, 0, 1, 1);
        }
    } else {
        mMode = mode;
        mbFiring = msg->mbFiredThisFrame;
        if (!unitIsActive(mpOwner)) {
            unitSetActive(mpOwner, 1, 1, 1);
        }
    }
    if (mMode == 2) {
        mElevation = msg->mElevation;
        mTargetId = gNoObject[0];
    } else if (mMode == 1) {
        mElevation = 0.0f;
        if (msg->mTargetObjectId == 0xFF) {
            mTargetId = gNoObject[0];
        } else {
            mTargetId = gGame.mpSession->mpMessages->getObject(msg->mTargetObjectId)->mId;
        }
    } else {
        mElevation = 0.0f;
        mTargetId = gNoObject[0];
    }
    u8 level = (u8)(6.25f * (f32)(msg->mHealthStep + 1));     // 1..16 -> percent
    if (level < (u8)mpOwner->part88().getHealthPercent()) {
        mpOwner->mRecentHitTimer = 0.5f;
    }
    mpOwner->part88().setHealthPercent(level);
}

void* cRemoteOrder::getClassId() {
    return &gRemoteOrderMsgClassId;
}

int cRemoteOrder::getOrderType() const {
    return 30;
}

// the static initialiser registers the 16 handlers
cMsgClassId gRemoteOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cRemoteOrder, cFallingMessage> sFallingMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onFallingMessage);
static cMsgNode<cRemoteOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onPassengerEnteredMessage);
static cMsgNode<cRemoteOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onPassengerLeftMessage);
static cMsgNode<cRemoteOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onFollowObjectOrderMessage);
static cMsgNode<cRemoteOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onGoToAreaOrderMessage);
static cMsgNode<cRemoteOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onFollowWaypointOrderMessage);
static cMsgNode<cRemoteOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onEnterVehicleOrderMessage);
static cMsgNode<cRemoteOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onEnterCapturePointOrderMessage);
static cMsgNode<cRemoteOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onAttackTargetOrderMessage);
static cMsgNode<cRemoteOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onIncomingProjectileMessage);
static cMsgNode<cRemoteOrder, cPushMessage> sPushMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onPushMessage);
static cMsgNode<cRemoteOrder, cUnusedOrderMessageA> sUnusedOrderMessageANode(gRemoteOrderMsgClassId, &cRemoteOrder::onUnusedOrderMessageA);
static cMsgNode<cRemoteOrder, cEnemyNotificationEvent> sEnemyNotificationEventNode(gRemoteOrderMsgClassId, &cRemoteOrder::onEnemyNotificationEvent);
static cMsgNode<cRemoteOrder, cBoardRequestMessage> sBoardRequestMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onBoardRequestMessage);
static cMsgNode<cRemoteOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onOutOfBoundsMessage);
static cMsgNode<cRemoteOrder, cObjectInReachMessage> sObjectInReachMessageNode(gRemoteOrderMsgClassId, &cRemoteOrder::onObjectInReachMessage);
