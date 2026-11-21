// cRemoteGroundUnitOrder: a cRemoteMovingUnitOrder behaviour that moves its unit along a curve, and its message handler.
#include "game/net/cRemoteGroundUnitOrder.h"
#include "game/net/cNetMotionMessage.h"
#include "game/net/cOrderUnit.h"
#include "game/cAnimatedModel.h"
#include "game/sPathObstacleProbe.h"
#include "game/sCollideGroups.h"
#include "game/cWorld.h"                        // gWorld
#include "game/kuju_ps.h"
#include "game/cMovementController.h"

extern f32 gGameTime;                        // game time (seconds)
extern const f32 kThreeHalfPi;                  // 3 pi / 2 (shared constant of cSurfaceVehicleController)

// the type id of a message class (the statics are the function-local ones of typeId())
template <class M> int msgTypeId();
template <> inline int msgTypeId<cNetMotionMessage>() { return cNetMotionMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

extern "C" void turnRangeSetFromHeadings(sTurnRange* range, int, f32 from, f32 fromTime, f32 to, f32 toTime) {
    from = angleWrapTwoPi(from);
    to = angleWrapTwoPi(to);
    f32 difference;
    if ((to > kThreeHalfPi && from < 1.5707964f) || (from > kThreeHalfPi && to < 1.5707964f)) {
        // one near 0, the other near 2 pi: compare them shifted by pi
        f32 shiftedFrom = angleWrapTwoPi(3.1415927f + from);
        difference = shiftedFrom - angleWrapTwoPi(3.1415927f + to);
    } else {
        difference = from - to;
    }
    bool descending = difference > 0.0f;
    if (!descending) {
        while (to < from) {
            to += 6.2831855f;
        }
    } else {
        while (to > from) {
            to -= 6.2831855f;
        }
    }
    range->mFrom = from;
    range->mFromTime = fromTime;
    range->mTo = to;
    range->mToTime = toTime;
}

extern "C" f32 angleWrapTwoPi(f32 x) {
    if (x < 0.0f) {
        while (x < 0.0f) {
            x += 6.2831855f;
        }
    } else {
        while (x >= 6.2831855f) {
            x -= 6.2831855f;
        }
    }
    return x;
}

cRemoteGroundUnitOrder::cRemoteGroundUnitOrder(cOrderUnit* owner, int kind) : cRemoteMovingUnitOrder(owner, kind) {}

void cRemoteGroundUnitOrder::applyRemoteMotion(const sVector4* position, const sVector4* velocity, f32 yaw) {
    f32 now = gGameTime;
    mWindowEnd = now + 1.5f * mMessageInterval;
    refitMotionCurve(position, velocity, 0, yaw);
    mWindowStart = gGameTime;
    mbMotionReceived = 1;
}

// __restrict on msg: its loads leave the stores to this (75.25 -> 92.3)
bool cRemoteGroundUnitOrder::onNetMotionMessage(cNetMotionMessage* __restrict msg) {
    f32 now = gGameTime;
    mWindowEnd = now + 1.5f * mMessageInterval;
    sVector4 position(msg->mPosition.x, msg->mPosition.y, msg->mPosition.z, 1.0f);
    sVector4 velocity(msg->mVelocity.x, msg->mVelocity.y, msg->mVelocity.z, 1.0f);
    refitMotionCurve(&position, &velocity, 0, msg->mHeading);
    mWindowStart = gGameTime;
    mbMotionReceived = 1;
    return true;
}

// refits the curve from the unit's state (or the curve at the time) to the given state and turns to the heading
void cRemoteGroundUnitOrder::refitMotionCurve(const sVector4* position, const sVector4* velocity, int, f32 yaw) {
    f32 now = gGameTime;
    sVector4 fromPosition;
    sVector4 fromVelocity;
    f32 heading;
    if (now >= mWindowStart) {
        f32 end = mWindowStart + 1.5f * mMessageInterval;
        f32 d = end - now;
        f32 time = d >= 0.0f ? now : end;
        sVector4 curvePosition = mCurve.positionAt(time);
        psCopyVec4(&fromPosition, &curvePosition);
        sVector4 curveVelocity = mCurve.velocityAt(time);
        psCopyVec4(&fromVelocity, &curveVelocity);
        heading = angleWrapTwoPi(mTurn.angleAt(time));
    } else {
        psCopyVec4(&fromPosition, &mpOwner->mPosition);
        psCopyVec4(&fromVelocity, &mpOwner->mRect);
        heading = unitGetHeadingAngle(mpOwner);
    }
    mCurve.fit(now, mWindowEnd, fromPosition, fromVelocity, *position, *velocity);
    bool rising = mTurn.mFrom < yaw;
    turnRangeSetFromHeadings(&mTurn, rising, heading, now, yaw, mWindowEnd);
}

bool cRemoteGroundUnitOrder::isClear(const sVector4* position) {
    sPathObstacleProbe record;
    f32 radius = mpOwner->getModel()->mBoundingRadius;
    radius *= 0.8f;
    sphereRecordInit(&record, mpOwner, position, radius);
    worldQuerySphere(gWorld, &record.mPosition, COL_SOLID | COL_BACKGROUND, sphereQueryCountPathObstacles, &record, 3);
    return record.mObstacleCount == 0;
}

void* cRemoteGroundUnitOrder::getClassId() {
    return &gRemoteGroundUnitOrderMsgClassId;
}

// builds the handler list and the message node
cMsgClassId gRemoteGroundUnitOrderMsgClassId(&gRemoteMovingUnitOrderMsgClassId);
static cMsgNode<cRemoteGroundUnitOrder, cNetMotionMessage> sNetMotionMessageNode(gRemoteGroundUnitOrderMsgClassId, &cRemoteGroundUnitOrder::onNetMotionMessage);
