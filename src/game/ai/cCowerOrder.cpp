// cCowerOrder: a troop's wait and turn order, and the static initialiser that registers its five message handlers.
#include "game/net/cMsgNode.h"                  // first: cMsgHandler defined before the order classes (cMsgHandler.h)
#include "game/cDodgeOrder.h"
#include "game/cCowerOrder.h"
#include "game/cTroop.h"
#include "game/cDamagedMessage.h"
#include "game/cCharacterMovementController.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cCombatDiveOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/physics_calls.h"
#include "game/sprite_calls.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/net/cStrafeOrder.h"
#include "game/msl_math_calls.h"
#include "game/net/sTargetRef.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cCubicCurve.h"

// The class list of cCowerOrder (the message handlers below are registered in it)
cMsgClassId gCowerOrderMsgClassId(&gOrderMsgClassId);

// The type ids of the five message classes (the guard and id statics live with the message senders)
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

template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getMsgTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getMsgTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<cPassengerLeftMessage>() { return getMsgTypeId(gPassengerLeftMessageTypeIdGuard, gPassengerLeftMessageTypeId); }
template <> inline s32 msgTypeId<sUnusedOrderMessageA>() { return getMsgTypeId(gUnusedOrderMessageATypeIdGuard, gUnusedOrderMessageATypeId); }

// the order ignores these messages
bool cCowerOrder::onMessage(cIncomingProjectileMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cCowerOrder::onMessage(cDamagedMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cCowerOrder::onMessage(cEnemyNotificationMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cCowerOrder::onMessage(cPassengerLeftMessage* message) {
    return orderIgnoreMessage(this, message);
}

bool cCowerOrder::onMessage(sUnusedOrderMessageA* message) {
    return orderIgnoreMessage(this, message);
}

cCowerOrder::cCowerOrder(cOrderUnit* unit, int kind) : cOrder(unit, kind, -1) {
    mTimer50 = 0.0f;
}

bool cCowerOrder::update(f32 time) {
    if (mpOwner->isKindOf(&cTroop::sClass)) {
        cCharacterMovementController* controller = mpOwner->getCharacterMovementController();
        cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
        switch (mFlags) {
        case -1: {
            f32 delay = 0.25f + randomFloatBelow(1.0f);                         // a random delay before the order starts
            mfPhaseEnd = delay + orderGetTime(this);
            characterControllerSetVelocityAndTurn(controller, &gOrigin, 0.0f);
            mTimer50 += 0.4f + randomFloatBelow(0.4f);
            mFlags = 0;
            break;
        }
        case 0:
            if (animation->mState == 10 || animation->mState == 11) {
                animEnterState(animation, 0x50, 1.0f);
            }
            mTimer50 -= time;
            if (mTimer50 < 0.0f) {
                mpOwner->queueVoice(0x1E);
                mTimer50 += 0.8f + randomFloatBelow(0.4f);
            }
            break;
        }
    } else if (mpOwner->getMoveController()) {
        mpOwner->getMoveController()->stop();
    }
    return false;
}

void cCowerOrder::onReplaced() {
    mpOwner->getCharacterMovementController();
    animEnterState(mpOwner->getAnimationStateMachine(), 1, 1.0f);
    mpOwner->getMoveController()->stop();
}

void* cCowerOrder::getClassId() {
    return &gCowerOrderMsgClassId;
}

int cCowerOrder::getOrderType() const {
    return 0x28;
}

cCowerOrder::~cCowerOrder() {}

// the order's five message handlers
static cMsgNode<cCowerOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gCowerOrderMsgClassId, &cCowerOrder::onMessage);
static cMsgNode<cCowerOrder, cDamagedMessage> sDamagedMessageNode(gCowerOrderMsgClassId, &cCowerOrder::onMessage);
static cMsgNode<cCowerOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gCowerOrderMsgClassId, &cCowerOrder::onMessage);
static cMsgNode<cCowerOrder, cPassengerLeftMessage> sPassengerLeftMessageNode(gCowerOrderMsgClassId, &cCowerOrder::onMessage);
static cMsgNode<cCowerOrder, sUnusedOrderMessageA> sUnusedOrderMessageANode(gCowerOrderMsgClassId, &cCowerOrder::onMessage);
