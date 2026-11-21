// cOccupyCapturePointOrder: a troop's behaviour at a capture point, and its message handler list.
#include "game/net/cMsgNode.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/net/cOccupyCapturePointOrder.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/net/cPushMessage.h"
#include "game/net/cAttackOrder.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sUnitProfile.h"
#include "game/net/event_calls.h"
#include "game/net/event_ids.h"
#include "game/cCapturePoint.h"
#include "game/cCapturePointBase.h"
#include "game/cReflectionManager.h"
#include "game/findObject.h"
#include "game/cTroop.h"
#include "game/cMatrix4x4.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/kuju_ps.h"
#include "game/net/relation_calls.h"
#include "game/net/cEnterCapturePointOrder.h"
#include "game/unit_inlines.h"
#include "game/net/cHillSlideOrder.h"
#include "game/net/sTargetRef.h"
#include "game/cCharacter.h"
#include "game/cUnitCarrier.h"

extern u32 kCapturePointRaiseAnimations[8];                             // the animation of each kind of capture point

extern "C" {
f32 weaponTableGetLongestRange(void* weapons);
void* unitGetMovement(cOrderUnit* entity);
void* unitGetAnimation(cOrderUnit* entity);
void* unitGetWeapons(cOrderUnit* entity);
void unitSetMovePlacement(void* block, const cMatrix4x4* matrix);
cAttackOrder* __ct__12cAttackOrderFP10cOrderUnitiP8cReflectPC8sVector4(void* self, cOrderUnit* unit, int kind, cOrderUnit* target, const sVector4* position);  // the constructor of cAttackOrder
}

// the unit's position (cPhysicsObject::mPosition)
static inline const sVector4& positionOf(const cOrderUnit* unit) {
    return unit->mPosition;
}

static inline cOrderUnit* asUnit(cObjectHeader* object) {
    return object ? static_cast<cOrderUnit*>(object) : 0;
}

cOccupyCapturePointOrder::cOccupyCapturePointOrder(cOrderUnit* owner, cOrderUnit* target) : cOccupySeatOrder(owner, target) {
    reinterpret_cast<cCharacter*>(owner)->mbShowWeaponModel = 0;
    mfPhaseEnd = 1.0f + orderGetTime(this);
}

// the phase's time has come
static inline bool isPhaseOver(cOrder* order) {
    return order->mfPhaseEnd <= orderGetTime(order);
}

bool cOccupyCapturePointOrder::update(f32 time) {
    cOccupySeatOrder::update(time);
    if (mPosted) {
        return true;
    }
    playCaptureAnimation();
    s32 seat = mpOwner->mSeatIndex;
    if (seat != -1) {
        cMatrix4x4 seatMatrix;
        mpTarget->getSeats()->getSeatMatrix(seat, &seatMatrix);
        unitSetMovePlacement(unitGetMovement(mpOwner), &seatMatrix);
        if (isPhaseOver(this)) {
            mpOwner->queueVoice(15);
            mfPhaseEnd = 1.0f + orderGetTime(this);
        }
    }
    return false;
}

void cOccupyCapturePointOrder::playCaptureAnimation() {
    if (mpOwner->isKindOf(&cTroop::sClass)) {
        if (mpTarget->isKindOf(&cCapturePoint::sClass)) {
            cCapturePoint* point = static_cast<cCapturePoint*>(static_cast<cReflect*>(mpTarget));
            u32 kind = point->getCapturePointBase()->mRaiseAnimType;
            unitPlayAnimation(unitGetAnimation(mpOwner), kCapturePointRaiseAnimations[kind]);
        }
    }
}

// a virtual of cCapturePoint, defined in this file so that cCapturePoint.h
// (included by seven other units) gains no inline body
cCapturePointBase* cCapturePoint::getCapturePointBase() {
    return mBase;
}

void cOccupyCapturePointOrder::noteEnemy(int, int, cOrderUnit*, int) {}

bool cOccupyCapturePointOrder::onMessage(cPushMessage* __restrict msg) {
    cOrderUnit* owner = mpOwner;
    f32 amount = msg->mStrength;
    f32 rate = owner->getMass() * owner->getTypeData()->mJumpHeight;
    amount /= rate;
    engage(0, amount, 1);
    return false;
}

bool cOccupyCapturePointOrder::onMessage(cIncomingProjectileMessage* msg) {
    engage(asUnit(cReflectionManager::get().findObject(msg->mObjectId)), 0.0f, 0);
    return false;
}

bool cOccupyCapturePointOrder::onMessage(cEnemyNotificationMessage* msg) {
    return false;
}

void cOccupyCapturePointOrder::engage(cOrderUnit* object, f32 time, bool flag) {
    cActionStack* actions;
    cAttackOrder* attack;
    cOrderUnit* carrier;
    cObjectId carrierId;
    carrierId.mValue = mpOwner->mContainerId;
    cObjectHeader* header = cReflectionManager::get().findObject(carrierId);
    if (header) {
        carrier = static_cast<cOrderUnit*>(header);
    } else {
        carrier = 0;
    }
    if (carrier && unitIsCommandedByLocalPlayer(gPlayerControllers, carrier)) {
        if (reinterpret_cast<cUnitCarrier*>(carrier)->mpPlayerPassenger == reinterpret_cast<cUnit*>(mpOwner) || carrier->getPassengerCount() == 1) {
            return;
        }
    }
    actions = mpActions;
    sVector4 away;
    psNeg3(&away, mpOwner->mForward);
    cExitCarrierMessage event(&away.x, time, flag, 0.0f, 1);
    event.send(queueOf(mpOwner));
    mPosted = 1;
    cEnterCapturePointOrder* order = new cEnterCapturePointOrder(mpOwner, 0, mpTarget, mTarget.radius());
    actionStackReplaceWith(actions, order);
    if (object) {
        if (!unitOwnersAreAllied(reinterpret_cast<cNetObject*>(mpOwner), reinterpret_cast<cNetObject*>(object))) {
            f32 range = weaponTableGetLongestRange(unitGetWeapons(mpOwner));
            sVector4 delta = psSub3Pairs(positionOf(mpOwner), positionOf(object));
            if (delta.x * delta.x + delta.z * delta.z < range * range) {
                attack = (cAttackOrder*)actionHeapAlloc(0xC0);
                if (attack) {
                    attack = __ct__12cAttackOrderFP10cOrderUnitiP8cReflectPC8sVector4(attack, mpOwner, 0, object, 0);
                }
                // the position read from the member: mpOwner is loaded again after the virtual call
                targetRefSetPosition(&attack->mTarget50, &mpOwner->mPosition, mpOwner->getInfo()->mDefensiveRadius);
                actionStackPushAction(actions, attack);
            }
        }
    }
}

void cOccupyCapturePointOrder::onReplaced() {
    sVector4 away;
    psNeg3(&away, mpOwner->mForward);
    cExitCarrierMessage event(&away.x, 0.0f, 0, 0.0f, 1);
    event.send(queueOf(mpOwner));
    mPosted = 1;
}

bool cOccupyCapturePointOrder::onMessage(cMissionEndMessage* msg) {
    sVector4 away;
    psNeg3(&away, mpOwner->mForward);
    cExitCarrierMessage event(&away.x, 0.0f, 0, 0.0f, 1);
    event.send(queueOf(mpOwner));
    mPosted = 1;
    msg->cMissionEndMessage::dispatch(queueOf(mpOwner));
    return false;
}

int cOccupyCapturePointOrder::getMarkerState() const {
    return 0x10;
}

void* cOccupyCapturePointOrder::getClassId() {
    return &gOccupyCapturePointOrderMsgClassId;
}

int cOccupyCapturePointOrder::getOrderType() const {
    return 0x10;
}

cOccupyCapturePointOrder::~cOccupyCapturePointOrder() {}

// The type id of message class M (a specialisation per class, below).
template <class M>
s32 msgTypeId();

// The node form that takes its type id from M itself (as cGroupMessageQueue's nodes).
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

template <> inline s32 msgTypeId<cIncomingProjectileMessage>() { return getEventTypeId(gIncomingProjectileMessageTypeIdGuard, gIncomingProjectileMessageTypeId); }
template <> inline s32 msgTypeId<cPushMessage>() { return getEventTypeId(gPushMessageTypeIdGuard, gPushMessageTypeId); }
template <> inline s32 msgTypeId<cEnemyNotificationMessage>() { return getEventTypeId(gEnemyNotificationMessageTypeIdGuard, gEnemyNotificationMessageTypeId); }
template <> inline s32 msgTypeId<cMissionEndMessage>() { return cMissionEndMessage::typeId(); }

// the handler list and its 4 message nodes
cMsgClassId gOccupyCapturePointOrderMsgClassId(&gOccupySeatOrderMsgClassId);
static cMsgNode<cOccupyCapturePointOrder, cIncomingProjectileMessage> sIncomingProjectileMessageNode(gOccupyCapturePointOrderMsgClassId, &cOccupyCapturePointOrder::onMessage);
static cMsgNode<cOccupyCapturePointOrder, cPushMessage> sPushMessageNode(gOccupyCapturePointOrderMsgClassId, &cOccupyCapturePointOrder::onMessage);
static cMsgNode<cOccupyCapturePointOrder, cEnemyNotificationMessage> sEnemyNotificationMessageNode(gOccupyCapturePointOrderMsgClassId, &cOccupyCapturePointOrder::onMessage);
static cMsgNode<cOccupyCapturePointOrder, cMissionEndMessage> sMissionEndMessageNode(gOccupyCapturePointOrderMsgClassId, &cOccupyCapturePointOrder::onMessage);
