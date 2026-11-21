// An attack run of the aerial attack order: cAerialStrafeAttackOrder (constructor, message handler, destructor, class list and message node).
// The update flies the strafe run.
#include "game/net/cAerialStrafeAttackOrder.h"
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
#include "game/frame_time.h"
#include "game/kuju_ps.h"
#include "game/cCubicCurve.h"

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

cAerialStrafeAttackOrder::cAerialStrafeAttackOrder(cOrderUnit* owner, int kind, cReflect* target, f32 time) : cAerialAttackOrder(owner, kind, target, time) {
    mSide = STRAFE_NONE;
    mStrafeChangeTimer = 0.0f;
}

// msg is const: its load gets an alias of its own and rises above the prologue saves
// the same handler as cAerialAttackOrder's
bool cAerialStrafeAttackOrder::onMessage(const cAerialManoeuvreOrderMessage* msg) {
    if (msg->mTimeLimit < 4.0f) {
        cActionStack* actions = mpActions;
        cOrder* order = new cAerialManoeuvreOrder(mpOwner, 5, msg->mManoeuvre, &msg->mPosition, msg->mManoeuvreId, msg->mTimeLimit);
        actionStackPushAction(actions, order);
    }
    return false;
}

// the strafe run: without a target (a capture point's parent target is cleared too), after the time or when the
// target was ineffective for too long the order ends; the aircraft flies at the target until maxStrafeAttackRange (a capture
// point: twice the unit's model radius, reached it is given up); there the forward input follows the distance between the
// strafe ranges (backing off below 0.2 of it, closing in above 0.8), the strafe side (mSide) changes
// after strafeChangeTime x 0.9-1.1, and the climb follows the target's height
bool cAerialStrafeAttackOrder::update(f32) {
    if (!orderRefreshWeaponTarget(this)) {
        cReflect* parentTarget = mpBelow->mTarget.mpObject;
        if (parentTarget && parentTarget->isKindOf(&cCapturePoint::sClass)) {
            targetRefClear(&mpBelow->mTarget);
        }
        return endWithReason("Ending AerialStrafeAttack, no targets");
    }
    bool elapsed = mEndTime <= orderGetTime(this);
    if (elapsed) {
        return endWithReason("Ending AerialStrafeAttack, timer elapsed");
    }
    if (mFutileTime > 3.0f) {
        static_cast<cTargetOrder*>(mpBelow)->mFutileTime = mFutileTime;
        return endWithReason("Attacked Ineffective Target for too long, aborting.");
    }
    cReflect* target;
    cOrderUnit* owner = mpOwner;
    sAirMovementControl* aircraft = owner->getAirController();
    sVector4 destination = *targetRefGetPosition(&mTarget);
    target = mTarget.mpObject;
    sVector4 toTarget = psSub3Pairs(mpOwner->mPosition, destination);
    f32 range = reinterpret_cast<cAirVehicle*>(owner)->mBase->maxStrafeAttackRange;
    f32 distanceSq = psLengthSq3(&toTarget);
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
        f32 span = base->maxStrafeAttackRange - base->minStrafeAttackRange;
        f32 forward = 0.0f;
        f32 position = (psSqrtNewton(distanceSq) - base->minStrafeAttackRange) / span;
        if (position < 0.2f) {
            forward = minDifference(-1.0f + maxDifference(position, 0.0f) / 0.2f, -0.1f);
        } else if (position > 0.8f) {
            forward = maxDifference(1.0f - (1.0f - minDifference(position, 1.0f)) / 0.2f, 0.1f);
        }
        reinterpret_cast<cAirVehicleController*>(aircraft)->setForward(forward);
        f32 strafe = 0.0f;
        switch (mSide) {
        case STRAFE_RIGHT:
            strafe = reinterpret_cast<cAirVehicle*>(owner)->mBase->strafeFactor;
            break;
        case STRAFE_LEFT:
            strafe = -reinterpret_cast<cAirVehicle*>(owner)->mBase->strafeFactor;
            break;
        case STRAFE_NONE:
            strafe = 0.0f;
            break;
        }
        reinterpret_cast<cAirVehicleController*>(aircraft)->setStrafe(strafe);
        aerialAttackTryFire(this, unitSelectWeapon(mpOwner, 1), mTarget.mpObject);
        f32 dt = gFrameTime;
        mStrafeChangeTimer -= dt;
        if (mStrafeChangeTimer < 0.0f) {
            switch (mSide) {
            case STRAFE_NONE: {
                mSide = randomFloatBelow(1.0f) < 0.5f ? STRAFE_LEFT : STRAFE_RIGHT;
                sAirVehicleBase* tuning = reinterpret_cast<cAirVehicle*>(owner)->mBase;
                mStrafeChangeTimer = tuning->strafeChangeTime * (0.9f + randomFloatBelow(0.2f));
                break;
            }
            case STRAFE_RIGHT:
            case STRAFE_LEFT: {
                mSide = STRAFE_NONE;
                sAirVehicleBase* tuning = reinterpret_cast<cAirVehicle*>(owner)->mBase;
                mStrafeChangeTimer = tuning->strafeChangeTime * (0.9f + randomFloatBelow(0.2f));
                break;
            }
            }
        }
        f32 climb;
        if (target->isKindOf(&cAirVehicle::sClass)) {
            climb = destination.y - mpOwner->mPosition.y;
            climb *= 0.25f;
            climb = clampIf(climb, -1.0f, 1.0f);
        } else {
            sAirFlightParams* heights = aircraft->mpFlightPhysics->mpBlock->mpData;
            f32 height = mpOwner->mPosition.y;
            if (height < destination.y + heights->mMinHAT) {
                climb = 1.0f;
            } else {
                climb = destination.y + heights->mMaxHAT - height >= 0.0f ? 0.0f : -1.0f;
            }
        }
        reinterpret_cast<cAirVehicleController*>(aircraft)->setClimb(climb);
    }
    return false;
}

void* cAerialStrafeAttackOrder::getClassId() {
    return &gAerialStrafeAttackOrderMsgClassId;
}

cAerialStrafeAttackOrder::~cAerialStrafeAttackOrder() {}

// the order's handler list and its message node
cMsgClassId gAerialStrafeAttackOrderMsgClassId(&gAerialAttackOrderMsgClassId);
static cMsgNode<cAerialStrafeAttackOrder, const cAerialManoeuvreOrderMessage> sAerialManoeuvreOrderMessageNode(gAerialStrafeAttackOrderMsgClassId, &cAerialStrafeAttackOrder::onMessage);
