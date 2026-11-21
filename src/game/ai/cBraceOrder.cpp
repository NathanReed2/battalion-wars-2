// A character's order (cBraceOrder): after its start it waits a random time, turns the character's controller to the origin and
// plays an animation. The file ends with the static initialiser that registers the order's five message handlers.
#include "game/cTroopAnimationStateMachine.h"
#include "game/cBraceOrder.h"
#include "game/cCharacter.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cPushMessage.h"
#include "game/net/cMsgNode.h"
#include "game/sVector4.h"
#include "game/physics_calls.h"
#include "game/cCubicCurve.h"

// The class list of this order (the message handlers below are registered in it)
cMsgClassId gBraceOrderMsgClassId(&gOrderMsgClassId);

// The type ids of the five message classes (the guard and id statics live with the message senders)
extern s8 gPushMessageTypeIdGuard;
extern s32 gPushMessageTypeId;
extern s8 gIncomingProjectileMessageTypeIdGuard;
extern s32 gIncomingProjectileMessageTypeId;
extern s8 gEnemyNotificationMessageTypeIdGuard;
extern s32 gEnemyNotificationMessageTypeId;
extern s8 gPassengerLeftMessageTypeIdGuard;
extern s32 gPassengerLeftMessageTypeId;
extern s8 gUnusedOrderMessageATypeIdGuard;
extern s32 gUnusedOrderMessageATypeId;

template <class M>
s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the message that makes the owner turn: only flag 15 (the owner's !mRemote) varies
inline cDamagedMessage::cDamagedMessage(bool local)
    : mAmount(0.0f), mpSource(0), mFlag14(1), mFlag15(local), mFlag16(1) {}

template <> inline s32 msgTypeId<cPushMessage>() { return getMsgTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline s32 msgTypeId<sUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }

// the order ignores these messages
bool cBraceOrder::onMessage(cIncomingProjectileMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cBraceOrder::onMessage(cEnemyNotificationMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cBraceOrder::onMessage(cPassengerLeftMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cBraceOrder::onMessage(sUnusedOrderMessageA* message) {
    return orderIgnoreMessage(this, message);
}

cBraceOrder::cBraceOrder(cOrderUnit* unit, int kind) : cOrder(unit, kind, -1) {}

bool cBraceOrder::update(f32) {
    if (mpOwner->isKindOf(&cCharacter::sClass)) {
        cCharacterMovementController* controller = mpOwner->getCharacterMovementController();
        cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
        switch (mFlags) {
        case -1: {
            f32 delay = 0.25f + randomFloatBelow(1.0f);                         // a random delay before the order starts
            mfPhaseEnd = delay + orderGetTime(this);
            characterControllerSetVelocityAndTurn(controller, &gOrigin, 0.0f);
            mpOwner->queueVoice(0x1D);
            mFlags = 0;
            break;
        }
        case 0:
            if (animation->mState == 10 || animation->mState == 11) {
                animEnterState(animation, 0x4F, 1.0f);
            }
            break;
        }
    } else if (mpOwner->getMoveController()) {
        mpOwner->getMoveController()->stop();
    }
    return false;
}

// A message to the owner's queue that makes it turn; the flag says whether the owner is local
static inline void sendTurn(cOrder* order) {
    cDamagedMessage message(!order->mpOwner->mRemote);
    void* queue = order->mpOwner->mMessages;
    msgQueueDispatch(queue, &message, cDamagedMessage::typeId());
}

bool cBraceOrder::onMessage(cPushMessage* message) {
    if (randomFloatBelow(1.0f) < 0.15f) {
        sendTurn(this);
    } else if (message->mStrength > 2.0f) {
        sendTurn(this);
    } else {
        return true;
    }
    return false;
}

void cBraceOrder::onReplaced() {
    mpOwner->getCharacterMovementController();
    animEnterState(mpOwner->getAnimationStateMachine(), 1, 1.0f);
    mpOwner->getMoveController()->stop();
}

void* cBraceOrder::getClassId() {
    return &gBraceOrderMsgClassId;
}

int cBraceOrder::getOrderType() const {
    return 0x28;
}

cBraceOrder::~cBraceOrder() {}

// the order's five message handlers
static cMsgNode<cBraceOrder, cPushMessage> sPushMessageNode(gBraceOrderMsgClassId, &cBraceOrder::onMessage);
static cMsgNode<cBraceOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gBraceOrderMsgClassId, &cBraceOrder::onMessage);
static cMsgNode<cBraceOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gBraceOrderMsgClassId, &cBraceOrder::onMessage);
static cMsgNode<cBraceOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gBraceOrderMsgClassId, &cBraceOrder::onMessage);
static cMsgNode<cBraceOrder, sUnusedOrderMessageA> sUnusedOrderMessageANode(gBraceOrderMsgClassId, &cBraceOrder::onMessage);
