// cRemoteSurfaceVehicleOrder: a cRemoteGroundUnitOrder behaviour that aims the unit's weapon and moves the unit along its curve, and its message handler.
#include "game/net/cRemoteSurfaceVehicleOrder.h"
#include "game/net/cNetSurfaceVehicleStateMessage.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/net/cDriveOffCarrierOrder.h"              // sSurfaceDriveState
#include "game/cSurfaceVehicle.h"
#include "game/net/cAttachedWeapon.h"
#include "game/cGroundProbe.h"
#include "game/cWaterVehicle.h"
#include "game/cWorld.h"                        // gWorld
#include "game/cCharacterMovementController.h"
#include "game/cMatrix4x4.h"                    // gIdentityMatrix
#include "game/cPhysicsObject.h"                // sMatrix
#include "game/kuju_ps.h"
#include "game/msl_math_calls.h"
#include "game/net/cRemoteGroundUnitOrder.h"
#include "game/cMovementController.h"
#include "game/cWeapon.h"

extern f32 gGameTime;                        // game time (seconds)
extern sVector4 gAxisZ;

extern "C" {
bool weaponTurnTowardObjectId(cAttachedWeapon* weapon, const cObjectId& target);   // (cWeapon)
class cWeapon;
void unitSetVelocity(cOrderUnit* unit, const sVector4* velocity);   // cUnit
void unitSetAcceleration(cOrderUnit* unit, const sVector4* value);      // cUnit: stores a vector
}

// the type id of a message class (the statics are the function-local ones of typeId())
template <class M> int msgTypeId();
template <> inline int msgTypeId<cNetGroundVehicleStateMessage>() { return cNetGroundVehicleStateMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cRemoteSurfaceVehicleOrder::cRemoteSurfaceVehicleOrder(cOrderUnit* owner, int kind) : cRemoteGroundUnitOrder(owner, kind) {
    psCopyVec4(&mLastClearPosition, &mpOwner->mPosition);
    mHeading = unitGetHeadingAngle(mpOwner);
}

// (a, b) turned by angle
static inline void turn(f32* a, f32* b, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    f32 first = *a;
    f32 second = *b;
    *a = cosine * first - sine * second;
    *b = sine * first + cosine * second;
}

// aims the unit's weapon at the lobby's target (an object, or the direction made from the elevation and yaw), then the base update
bool cRemoteSurfaceVehicleOrder::update(f32 time) {
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon) {
        if (mMode == 1) {
            cObjectId target = { mTargetId };
            weaponTurnTowardObjectId(weapon, target);
        } else {
            sVector4 aim;
            if (mMode == 2) {
                psCopyVec4(&aim, &gAxisZ);
                turn(&aim.y, &aim.z, mElevation);           // about x by the elevation
                turn(&aim.z, &aim.x, mAimYaw);           // about y by the yaw
            } else {
                psCopyVec4(&aim, &mpOwner->mForward);
            }
            psScaleVec4(&aim, &aim, 100.0f);
            psAddVec3(&aim, &aim, &weapon->mpMount->mPosition);
            sVector4 previous = mAimPoint;
            f32 x = previous.x + 0.04f * (aim.x - previous.x);
            f32 y = previous.y + 0.04f * (aim.y - previous.y);
            f32 z = previous.z + 0.04f * (aim.z - previous.z);
            mAimPoint.x = x;
            mAimPoint.y = y;
            mAimPoint.z = z;
            mAimPoint.w = previous.w;
            weaponTurnTowardPoint((cWeapon*)weapon, &mAimPoint);
        }
    }
    return cRemoteMovingUnitOrder::update(time);
}

void cRemoteSurfaceVehicleOrder::applySurfaceVehicleState(const cNetSurfaceVehicleStateMessage* msg) {
    applyState(msg);
    mAimYaw = msg->mAimYaw;
    applyWeaponTargets(&msg->mBytes);
    if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        sSurfaceDriveState* hit = mpOwner->getSurfaceController();
        if (hit) {
            hit->mbOnCarrier = msg->mbOnCarrier;
        }
    }
}

bool cRemoteSurfaceVehicleOrder::onNetGroundVehicleStateMessage(cNetGroundVehicleStateMessage* msg) {
    applySurfaceVehicleState(msg);
    return true;
}

// a matrix row copied
static inline void copyRow(sVector4* row, const void* from) {
    psCopyVec4(row, from);
}

// the identity through psSetIdentity44OneZero with its second pair zero first
// places the unit on the curve (the position when nothing blocks it, the heading from the turn range)
void cRemoteSurfaceVehicleOrder::followMotionCurve() {
    f32 now = gGameTime;
    sVector4 curvePosition = mCurve.positionAt(now);
    sVector4 velocity = mCurve.velocityAt(now);
    sVector4 acceleration = mCurve.accelerationAt(now);
    sVector4 position = curvePosition;
    cGroundProbe probe;
    psCopyVec4Pairs(probe.mStart, &position);
    probe.mStart.y = 0.5f + mpOwner->mPosition.y;
    bool onGround = true;
    if (mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        sSurfaceDriveState* hit = mpOwner->getSurfaceController();
        if (hit && hit->mbOnCarrier) {
            onGround = false;
        }
    }
    if (onGround) {
        if (mpOwner->isKindOf(&cWaterVehicle::sClass)) {
            position.y = gWorld->mWaterLevel;
        } else {
            position.y = probe.trace(0);
        }
    }
    if (isClear(&position)) {
        psCopyVec4(&mLastClearPosition, &position);
    }
    sMatrix placement;
    psSetIdentity44OneZero(&placement);
    mHeading = angleWrapTwoPi(mTurn.angleAt(now));
    f32 heading = mHeading;
    f32 cosine = cos(heading);
    f32 sine = sin(heading);
    placement.mRow[0].x = cosine;
    placement.mRow[0].y = 0.0f;
    placement.mRow[0].z = -sine;
    placement.mRow[0].w = 0.0f;
    copyRow(&placement.mRow[1], &gIdentityMatrix.m[1]);
    placement.mRow[2].x = sine;
    placement.mRow[2].y = 0.0f;
    placement.mRow[2].z = cosine;
    placement.mRow[2].w = 0.0f;
    psCopyVec4(&placement.mRow[3], &mLastClearPosition);
    moveSetPlacement(mpOwner->getMoveController(), &placement);
    cOrderUnit* owner = mpOwner;
    owner->getSurfaceController();
    unitSetVelocity(owner, &velocity);
    unitSetAcceleration(owner, &acceleration);
}

// keeps the unit still at its place (the heading of the last followMotionCurve)
void cRemoteSurfaceVehicleOrder::holdStill() {
    sMatrix placement;
    psSetIdentity44Pairs(placement);
    f32 heading = mHeading;
    f32 cosine = cos(heading);
    f32 sine = sin(heading);
    placement.mRow[0].x = cosine;
    placement.mRow[0].y = 0.0f;
    placement.mRow[0].z = -sine;
    placement.mRow[0].w = 0.0f;
    copyRow(&placement.mRow[1], &gIdentityMatrix.m[1]);
    placement.mRow[2].x = sine;
    placement.mRow[2].y = 0.0f;
    placement.mRow[2].z = cosine;
    placement.mRow[2].w = 0.0f;
    psCopyVec4(&placement.mRow[3], &mLastClearPosition);
    moveSetPlacement(mpOwner->getMoveController(), &placement);
    cOrderUnit* owner = mpOwner;
    owner->getSurfaceController();
    sVector4 still(0.0f, 0.0f, 0.0f, 0.0f);
    unitSetVelocity(owner, &still);
    unitSetAcceleration(owner, &still);
}

void* cRemoteSurfaceVehicleOrder::getClassId() {
    return &gRemoteSurfaceVehicleOrderMsgClassId;
}

int cRemoteSurfaceVehicleOrder::getOrderType() const {
    return 0x31;
}

// builds the handler list and the message node
cMsgClassId gRemoteSurfaceVehicleOrderMsgClassId(&gRemoteGroundUnitOrderMsgClassId);
static cMsgNode<cRemoteSurfaceVehicleOrder, cNetGroundVehicleStateMessage> sNetGroundVehicleStateMessageNode(gRemoteSurfaceVehicleOrderMsgClassId, &cRemoteSurfaceVehicleOrder::onNetGroundVehicleStateMessage);
