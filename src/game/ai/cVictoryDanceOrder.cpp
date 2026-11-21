// cVictoryDanceOrder: a behaviour of a character that steps through three timed phases, and the message handler
// lists of that behaviour.
#include "game/net/cVictoryDanceOrder.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cGame.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacter.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/net/cHillSlideOrder.h"
#include "game/cCubicCurve.h"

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
int unitGetAnimationState(void* block);
int unitStopMovement(void* block, int reset);
}

bool cVictoryDanceOrder::onMessage(cFallingMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cPushMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cAttackTargetOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cEnemyNotificationEvent* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cPassengerLeftMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cBoardRequestMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cObjectInReachMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cFollowObjectOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cGoToAreaOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cFollowWaypointOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cEnterVehicleOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cUnusedOrderMessageA* msg) {
    return orderIgnoreMessage(this, msg);
}

bool cVictoryDanceOrder::onMessage(cEnterCapturePointOrderMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

inline bool cVictoryDanceOrder::isPhaseOver() {
    return mfPhaseEnd <= orderGetTime(this);
}

cVictoryDanceOrder::cVictoryDanceOrder(cOrderUnit* owner, int kind) : cOrder(owner, kind, -1) {}

bool cVictoryDanceOrder::update(f32) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        switch (mFlags) {
        case -1: {
            f32 wait = 0.25f + randomFloatBelow(1.0f);
            mfPhaseEnd = wait + orderGetTime(this);
            unitStopMovement(unitGetMovement(mpOwner), 0);
            mFlags = 0;
            break;
        }
        case 0:
            if (isPhaseOver()) {
                mFlags = nextPhase(mFlags);
                mActionMode = 12;
                startPhase(mFlags);
            }
            break;
        case 1:
            if (isPhaseOver()) {
                mFlags = nextPhase(mFlags);
                mActionMode = 12;
                startPhase(mFlags);
            } else {
                int state = unitGetAnimationState(unitGetAnimation(mpOwner));
                if (state == 10 || state == 11) {
                    unitPlayAnimation(unitGetAnimation(mpOwner), 0x27);
                }
            }
            break;
        case 2:
            if (isPhaseOver()) {
                mFlags = nextPhase(mFlags);
                mActionMode = 12;
                startPhase(mFlags);
            } else {
                onWaiting();
            }
            break;
        }
    } else if (mpOwner->getMoveController()) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
    }
    return false;
}

s16 cVictoryDanceOrder::nextPhase(s16) {
    return mpOwner->getAnimationStateMachine()->getVictoryDanceType();
}

void cVictoryDanceOrder::startPhase(s16) {
    f32 wait = 1.0f;
    switch (mFlags) {
    case -1:
        break;
    case 0:
        wait = 0.5f + randomFloatBelow(7.0f);
        break;
    case 1:
        wait = 1.0f + randomFloatBelow(4.0f);
        break;
    case 2:
        wait = 2.0f + randomFloatBelow(6.0f);
        break;
    }
    mfPhaseEnd = wait + orderGetTime(this);
}

void cVictoryDanceOrder::onWaiting() {}

bool cVictoryDanceOrder::onMessage(cDamagedMessage*) {
    switch (gGame.mVictoryArmy) {
    default:
        return false;
    case -1:
        return true;
    }
}

void* cVictoryDanceOrder::getClassId() {
    return &gVictoryDanceOrderMsgClassId;
}

int cVictoryDanceOrder::getOrderType() const {
    return 0x1C;
}

cVictoryDanceOrder::~cVictoryDanceOrder() {}

// the type id of a message class M, specialised for each class with its statics (the function-local statics of the class's
// typeId(), shared between the files)
template <class M> int msgTypeId();

template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }
template <> inline int msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline int msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline int msgTypeId<cAttackTargetOrderMessage>() { return getEventTypeId(gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId); }
template <> inline int msgTypeId<cEnemyNotificationEvent>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline int msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline int msgTypeId<cBoardRequestMessage>() { return getMsgTypeId(gBoardRequestMessageTypeIdGuard, gBoardRequestMessageTypeId); }
template <> inline int msgTypeId<cFollowObjectOrderMessage>() { return getEventTypeId(gFollowObjectOrderMessageTypeIdGuard, gFollowObjectOrderMessageTypeId); }
template <> inline int msgTypeId<cGoToAreaOrderMessage>() { return getEventTypeId(gGoToAreaOrderMessageTypeIdGuard, gGoToAreaOrderMessageTypeId); }
template <> inline int msgTypeId<cFollowWaypointOrderMessage>() { return getEventTypeId(gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId); }
template <> inline int msgTypeId<cEnterVehicleOrderMessage>() { return getEventTypeId(gEnterVehicleOrderMessageTypeIdGuard, gEnterVehicleOrderMessageTypeId); }
template <> inline int msgTypeId<cUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }
template <> inline int msgTypeId<cEnterCapturePointOrderMessage>() { return getEventTypeId(gEnterCapturePointOrderMessageTypeIdGuard, gEnterCapturePointOrderMessageTypeId); }
template <> inline int msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline int msgTypeId<cObjectInReachMessage>() { return cObjectInReachMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the message class id and the handler nodes
cMsgClassId gVictoryDanceOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cVictoryDanceOrder, cDamagedMessage> sDamagedMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cFallingMessage> sFallingMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cPushMessage> sPushMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cAttackTargetOrderMessage> sAttackTargetOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cEnemyNotificationEvent> sEnemyNotificationEventNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cBoardRequestMessage> sBoardRequestMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cObjectInReachMessage> sObjectInReachMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cFollowObjectOrderMessage> sFollowObjectOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cGoToAreaOrderMessage> sGoToAreaOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cFollowWaypointOrderMessage> sFollowWaypointOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cEnterVehicleOrderMessage> sEnterVehicleOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cUnusedOrderMessageA> sUnusedOrderMessageANode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
static cMsgNode<cVictoryDanceOrder, cEnterCapturePointOrderMessage> sEnterCapturePointOrderMessageNode(gVictoryDanceOrderMsgClassId, &cVictoryDanceOrder::onMessage);
