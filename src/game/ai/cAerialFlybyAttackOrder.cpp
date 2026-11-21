// An attack run of the aerial attack order: cAerialFlybyAttackOrder (constructor, state switch, the second state, message handler, destructor,
// class list and message node) and the first state.
#include "game/net/cAerialFlybyAttackOrder.h"
#include "game/net/cAerialManoeuvreOrder.h"
#include "game/net/cAerialManoeuvreOrderMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/cMsgNode.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPathWorld.h"
#include "game/net/cGame.h"
#include "game/cAirVehicle.h"
#include "game/sAirVehicleBase.h"
#include "game/cCapturePoint.h"
#include "game/cAirVehicleController.h"
#include "game/fastSqrt.h"
#include "game/sProjectileBase.h"
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/vec_ops.h"
#include "game/cCubicCurve.h"

template <class V> static inline V sumOf(const V& a, const V& b) { return psAdd3(a, b); }
template <class V> static inline V negatedPairs(const V& v) { return psNeg3Pairs(v); }
template <class V> static inline V scaledXyFirst(const V& a, f32 s) { return psScale4XyFirst(a, s); }
template <class V> static inline void scaleInPlace(V& v, f32 s) { psScaleVec4InPlace(&v, s); }

// x limited to hi
static inline f32 clampIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d >= 0.0f) {
        hi = x;
    }
    d = hi - lo;
    if (d < 0.0f) {
        hi = lo;
    }
    return hi;
}

// x raised to at least lo
static inline f32 maxDifference(f32 x, f32 lo) {
    f32 d = x - lo;
    return d >= 0.0f ? x : lo;
}

// v / |v|, or zero when |v| is (nearly) zero
static inline void normalizeOrZeroKeep(sVector4& v) {
    f32 length = vecLength(&v);
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        v.x = v.x * inverse;
        v.y = v.y * inverse;
        v.z = v.z * inverse;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

static inline void normalizeOrZero(sVector4& v) {
    f32 length = vecLength(&v);
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        v.x = v.x * inverse;
        v.y = v.y * inverse;
        v.z = v.z * inverse;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

static inline f32 cosine(f32 angle) { return (f32)cos(angle); }

// the heading turned about y by the angle
static inline void turnXZ(sVector4& v, f32 angle) {
    f32 s = (f32)sin(angle);
    f32 c = cosine(angle);
    f32 x = v.x;
    f32 z = v.z;
    v.z = c * z - s * x;
    v.x = s * z + c * x;
}

// whether the point 3 x heading from the unit is on a free tile
static inline int probeTile(cOrderUnit* owner, const sVector4& heading) {
    sVector4 reach = scaledXyFirst(heading, 3.0f);
    sVector4 probe = sumOf(owner->mPosition, reach);
    return pathWorldTestTileFlag4(gGame.mpPathWorld, &probe);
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

// the base destructors are inline here: the destructor below has their bodies in place
inline cTargetOrder::~cTargetOrder() {}
inline cAerialAttackOrder::~cAerialAttackOrder() {}

cAerialFlybyAttackOrder::cAerialFlybyAttackOrder(cOrderUnit* owner, int kind, cReflect* target, f32 time) : cAerialAttackOrder(owner, kind, target, time) {
    mRunState = 0;
    mOverTarget = 0;
    mNewLeg = 1;
}

// msg is const: its load gets an alias of its own and rises above the prologue saves
// the same handler as cAerialAttackOrder's
bool cAerialFlybyAttackOrder::onMessage(const cAerialManoeuvreOrderMessage* msg) {
    if (msg->mTimeLimit < 4.0f) {
        cActionStack* actions = mpActions;
        cOrder* order = new cAerialManoeuvreOrder(mpOwner, 5, msg->mManoeuvre, &msg->mPosition, msg->mManoeuvreId, msg->mTimeLimit);
        actionStackPushAction(actions, order);
    }
    return false;
}

bool cAerialFlybyAttackOrder::update(f32) {
    switch (mRunState) {
    case 0:
        return aerialFlybyAttackUpdateRun(this);
    case 1:
        return aerialFlybyFlyOut(this);
    }
    return false;
}

// the approach (state 0): without a target (a capture point's parent target is cleared too), after the time or when
// the target was ineffective for too long the order ends; a capture point within the weapon's reach (+30) is given up; the
// aircraft flies to the target at the target's height (raised by its data's offset unless it is an air vehicle), climbing a quarter
// of the height difference (within +-1); arrived, it turns away (aerialFlybyPickFlyOutPoint), for a falling bomb only once it has left again
extern "C" bool aerialFlybyAttackUpdateRun(cAerialFlybyAttackOrder* order) {
    sVector4 destination;
    cAttachedWeapon* weapon = unitSelectWeapon(order->mpOwner, 1);
    if (!orderRefreshWeaponTarget(order)) {
        cReflect* parentTarget = order->mpBelow->mTarget.mpObject;
        if (parentTarget && parentTarget->isKindOf(&cCapturePoint::sClass)) {
            targetRefClear(&order->mpBelow->mTarget);
        }
        return order->endWithReason("Ending AerialFlybyAttack, no targets");
    }
    if (weapon && !bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(weapon->mpInfo->mpBulletType))) {
        bool elapsed = order->mEndTime <= orderGetTime(order);
        if (elapsed) {
            return order->endWithReason("Ending AerialFlybyAttack, timer elapsed");
        }
    }
    if (order->mFutileTime > 3.0f) {
        static_cast<cTargetOrder*>(order->mpBelow)->mFutileTime = order->mFutileTime;
        return order->endWithReason("Attacked Ineffective Target for too long, aborting.");
    }
    if (weapon && order->mTarget.mpObject && order->mTarget.mpObject->isKindOf(&cCapturePoint::sClass)) {
        sVector4 toUnit = psSub3Pairs(order->mpOwner->mPosition, *targetRefGetPosition(&order->mTarget));
        if (lengthSqXZ(toUnit) < (30.0f + weapon->mpInfo->mMaxRange) * (30.0f + weapon->mpInfo->mMaxRange)) {
            targetRefClear(&order->mTarget);
            targetRefClear(&order->mpBelow->mTarget);
            return false;
        }
    }
    cReflect* target;
    sAirMovementControl* aircraft = order->mpOwner->getAirController();
    destination = *targetRefGetPosition(&order->mTarget);
    target = order->mTarget.mpObject;
    f32 height = targetRefGetPosition(&order->mTarget)->y;
    f32 flying = height + aircraft->mpFlightPhysics->mpBlock->mpData->mMinHAT;
    f32 climb;
    if (target->isKindOf(&cAirVehicle::sClass)) {
        climb = height - order->mpOwner->mPosition.y;
    } else {
        climb = flying - order->mpOwner->mPosition.y;
    }
    if (weapon) {
        aerialAttackTryFire(order, weapon, target);
    }
    int arrived = aircraft->hasReachedGoal();
    if (!arrived || order->mNewLeg) {
        f32 speed;
        if (weapon) {
            speed = maxDifference(weapon->mpInfo->mMinRange, 10.0f);
        } else {
            speed = 10.0f;
        }
        sAirFlightParams* data = aircraft->mpFlightPhysics->mpBlock->mpData;
        aircraft->goToPosition(&destination, 1, 1, 0, 0, speed, data->mForwardMaxSpeed, data->mMaxRotnRate, 0.0f);
        arrived = aircraft->hasReachedGoal();
        order->mNewLeg = 0;
    }
    if (arrived) {
        aircraft->stop();
        reinterpret_cast<cAirVehicleController*>(aircraft)->clearInputs(0);
    }
    climb *= 0.25f;
    reinterpret_cast<cAirVehicleController*>(aircraft)->setClimb(clampIf(climb, -1.0f, 1.0f));
    if (bulletFallsAtEndOfLife(reinterpret_cast<sProjectileBase*>(unitSelectWeapon(order->mpOwner, 1)->mpInfo->mpBulletType))) {
        if (arrived) {
            order->mOverTarget = 1;
        }
        if (order->mOverTarget && !arrived) {
            order->mRunState = 1;
            order->mOverTarget = 0;
            aerialFlybyPickFlyOutPoint(order);
        }
    } else if (arrived) {
        order->mRunState = 1;
        aerialFlybyPickFlyOutPoint(order);
    }
    return false;
}

// -v
static inline sVector4 operator-(const sVector4& v) {
    return negatedPairs(v);
}

// the order's fly-out point, heading from the unit
static inline void setFlyOutPoint(cAerialFlybyAttackOrder* order, const sVector4& heading) {
    sVector4 point = sumOf(order->mpOwner->mPosition, heading);
    psCopyVec4(&order->mFlyOutPoint, &point);
}

// the fly-out point: the target's right (or its opposite, toward the unit's facing) on the ground plane, turned by
// up to +-30 degrees at random, flyOutDist long; turned by 10 degrees more until 3 x the heading is on a free tile (36 tries)
extern "C" void aerialFlybyPickFlyOutPoint(cAerialFlybyAttackOrder* order) {
    cOrderUnit* owner = order->mpOwner;
    owner->getAirController();
    sVector4 heading = static_cast<cOrderUnit*>(order->mTarget.mpObject)->mRight;
    heading.y = 0.0f;
    sVector4 facing = order->mpOwner->mForward;
    facing.y = 0.0f;
    normalizeOrZeroKeep(heading);
    normalizeOrZero(facing);
    if (psDot3(&heading, &facing) < 0.0f) {
        sVector4 away = -heading;
        psCopyVec4(&heading, &away);
    }
    turnXZ(heading, randomFloatBelow(1.0471976f) - 0.5235988f);
    scaleInPlace(heading, reinterpret_cast<cAirVehicle*>(owner)->mBase->flyOutDist);
    for (int tries = 0; !probeTile(order->mpOwner, heading) && tries < 36; tries++) {
        turnXZ(heading, 0.17453292f);
    }
    setFlyOutPoint(order, heading);
}

extern "C" bool aerialFlybyFlyOut(cAerialFlybyAttackOrder* order) {
    sAirMovementControl* aircraft = order->mpOwner->getAirController();
    sAirFlightParams* data = aircraft->mpFlightPhysics->mpBlock->mpData;
    aircraft->goToPosition(&order->mFlyOutPoint, 1, 1, 0, 0, 20.0f, data->mForwardMaxSpeed, data->mMaxRotnRate, 0.0f);
    if (aircraft->hasReachedGoal()) {
        order->mRunState = 0;
        order->mNewLeg = 1;
    }
    return false;
}

void* cAerialFlybyAttackOrder::getClassId() {
    return &gAerialFlybyAttackOrderMsgClassId;
}

cAerialFlybyAttackOrder::~cAerialFlybyAttackOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialFlybyAttackOrderMsgClassId(&gAerialAttackOrderMsgClassId);
static cMsgNode<cAerialFlybyAttackOrder, const cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gAerialFlybyAttackOrderMsgClassId, &cAerialFlybyAttackOrder::onMessage);
