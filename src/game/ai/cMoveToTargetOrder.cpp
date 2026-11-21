// cMoveToTargetOrder: a behaviour that moves its owner to a target, and cBuildingGuardOrder, the order of a building with seats and no
// player (a cGuardPositionOrder with two message handlers).
#include "game/cObject.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cBuildingGuardOrder.h"
#include "game/net/cMoveToTargetOrder.h"
#include "game/net/cPassengerEnteredMessage.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObject.h"
#include "game/net/event_ids.h"
#include "game/net/event_calls.h"
#include "game/net/net6_calls.h"
#include "game/cUnit.h"
#include "game/cCharacterMovementController.h"
#include "game/kuju_ps.h"
#include "game/cAirVehicle.h"
#include "game/net/cActionStack.h"
#include "game/net/sTargetRef.h"
#include "game/net/cOrder.h"

extern "C" {
int unitGetMoveStyle(cOrderUnit* owner);
int unitCanFireSelectedWeapon(cOrderUnit* owner);
}

enum eSwitch { SWITCH_OFF, SWITCH_ON };
cMoveToTargetOrder::cMoveToTargetOrder(cOrderUnit* owner, int kind, int value, s16 flags)
    : cOrder(owner, kind, flags), mMarkerState(value) {
    eSwitch on = SWITCH_ON;
    eSwitch off = SWITCH_OFF;
    mbUseStopDistance = on;
    mbAttackOnSight = off;
    mbPassingAttack = off;
    mbLinkable = true;
    if (unitGetMoveStyle(owner) != 1) {
        mbAttackOnSight = 0;
    } else {
        mbAttackOnSight = on;
    }
    f32 lastTime, delay;
    delay = mpOwner->getStaggerDelay();
    lastTime = mpOwner->mLastCombatTime;
    if (orderGetTime(this) - lastTime < 5.0f) {
        delay += 8.0f;
    }
    mfPhaseEnd = delay + orderGetTime(this);
}

bool cMoveToTargetOrder::update(f32 dt) {
    cCharacterMovementController* controller = mpOwner->getMoveController();
    if (mbPassingAttack == 0) {
        if (!mpOwner->isKindOf(&cAirVehicle::sClass)) {
            bool infoIsOne = mpOwner->getInfo()->mCanDoPassingAttacks == 1;
            if (infoIsOne) {
                if (mpActions) {
                    if (actionStackFindBottomAction(mpActions)->allowsPassingAttacks()) {
                        mbPassingAttack = 1;
                    }
                }
            }
        }
    }
    if (steerToTarget(controller, dt)) {
        return false;
    }
    sVector4 position;
    if (mTarget.mHasOffset) {
        targetRefResolvePosition(&mTarget, &position);
    } else {
        psCopyVec4(&position, targetRefGetPosition(&mTarget));
    }
    controller->turnTowardsPosition(&position);
    return onReachedTarget();
}

// a target that is gone (or hidden or destroyed) is let go
static inline bool isLive(cReflect* object) {
    return object && objectIsLive(reinterpret_cast<cObject*>(object));
}

bool cMoveToTargetOrder::steerToTarget(cMovementController* controller, f32) {
    onMoveUpdate();
    if (mTarget.mpObject) {
        if (!isLive(mTarget.mpObject)) {
            targetRefClear(&mTarget);
        }
    }
    if (mTarget.mSet && !holdsPosition()) {
        if (mbUseStopDistance) {
            sVector4 flat = psSub3(mpOwner->mPosition, controller->mGoal.mCurrentTarget);
            flat.y = 0.0f;
            f32 stop = controller->mStopDistance;
            if (psLengthSq3(&flat) <= stop * stop) {
                orderHeadForTarget(this, 0.0f, -1.0f);
            } else {
                orderHeadForTarget(this, -1.0f, -1.0f);
            }
        } else {
            orderHeadForTarget(this, mpOwner->getPatrolSpeed(), -1.0f);
        }
    }
    if (hasReachedTarget() && !holdsPosition()) {
        return false;
    }
    u32 count = 0;
    u32 blocked = 0;
    targetRefCountUnitsWithCloseTarget(&mTarget, controller, &count, &blocked);
    if (count > 1) {
        if (blocked > 1) {
            return false;
        }
        orderHeadForTarget(this, 0.0f, -1.0f);
    }
    return true;
}

bool cMoveToTargetOrder::hasReachedTarget() {
    bool result = false;
    if (!mTarget.mSet || mpOwner->getMoveController()->hasReachedGoal()) {
        result = true;
    }
    return result;
}

bool cBuildingGuardOrder::onIncomingProjectileMessage(cIncomingProjectileMessage* msg) {
    return orderIgnoreMessage(this, msg);
}

cBuildingGuardOrder::cBuildingGuardOrder(cOrderUnit* owner) : cGuardPositionOrder(owner, 0, 0, 0.0f) {}

bool cBuildingGuardOrder::update(f32 dt) {
    bool result = false;
    if (unitCanFireSelectedWeapon(mpOwner)) {
        result = cGuardPositionOrder::update(dt);
    }
    return result;
}

// the action list takes the new order in place of what it runs
static inline void replaceOrder(cActionStack* actions, cOrder* order) {
    actionStackPopAll(actions, actions);
    actionStackPushAction(actions, order);
}

// the order's action list (an inline read: loaded ahead of the call)
static inline cActionStack* actionsOf(const cBuildingGuardOrder* order) { return order->mpActions; }
// the owner was ordered to a unit of a player: its order list gets the order a building with a player takes
bool cBuildingGuardOrder::onPassengerEnteredMessage(cPassengerEnteredMessage* __restrict msg) {
    if (msg->mpObject == mpOwner) {
        cActionStack* actions = actionsOf(this);
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, msg->mpUnit)) {
            replaceOrder(actions, new cBuildingControlOrder(mpOwner, 0));
        }
    }
    return false;
}

void* cBuildingGuardOrder::getClassId() {
    return &gBuildingGuardOrderMsgClassId;
}

// is cBuildingGuardOrder's inline destructor (in the header); is cGuardOrder's inline destructor.
inline cGuardOrder::~cGuardOrder() {}
inline cGuardPositionOrder::~cGuardPositionOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself.
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// The message classes' type ids: the guard and id statics of each class (event_ids.h)
template <> inline s32 msgTypeId<cPassengerEnteredMessage>() { return getMsgTypeId(gPassengerEnteredMessageTypeIdGuard, gPassengerEnteredMessageTypeId); }
template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }

// the message class id and the handler nodes
cMsgClassId gBuildingGuardOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cBuildingGuardOrder, cPassengerEnteredMessage> sPassengerEnteredMessageNode(gBuildingGuardOrderMsgClassId, &cBuildingGuardOrder::onPassengerEnteredMessage);
static cMsgNode<cBuildingGuardOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gBuildingGuardOrderMsgClassId, &cBuildingGuardOrder::onIncomingProjectileMessage);
