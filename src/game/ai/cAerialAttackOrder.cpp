// The aerial attack order cAerialAttackOrder (a bombing run on a target object) with the destructor and small virtuals of its base
// cTargetOrder, and the static initialiser that registers the order's one message handler.
#include "game/cUnitObjectTable.h"
#include "game/cObject.h"
#include "game/net/cAerialAttackOrder.h"
#include "game/net/cAerialManoeuvreOrder.h"
#include "game/net/cAerialManoeuvreOrderMessage.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cMsgNode.h"
#include "game/cLevelSettings.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/net/cActionStack.h"
#include "game/net/cAerialFlybyAttackOrder.h"
#include "game/net/cAerialStrafeAttackOrder.h"
#include "game/net/cAerialDistanceAttackOrder.h"
#include "game/net/sAirMovementControl.h"
#include "game/cAirVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/sAirVehicleBase.h"
#include "game/cCapturePoint.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cAirVehicleController.h"
#include "game/sProjectileBase.h"
#include "game/msl_math_calls.h"
#include "game/sVector2.h"
#include "game/vec_ops.h"
#include "game/cCubicCurve.h"
#include "game/fxMath.h"

extern f32 gFrameTime;                        // one frame (1/60 s)
extern sVector4 gZeroVector4;

extern "C" {
int weaponIsEffectiveAgainstTarget(cAttachedWeapon* weapon, cReflect* target);
bool weaponLeadTargetAimPoint(cAttachedWeapon* weapon, cReflect* target, sVector4* aimPoint, int flag);
int weaponCanHitTarget(cAttachedWeapon* weapon, cReflect* target, const sMatrix* muzzle, int useMuzzle);
}

// the type id of the message class cAerialManoeuvreOrderMessage (the statics live with the sender)
extern s8 gAerialManoeuvreOrderMessageTypeIdGuard;
extern s32 gAerialManoeuvreOrderMessageTypeId;

template <class M> s32 msgTypeId();
template <> inline s32 msgTypeId<cAerialManoeuvreOrderMessage>() { return getMsgTypeId(gAerialManoeuvreOrderMessageTypeIdGuard, gAerialManoeuvreOrderMessageTypeId); }
template <> inline s32 msgTypeId<const cAerialManoeuvreOrderMessage>() { return msgTypeId<cAerialManoeuvreOrderMessage>(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

// the order has a second target: a radius or an object
static inline bool hasSecondTarget(const cTargetOrder* order) {
    bool set = true;
    if (!(order->mTarget50.mReachRadius > 0.0f) && order->mTarget50.mpObject == 0) {
        set = false;
    }
    return set;
}

// the unit's icon is 0x61 (the bomber's)
static inline bool hasIcon61(cOrderUnit* unit) {
    return unit->getInfo()->unitIcon == 0x61;
}

cAerialAttackOrder::cAerialAttackOrder(cOrderUnit* owner, int kind, cReflect* target, f32 time) : cTargetOrder(owner, kind, target) {
    mEndTime = time + orderGetTime(this);
}

inline cTargetOrder::~cTargetOrder() {}

// msg is const: its load gets an alias of its own and rises above the prologue saves
// a message from far enough away starts the order cAerialManoeuvreOrder
bool cAerialAttackOrder::onMessage(const cAerialManoeuvreOrderMessage* msg) {
    if (msg->mTimeLimit < 4.0f) {
        cActionStack* actions = mpActions;
        cOrder* order = new cAerialManoeuvreOrder(mpOwner, 5, msg->mManoeuvre, &msg->mPosition, msg->mManoeuvreId, msg->mTimeLimit);
        actionStackPushAction(actions, order);
    }
    return false;
}

bool cAerialAttackOrder::update(f32) {
    if (!orderRefreshWeaponTarget(this)) {
        return endWithReason("Ending AerialAttack, no targets left");
    }
    if (mFutileTime > 3.0f) {
        return endWithReason("Attacked Ineffective Target for too long, aborting.");
    }
    orderStartNextAttackRun(this);
    return false;
}

extern "C" bool orderRefreshWeaponTarget(cAerialAttackOrder* order) {
    order->mpOwner->getMoveController();
    cAttachedWeapon* weapon = unitSelectWeapon(order->mpOwner, 1);
    order->refreshTarget(unitGetObjectTable(order->mpOwner), weapon);
    bool usable = false;
    if (order->mTarget.mpObject) {
        if (objectIsLive(reinterpret_cast<cObject*>(order->mTarget.mpObject))) {
            usable = true;
        }
    }
    return usable;
}

sActionData* cAerialAttackOrder::getActionData() const {
    if (actionStackGetBottomAction(mpActions) != this) {
        int kind = actionStackGetBottomAction(mpActions)->getOrderType();
        if (kind == 1 || kind == 2 || kind == 9 || kind == 0x2B) {
            return 0;
        }
    }
    sVector4 toUnit = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    if (lengthSqXZ(toUnit) > 3600.0f) {
        return gLevelSettings->getActionData(4, 1);
    }
    return gLevelSettings->getActionData(4, 0);
}

// whether the order fires the weapon at the target now: never at a capture point or on the ground; a target the
// weapon (or the selected weapon) is not effective against counts the order's ineffective time up; within both of the
// weapon's distances (on the ground plane for a falling bomb), when the weapon can hit it and the aim fits (the bomber's
// heading and pitch, a falling bomb's reach or the unit's own test), the weapon fires at it
extern "C" bool aerialAttackTryFire(cAerialAttackOrder* order, cAttachedWeapon* weapon, cReflect* target) {
    cOrderUnit* owner = order->mpOwner;
    if (!weapon || !target || target->isKindOf(&cCapturePoint::sClass)
        || reinterpret_cast<cAirVehicleController*>(owner->getAirController())->isGroundState()) {
        return false;
    }
    if (!hasSecondTarget(order) && target->isKindOf(&cUnit::sClass)) {
        cAttachedWeapon* selected = unitSelectWeapon(order->mpOwner, 1);
        if (!weaponIsEffectiveAgainstTarget(weapon, target)
            || (weapon != selected && !weaponIsEffectiveAgainstTarget(selected, target))) {
            f32 frame = gFrameTime;
            order->mFutileTime += frame;
        }
    }
    sVector4 aim;
    weaponLeadTargetAimPoint(weapon, target, &aim, 1);
    sVector4 toAim = psSub3(aim, order->mpOwner->mPosition);
    if (bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(weapon->mpInfo->mpBulletType))) {
        toAim.y = 0.0f;
    }
    f32 distanceSq = psLengthSq3(&toAim);
    bool inReach = distanceSq < weapon->mpInfo->mMaxRange * weapon->mpInfo->mMaxRange;
    bool inSecondReach = distanceSq < weapon->mpInfo->mOptimumRange * weapon->mpInfo->mOptimumRange;
    bool fired = false;
    if (inReach && inSecondReach) {
        fired = false;
        if (weapon && weaponCanHitTarget(weapon, order->mTarget.mpObject, 0, 0)) {
            fired = true;
        }
        if (fired) {
            int aimed;
            if (hasIcon61(order->mpOwner)) {
                aimed = bomberAimAtPoint(order, weapon, &aim);
            } else if (bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(weapon->mpInfo->mpBulletType))) {
                aimed = orderIsPositionInWeaponReach(order, &aim);
            } else {
                aimed = reinterpret_cast<cUnit*>(order->mpOwner)->turnWeaponToTarget(reinterpret_cast<cWorldObject*>(order->mTarget.mpObject));
            }
            if (aimed) {
                if (hasIcon61(order->mpOwner)) {
                    cObjectIdRef id;
                    id.mValue = static_cast<cOrderUnit*>(order->mTarget.mpObject)->mId;
                    weapon->fireShot(id, &toAim);
                } else {
                    cObjectIdRef id;
                    id.mValue = static_cast<cOrderUnit*>(order->mTarget.mpObject)->mId;
                    weapon->fireShot(id, &gZeroVector4);
                }
            }
        }
    }
    return fired;
}

extern "C" bool orderIsPositionInWeaponReach(cAerialAttackOrder* order, const sVector4* position) {
    sVector4 toPosition = psSub3(*position, order->mpOwner->mPosition);
    toPosition.y = 0.0f;
    f32 distance = vecLength(&toPosition);
    return distance < unitSelectWeapon(order->mpOwner, 1)->mpInfo->mpBulletType->mBombDropDistance;
}

// the bomber's aim: the heading from the weapon's node to the aim point within 60 degrees of the unit's yaw
// gives the unit its pitch (flag 8 in mAirFlags); true when the yaw and then the pitch differences are under the weapon's
// tolerance
extern "C" bool bomberAimAtPoint(cAerialAttackOrder* order, cAttachedWeapon* weapon, sVector4* aim) {
    sVector4 direction = psSub3(*aim, weapon->mpNode->mPosition);
    cAirVehicle* vehicle = reinterpret_cast<cAirVehicle*>(order->mpOwner);
    sVector2 turn;
    turn.y = (f32)atan2(direction.x, direction.z) - vehicle->mFlightAngles.y;
    turn.y = fmod(turn.y, 6.2831855f);
    if (__fabsf(turn.y) < 1.0471976f) {
        f32 length = vecLength(&direction);
        if (length) {
            if (length > 0.000001f) {
                f32 inverse = 1.0f / length;
                direction.x = direction.x * inverse;
                direction.y = direction.y * inverse;
                direction.z = direction.z * inverse;
            } else {
                direction.z = 0.0f;
                direction.y = 0.0f;
                direction.x = 0.0f;
            }
            vehicle->mAimPitch = -mathAsinClamped(direction.y);
            vehicle->mAirFlags |= 8;
        }
        if (turn.y < weapon->mpInfo->mMinFireAngle) {
            turn.x = vehicle->mAimPitch - vehicle->mFlightAngles.x;
            turn.x = fmod(turn.x, 6.2831855f);
            if (__fabsf(turn.x) < weapon->mpInfo->mMinFireAngle) {
                return true;
            }
        }
    }
    return false;
}

// the next attack run, for a unit target only: a flyby, strafe or distance attack by the base's probabilities,
// lasting the base's attackModeChangeTime x 0.9 .. 1.1; it takes over the order's position and flag
extern "C" void orderStartNextAttackRun(cAerialAttackOrder* order) {
    cActionStack* actions;
    sAirVehicleBase* base;
    cOrderUnit* owner = order->mpOwner;
    actions = order->mpActions;
    base = reinterpret_cast<cAirVehicle*>(owner)->mBase;
    f32 time = base->attackModeChangeTime * (0.9f + randomFloatBelow(0.2f));
    if (order->mTarget.mpObject->isKindOf(&cUnit::sClass)) {
        cReflect* target = order->mTarget.mpObject;
        f32 pick = randomFloatBelow(1.0f);
        cTargetOrder* run;
        if (pick < reinterpret_cast<cAirVehicle*>(owner)->mBase->flyByAttackProb) {
            run = new cAerialFlybyAttackOrder(order->mpOwner, 0, target, time);
        } else if (pick - reinterpret_cast<cAirVehicle*>(owner)->mBase->flyByAttackProb
                   < reinterpret_cast<cAirVehicle*>(owner)->mBase->strafeAttackProb) {
            run = new cAerialStrafeAttackOrder(order->mpOwner, 0, target, time);
        } else {
            run = new cAerialDistanceAttackOrder(order->mpOwner, 0, target, time);
        }
        psCopyVec4HiFirst(&run->mTargetStartPosition, &order->mTargetStartPosition);
        run->mbRetargeted = order->mbRetargeted;
        actionStackPushAction(actions, run);
    }
}

int cTargetOrder::getLinkGroup() {
    return 0;
}

bool cTargetOrder::isPlayerCommanded() {
    return mbCommanded;
}

int cTargetOrder::getOrderType() const {
    return 4;
}

void* cAerialAttackOrder::getClassId() {
    return &gAerialAttackOrderMsgClassId;
}

cAerialAttackOrder::~cAerialAttackOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialAttackOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cAerialAttackOrder, const cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gAerialAttackOrderMsgClassId, &cAerialAttackOrder::onMessage);
