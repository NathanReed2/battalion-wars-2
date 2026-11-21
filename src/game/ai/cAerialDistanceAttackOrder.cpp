// A bombing run of the aerial attack order: cAerialDistanceAttackOrder (constructor, message handler, destructor, class list and message node).
// The update flies the distance attack.
#include "game/net/cAerialDistanceAttackOrder.h"
#include "game/net/cAerialManoeuvreOrder.h"
#include "game/net/cAerialManoeuvreOrderMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cMsgNode.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cAirVehicle.h"
#include "game/sAirVehicleBase.h"
#include "game/cCapturePoint.h"
#include "game/cAnimatedModel.h"
#include "game/cAirVehicleController.h"
#include "game/fastSqrt.h"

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

static inline f32 minDifference(f32 x, f32 hi) {
    f32 d = hi - x;
    return d >= 0.0f ? x : hi;
}

// x raised to at least lo
static inline f32 maxDifference(f32 x, f32 lo) {
    f32 d = x - lo;
    return d >= 0.0f ? x : lo;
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

cAerialDistanceAttackOrder::cAerialDistanceAttackOrder(cOrderUnit* owner, int kind, cReflect* target, f32 time) : cAerialAttackOrder(owner, kind, target, time) {}

// msg is const: its load gets an alias of its own and rises above the prologue saves
// the same handler as cAerialAttackOrder's
bool cAerialDistanceAttackOrder::onMessage(const cAerialManoeuvreOrderMessage* msg) {
    if (msg->mTimeLimit < 4.0f) {
        cActionStack* actions = mpActions;
        cOrder* order = new cAerialManoeuvreOrder(mpOwner, 5, msg->mManoeuvre, &msg->mPosition, msg->mManoeuvreId, msg->mTimeLimit);
        actionStackPushAction(actions, order);
    }
    return false;
}

// the distance attack: without a target (a capture point's parent target is cleared too), after the time or when
// the target was ineffective for too long the order ends; the aircraft flies at the target until maxDistAttackRange (a capture
// point: twice the unit's model radius, reached it is given up); there the forward input follows the distance between the
// attack ranges (backing off below 0.2 of it, closing in above 0.8), an air vehicle target's height difference sets the climb,
// and the weapon fires when it fits
bool cAerialDistanceAttackOrder::update(f32) {
    cOrderUnit* owner = mpOwner;
    sAirMovementControl* aircraft = owner->getAirController();
    if (!orderRefreshWeaponTarget(this)) {
        cReflect* parentTarget = mpBelow->mTarget.mpObject;
        if (parentTarget && parentTarget->isKindOf(&cCapturePoint::sClass)) {
            targetRefClear(&mpBelow->mTarget);
        }
        return endWithReason("Ending AerialDistanceAttack, no targets");
    }
    bool elapsed = mEndTime <= orderGetTime(this);
    if (elapsed) {
        return endWithReason("Ending AerialDistanceAttack, timer elapsed");
    }
    if (mFutileTime > 3.0f) {
        static_cast<cTargetOrder*>(mpBelow)->mFutileTime = mFutileTime;
        return endWithReason("Attacked Ineffective Target for too long, aborting.");
    }
    sVector4 destination = *targetRefGetPosition(&mTarget);
    cReflect* target = mTarget.mpObject;
    f32 range = reinterpret_cast<cAirVehicle*>(owner)->mBase->maxDistAttackRange;
    if (target && target->isKindOf(&cCapturePoint::sClass)) {
        cAnimatedModel* model = mpOwner->getModel();
        range = 2.0f * model->mBoundingRadius;
    }
    sAirFlightParams* data = aircraft->mpFlightPhysics->mpBlock->mpData;
    aircraft->goToPosition(&destination, 1, 1, 0, 0, range, data->mForwardMaxSpeed, data->mMaxRotnRate, 0.0f);
    if (aircraft->hasReachedGoal()) {
        if (target && target->isKindOf(&cCapturePoint::sClass)) {
            targetRefClear(&mTarget);
            targetRefClear(&mpBelow->mTarget);
            return false;
        }
        sAirVehicleBase* base = reinterpret_cast<cAirVehicle*>(owner)->mBase;
        f32 distanceSq = aircraft->mLastDistanceSq;
        f32 span = base->maxDistAttackRange - base->minDistAttackRange;
        f32 forward = 0.0f;
        f32 position = (psSqrtNewton(distanceSq) - base->minDistAttackRange) / span;
        if (position < 0.2f) {
            forward = minDifference(-1.0f + maxDifference(position, 0.0f) / 0.2f, -0.1f);
        } else if (position > 0.8f) {
            forward = maxDifference(1.0f - (1.0f - minDifference(position, 1.0f)) / 0.2f, 0.1f);
        }
        reinterpret_cast<cAirVehicleController*>(aircraft)->setForward(forward);
        if (target->isKindOf(&cAirVehicle::sClass)) {
            f32 climb = destination.y - mpOwner->mPosition.y;
            climb *= 0.25f;
            climb = clampIf(climb, -1.0f, 1.0f);
            reinterpret_cast<cAirVehicleController*>(aircraft)->setClimb(climb);
        }
        aerialAttackTryFire(this, unitSelectWeapon(mpOwner, 1), mTarget.mpObject);
    }
    return false;
}

void* cAerialDistanceAttackOrder::getClassId() {
    return &gAerialDistanceAttackOrderMsgClassId;
}

cAerialDistanceAttackOrder::~cAerialDistanceAttackOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialDistanceAttackOrderMsgClassId(&gAerialAttackOrderMsgClassId);
static cMsgNode<cAerialDistanceAttackOrder, const cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gAerialDistanceAttackOrderMsgClassId, &cAerialDistanceAttackOrder::onMessage);
