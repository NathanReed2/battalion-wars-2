// A behaviour that registers a unit's kill with the score board and runs the unit down (cDeathOrder), with its message handlers.
#include "game/net/cDeathOrder.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cNetCharacterStateMessage.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObject.h"
#include "game/net/event_ids.h"
#include "game/cDamagedMessage.h"
#include "game/net/cActionStack.h"
#include "game/cAnimatedModel.h"
#include "game/cPlayerSettings.h"

extern "C" {
void unitStartDeathScoreEffect(cOrderUnit* unit, int amount);
void unitNotifyPlayer(cOrderUnit* unit);
}

// to: the messages this behaviour ignores
#define IGNORE_MESSAGE(M)                           \
    bool cDeathOrder::onMessage(M* msg) {          \
        return orderIgnoreMessage(this, msg);                   \
    }

IGNORE_MESSAGE(cFallingMessage)
IGNORE_MESSAGE(cIncomingProjectileMessage)
IGNORE_MESSAGE(cDamagedMessage)
IGNORE_MESSAGE(cPushMessage)
IGNORE_MESSAGE(cAttackTargetOrderMessage)
IGNORE_MESSAGE(cEnemyNotificationMessage)
IGNORE_MESSAGE(cPassengerLeftMessage)
IGNORE_MESSAGE(cControlTransferMessage)
IGNORE_MESSAGE(cBoardRequestMessage)
IGNORE_MESSAGE(cObjectInReachMessage)
IGNORE_MESSAGE(cFollowObjectOrderMessage)
IGNORE_MESSAGE(cGoToAreaOrderMessage)
IGNORE_MESSAGE(cFollowWaypointOrderMessage)
IGNORE_MESSAGE(cEnterVehicleOrderMessage)
IGNORE_MESSAGE(cDeathIgnoredOrderMessage)
IGNORE_MESSAGE(cEnterCapturePointOrderMessage)

cDeathOrder::cDeathOrder(cOrderUnit* owner, cReflect* target, bool flagA, u8 flagB) : cOrder(owner, 5, 0) {
    mFlagA = flagA;
    mFlagB = flagB;
    mDone = 0;
    if (mpOwner->mFlags14 & 0x100000) {
        mFlags = 2;
    } else {
        mFlags = 0;
    }
    if (target) {
        targetRefSetObject(&mTarget, target, 0.0f, &gOrigin);
    }
}

bool cDeathOrder::update(f32) {
    if (mFlagB && !mpOwner->mbDeathScoreShown && gMissionData->mbCaptureBonusAwarded && mDone) {
        unitStartDeathScoreEffect(mpOwner, mpOwner->mDeathScore);
    }
    switch (mFlags) {
    case 0:
        mpOwner->mDeathScore += gMissionData->kill(static_cast<cNetObject*>(static_cast<cReflect*>(mpOwner)), mTarget.mpObject);
        mDone = 1;
        mpOwner->part88().clearTaggedEffects();
        mpOwner->onKilled(mTarget.mpObject, mFlagA, 1);
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, mpOwner)) {
            unitNotifyPlayer(mpOwner);
        }
        mFlags = 1;
        break;
    case 1:
        if (mpOwner->updateDying()) {
            mFlags = 2;
        }
        if (mpOwner->mpController) {
            tryTransferPlayer(mpOwner->mpController);
        }
        break;
    case 2:
        mpOwner->updateDead();
        mActionMode = 13;
        break;
    }
    return false;
}

int cDeathOrder::getMarkerState() const {
    return 10;
}

// the action list takes the new order object in place of what it runs
static inline void replaceOrder(cActionStack* actions, cOrder* order) {
    actionStackPopAll(actions, actions);
    actionStackPushAction(actions, order);
}

bool cDeathOrder::onMessage(cUnitRevivedMessage* msg) {
    mFlags = 3;
    mpOwner->mFlags14 |= 4;
    u32 typeFlags = mpOwner->getTypeFlags();
    modelSetShapeFlags(mpOwner->getModel(), typeFlags);
    mpOwner->revive(1);
    cOrder* order = mpOwner->createDefaultOrder(1);
    replaceOrder(mpActions, order);
    return false;
}

bool cDeathOrder::onMessage(cPassengerEnteredMessage* msg) {
    if (mpOwner->mRemote && mpOwner == msg->mpUnit) {
        cOrder* order = mpOwner->createDefaultOrder(1);
        replaceOrder(mpActions, order);
    }
    if ((mpOwner->mFlags14 & 0x100000) || mpOwner->mRemote) {
        return false;
    }
    return true;
}

bool cDeathOrder::onMessage(cNetCharacterStateMessage* msg) {
    return true;
}

void* cDeathOrder::getClassId() {
    return &gDeathOrderMsgClassId;
}

bool cDeathOrder::allowsRevive() {
    return mFlags == 2;
}

int cDeathOrder::getOrderType() const {
    return 6;
}

int cDeathOrder::getLinkGroup() {
    return 0;
}

cDeathOrder::~cDeathOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cGroupMessageQueue's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cFallingMessage>() { return getEventTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline s32 msgTypeId<cPushMessage>() { return getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getEventTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerLeftMessage>() { return getEventTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline s32 msgTypeId<cControlTransferMessage>() { return getEventTypeId(gControlTransferMessageTypeIdGuard, gControlTransferMessageTypeId); }
template <> inline s32 msgTypeId<cBoardRequestMessage>() { return getEventTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline s32 msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }
template <> inline s32 msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline s32 msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline s32 msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline s32 msgTypeId<cDeathIgnoredOrderMessage>() { return getEventTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline s32 msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline s32 msgTypeId<cUnitRevivedMessage>() { return getEventTypeId(gUnitRevivedMessageTypeIdGuard, gUnitRevivedMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerEnteredMessage>() { return getEventTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline s32 msgTypeId<cNetCharacterStateMessage>() { return cNetCharacterStateMessage::typeId(); }

// the handler list and the 19 message nodes
cMsgClassId gDeathOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cDeathOrder, cFallingMessage> sFallingMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cDamagedMessage> sDamagedMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cPushMessage> sPushMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cControlTransferMessage> sControlTransferMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cBoardRequestMessage> sBoardRequestMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cObjectInReachMessage> sObjectInReachMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cDeathIgnoredOrderMessage> sDeathIgnoredOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cUnitRevivedMessage> sUnitRevivedMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
static cMsgNode<cDeathOrder, cNetCharacterStateMessage> sNetCharacterStateMessageNode(gDeathOrderMsgClassId, &cDeathOrder::onMessage);
