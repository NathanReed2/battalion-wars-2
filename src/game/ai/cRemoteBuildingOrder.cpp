// cRemoteBuildingOrder: a cRemoteOrder behaviour for a capture point, and its message handler.
#include "game/net/cRemoteBuildingOrder.h"
#include "game/msgQueue.h"
#include "game/net/cNetBuildingStateMessage.h"
#include "game/cScriptManager.h"
#include "game/cCapturePoint.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/script_calls.h"                  // capturePointSetFlagHeight
#include "game/net/cAttachedWeapon.h"
#include "game/gNoObject.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/cMatrix4x4.h"                    // gIdentityMatrix
#include "game/cPhysicsObject.h"                // sMatrix
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/msl_math_calls.h"
#include "game/cWeapon.h"
#include "game/fxMath.h"

extern sVector4 gAxisZ;

extern "C" {
class cWeapon;
bool weaponTurnTowardObjectId(cAttachedWeapon* weapon, const cObjectId& target);   // (cWeapon)
}

// the type id of a message class (the statics are the function-local ones of typeId())
template <class M> int msgTypeId();
template <> inline int msgTypeId<cNetBuildingStateMessage>() { return cNetBuildingStateMessage::typeId(); }

// the node takes its type id from the message class inside its constructor
template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

cRemoteBuildingOrder::cRemoteBuildingOrder(cOrderUnit* owner, int kind) : cRemoteOrder(owner, kind) {}

// (a, b) turned by angle
static inline void turn(f32* a, f32* b, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    f32 first = *a;
    f32 second = *b;
    *a = cosine * first - sine * second;
    *b = sine * first + cosine * second;
}

// a matrix row copied
static inline void copyRow(sVector4& row, const void* from) {
    psCopyVec4Pairs(row, from);
}

// aims the unit's weapon at the lobby's target (the direction made from the elevation and yaw, blended into mAimPoint,
// or an object) and marks the unit (0x20000); with mbFiring a weapon whose type has 0x2000 gets the target's id (none
// elevation mode, where a rotation by the elevation in the unit's frame is built and not used)
bool cRemoteBuildingOrder::update(f32) {
    f32 cosine;
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon) {
        if (mMode == 2) {
            sVector4 aim = gAxisZ;
            turn(&aim.y, &aim.z, mElevation);           // about x by the elevation
            turn(&aim.z, &aim.x, mAimYaw);           // about y by the yaw
            scaleInPlace(&aim, 100.0f);
            psAddVec3(&aim, &aim, &weapon->mpMount->mPosition);
            sVector4 previous = mAimPoint;
            f32 aimZ = aim.z;
            f32 x = previous.x + 0.04f * (aim.x - previous.x);
            f32 y = previous.y + 0.04f * (aim.y - previous.y);
            f32 z = previous.z + 0.04f * (aimZ - previous.z);
            mAimPoint.x = x;
            mAimPoint.y = y;
            mAimPoint.z = z;
            mAimPoint.w = previous.w;
            weaponTurnTowardPoint((cWeapon*)weapon, &mAimPoint);
            mpOwner->mFlags14 |= 0x20000;
        } else if (mMode == 1) {
            cObjectId target = { mTargetId };
            weaponTurnTowardObjectId(weapon, target);
            mpOwner->mFlags14 |= 0x20000;
        }
        if (mbFiring && (weapon->mpInfo->mFlagsF4 & 0x2000)) {
            s32 id = gNoObject[0];
            if (mMode == 1) {
                id = mTargetId;
            } else {
                sMatrix rotation;
                psSetIdentity44Pairs(rotation);
                f32 angle = -mElevation;
                copyRow(rotation.mRow[0], &gIdentityMatrix.m[0]);
                cosine = cos(angle);
                f32 sine = sin(angle);
                rotation.mRow[1].x = 0.0f;
                rotation.mRow[1].y = cosine;
                rotation.mRow[1].z = sine;
                rotation.mRow[1].w = 0.0f;
                rotation.mRow[2].x = 0.0f;
                rotation.mRow[2].y = -sine;
                rotation.mRow[2].z = cosine;
                rotation.mRow[2].w = 0.0f;
                sMatrix frame = *reinterpret_cast<sMatrix*>(&mpOwner->mRight);
                psCopyVec4Pairs(frame.mRow[3], &gOrigin);
                sMatrix aimed;
                matrixMultiply(&aimed, &rotation, &frame);
                psCopyVec4Pairs(aimed.mRow[3], &weapon->mMatrixPosition);
            }
            cObjectId target = { id };
            weapon->fireAtTarget(target);
        }
    }
    return false;
}

bool cRemoteBuildingOrder::onNetBuildingStateMessage(cNetBuildingStateMessage* msg) {
    applyState(msg);
    u8 flag = msg->mbCapturePoint;
    mAimYaw = msg->mYaw;
    if (flag) {
        capturePointSetFlagHeight(static_cast<cCapturePoint*>(static_cast<cReflect*>(mpOwner)), msg->mHolderArmy, msg->mFlagHeightPercent, 0);
    } else {
        applyWeaponTargets(&msg->mSlotTargetIds);
    }
    return true;
}

void* cRemoteBuildingOrder::getClassId() {
    return &gRemoteBuildingOrderMsgClassId;
}

cRemoteBuildingOrder::~cRemoteBuildingOrder() {}

// builds the handler list and the message node
cMsgClassId gRemoteBuildingOrderMsgClassId(&gRemoteOrderMsgClassId);
static cMsgNode<cRemoteBuildingOrder, cNetBuildingStateMessage> sNetBuildingStateMessageNode(gRemoteBuildingOrderMsgClassId, &cRemoteBuildingOrder::onNetBuildingStateMessage);
