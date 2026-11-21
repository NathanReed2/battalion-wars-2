// sQuatInterp (the rotation interpolation of a behaviour) and cRemoteAirVehicleOrder: a cRemoteMovingUnitOrder behaviour that moves its unit along a curve.
#include "game/net/cRemoteAirVehicleOrder.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/sAirMovementControl.h"
#include "game/net/event_ids.h"
#include "game/cUnit.h"
#include "game/cPhysicsObject.h"
#include "game/frame_time.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/scalar_ops.h"
#include "game/matToQuat.h"  // also the precompiled prefix of this file (game/matToQuat.pch)
#include "game/cAirVehicle.h"
#include "game/fxMath.h"

extern "C" {
void quaternionToRotationMatrix(sMatrix* out, const void* quaternion);
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
}

// the type id of a message class (the statics are the function-local ones of typeId())
template <class M> int msgTypeId();
template <> inline int msgTypeId<cNetAirVehicleMotionMessage>() { return cNetAirVehicleMotionMessage::typeId(); }
template <> inline int msgTypeId<const cNetAirVehicleStateMessage>() { return cNetAirVehicleStateMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

void sQuatInterp::set(const sQuaternion* from, const sQuaternion* to, f32 start, f32 end) {
    quaternionInterpInit(from, to, this);
    mStart = start;
    mEnd = end;
}

void sQuatInterp::sample(sQuaternion* out, f32 time) {
    f32 t = (time - mStart) / (mEnd - mStart);
    t = clampByNamedDifferences(t, 0.0f, 1.0f);
    quaternionInterpEvaluate(out, this, t);
}

static inline f32 gameSeconds() { return gGameTime; }

cRemoteAirVehicleOrder::cRemoteAirVehicleOrder(cOrderUnit* owner, int kind) : cRemoteMovingUnitOrder(owner, kind) {
    mTurn.mStart = -1.0f;
    mTurn.mEnd = -1.0f;
}

// places the unit on the curve now: the turn's rotation with the curve's position, then the curve's velocity; sets the
// unit's flags 0x60000
void cRemoteAirVehicleOrder::followMotionCurve() {
    sQuaternion rotation;
    sMatrix placement;
    psSetIdentity44Pairs(placement);
    f32 time = gameSeconds();
    mTurn.sample(&rotation, time);
    quaternionToRotationMatrix(&placement, &rotation);
    sVector4 position = mCurve.positionAt(time);
    psCopyVec4(&placement.mRow[3], &position);
    reinterpret_cast<cUnit*>(mpOwner)->setPlacement(&placement);
    sVector4 velocity = mCurve.velocityAt(time);
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(mpOwner), &velocity);
    mpOwner->mFlags14 |= 0x60000;
}

void cRemoteAirVehicleOrder::holdStill() {}

// x limited to hi
static inline f32 minDifference(f32 x, f32 hi) {
    f32 d = hi - x;
    return d >= 0.0f ? x : hi;
}

// the order's unit (an inline: the matrix's owner is loaded again, after the two copies)
static inline cOrderUnit* ownerOf(const cRemoteAirVehicleOrder* order) {
    return order->mpOwner;
}

// the unit's transform from the other machine: from where the unit is now (on the running curve and turn, else its
// position, mRect and the rotation of its rows: Shoemake's quaternion from a matrix, as the sender makes it) a new curve to the
// message's position and velocity and a new turn to its rotation, over 1.5 x mMessageInterval from now
#pragma opt_lifetimes off
bool cRemoteAirVehicleOrder::onNetAirVehicleMotionMessage(cNetAirVehicleMotionMessage* msg) {
    sVector4 position;
    sVector4 velocity;
    sQuaternion rotation;
    f32 now = gGameTime;
    mWindowEnd = 1.5f * mMessageInterval + now;
    if (now >= mWindowStart) {
        f32 time = minDifference(now, 1.5f * mMessageInterval + mWindowStart);
        sVector4 at = mCurve.positionAt(time);
        psCopyVec4(&position, &at);
        sVector4 speed = mCurve.velocityAt(time);
        psCopyVec4(&velocity, &speed);
        mTurn.sample(&rotation, time);
    } else {
        psCopyVec4(&position, &mpOwner->mPosition);
        psCopyVec4(&velocity, &mpOwner->mRect);
        matToQuat(&rotation.x, &ownerOf(this)->mRight);
    }
    mCurve.fit(now, mWindowEnd, position, velocity, reinterpret_cast<const sVector4&>(msg->mPosition),
               reinterpret_cast<const sVector4&>(msg->mVelocity));
    mTurn.set(&rotation, reinterpret_cast<const sQuaternion*>(msg->mRotation), now, mWindowEnd);
    mWindowStart = now;
    mbMotionReceived = 1;
    return false;
}
#pragma opt_lifetimes reset

// the message is const (cMsgNode<..., const M>): only a const-pointee parameter's loads rise above the owner's byte store
bool cRemoteAirVehicleOrder::onNetAirVehicleStateMessage(const cNetAirVehicleStateMessage* message) {
    cOrderUnit* owner = mpOwner;
    applyState(message);
    applyWeaponTargets(&message->mSlotTargetIds);
    reinterpret_cast<cAirVehicle*>(owner)->mbRollStartedRecently = message->mbRolling;
    owner->getAirController()->mFlightState = message->mFlightState;
    return true;
}

void* cRemoteAirVehicleOrder::getClassId() {
    return &gRemoteAirVehicleOrderMsgClassId;
}

// builds the handler list and the two message nodes
cMsgClassId gRemoteAirVehicleOrderMsgClassId(&gRemoteMovingUnitOrderMsgClassId);
static cMsgNode<cRemoteAirVehicleOrder, cNetAirVehicleMotionMessage> sNetAirVehicleMotionMessageNode(gRemoteAirVehicleOrderMsgClassId, &cRemoteAirVehicleOrder::onNetAirVehicleMotionMessage);
static cMsgNode<cRemoteAirVehicleOrder, const cNetAirVehicleStateMessage> sNetAirVehicleStateMessageNode(gRemoteAirVehicleOrderMsgClassId, &cRemoteAirVehicleOrder::onNetAirVehicleStateMessage);
