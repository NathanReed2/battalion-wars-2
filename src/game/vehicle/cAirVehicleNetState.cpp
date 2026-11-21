// The air vehicle's network state (cAirVehicleNetState).
#include "game/cObject.h"
#include "game/cUnitAnimationCommand.h"
#include "game/cCharacter.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimatedModel.h"
#include "game/cUnitMovementCommand.h"
#include "game/cUnitObjectTable.h"
#include "game/cAirVehicle.h"
#include "game/cAirVehicleSounds.h"
#include "game/cPickup.h"
#include "game/sPickupBase.h"
#include "game/cWaterVehicle.h"
#include "game/cMovementController.h"
#include "game/cCharacterMovementController.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cAirVehicleRig.h"
#include "game/net/cHillSlideOrder.h"
#include "game/physics_calls.h"
#include "game/net/cOrderUnit.h"
#include "game/sControlOrder.h"
#include "game/cSurfaceVehicle.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cAnimatedModel.h"
#include "game/fastSqrt.h"
#include "game/cVehicle.h"
#include "game/sUnitScanQuery.h"
#include "game/cAirVehicleNetState.h"
#include "game/sQuaternion.h"
#include "game/net/cGame.h"
#include "game/net/cNetAirVehicleMotionMessage.h"
#include "game/net/cNetAirVehicleStateMessage.h"
#include "game/net/sAirMovementControl.h"
#include "game/cReflectionManager.h"
#include "game/cObjectId.h"
#include "game/msl_math_calls.h"
#include "game/cAirVehicleRigSetup.h"
#include "game/pathSearchKeys.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cUnitNetSender.h"
#include "game/cUnit.h"

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
}

extern "C" {
int unitIsActive(cUnit* unit);
}

static inline cAirVehicle* airOf(cUnit* unit) {
    return reinterpret_cast<cAirVehicle*>(unit);
}

// the unit seen through the table of all its virtuals (cOrderUnit)
static inline cOrderUnit* slotsOf(cUnit* unit) {
    return reinterpret_cast<cOrderUnit*>(unit);
}

// the axis after each one in Shoemake's quaternion from a matrix
struct sQuatNext {
    int mIndex[3];
};
template <class T> struct sQuatAxisCycle {
    static sQuatNext sNext;
};
template <class T> sQuatNext sQuatAxisCycle<T>::sNext = {{1, 2, 0}};

// square root by one Newton step on the reciprocal estimate, written into the caller's variable (0 for tiny inputs)
static inline void sqrtInto(f32& out, f32 x) {
    f32 three, half;
    f32 estimate;
    f32 square;
    half = 0.5f;
    three = 3.0f;
    if (x <= 1.24726e-37f) {
        out = 0.0f;
    } else {
        estimate = rsqrtEstimate(x);
        square = estimate * estimate;
        estimate = (three - square * x) * (estimate * half);
        out = x * (estimate >= 0.0f ? estimate : x);
    }
}

// the unit's own transform is told to the other machines: its rotation as a quaternion, the position and the velocity
void cAirVehicleNetState::sendMotion() {
    cNetAirVehicleMotionMessage message;
    f32 root;
    message.mObjectId = mpOwner->mObjectId;
    // the unit's matrix (rows mRight, mUp, mForward, mPosition) as m[4][4]; the rotation is taken out of it (row-vector
    // form, Shoemake)
    sVector4* rows = &mpOwner->mRight;
    const f32 (*m)[4] = reinterpret_cast<const f32 (*)[4]>(rows);
    psCopyVec4(&message.mPosition, m[3]);
    f32 trace = rows[0].x + rows[1].y + rows[2].z;
    if (trace > 0.0f) {
        f32 rootSq = 1.0f + trace;
        f32 s;
        sqrtInto(s, rootSq);
        message.mRotation[3] = s / 2.0f;
        root = 0.5f / s;
        message.mRotation[0] = (m[1][2] - m[2][1]) * root;
        message.mRotation[1] = (m[2][0] - m[0][2]) * root;
        message.mRotation[2] = (m[0][1] - m[1][0]) * root;
    } else {
        f32 q[4];
        sQuatNext next = sQuatAxisCycle<cAirVehicleNetState>::sNext;
        int i = 0;
        if (m[1][1] > m[0][0]) {
            i = 1;
        }
        if (m[2][2] > m[i][i]) {
            i = 2;
        }
        int j = next.mIndex[i];
        int k = next.mIndex[j];
        root = fastSqrtAssigned(1.0f + (m[i][i] - (m[j][j] + m[k][k])));
        q[i] = 0.5f * root;
        if (root != 0.0f) {
            root = 0.5f / root;
        }
        q[3] = (m[j][k] - m[k][j]) * root;
        q[j] = (m[i][j] + m[j][i]) * root;
        q[k] = (m[i][k] + m[k][i]) * root;
        message.mRotation[0] = q[0];
        message.mRotation[1] = q[1];
        message.mRotation[2] = q[2];
        message.mRotation[3] = q[3];
    }
    psCopyVec4(&message.mVelocity, mpOwner->getVelocity());
    if (gGame.mIsNetworkGame) {
        cNetObjectTable* messages = gGame.mpSession->mpMessages;
        msgQueueDispatch(messages, &message, cNetAirVehicleMotionMessage::typeId());
    }
}

// the unit's target (an object, or a float) and its state go to the other machines
void cAirVehicleNetState::sendState() {
    cUnit* unit = mpOwner;
    cNetAirVehicleStateMessage message;
    message.mObjectId = unit->mObjectId;
    message.mMode = unitIsActive(unit) ? mValueKind : 3;
    switch (mValueKind) {
    case 0:
        break;
    case 1: {
        cObjectHeader* header = cReflectionManager::get().findObject(reinterpret_cast<const cObjectId&>(mObjectId));
        cReflect* object = header ? static_cast<cReflect*>(header) : 0;
        if (object) {
            message.mTargetObjectId = static_cast<cUnit*>(object)->mObjectId;
        } else {
            message.mTargetObjectId = 0xFF;
        }
        break;
    }
    case 2:
        message.mElevation = mFloatValue;
        break;
    }
    message.mHealthStep = unitGetHealthSteps(mpOwner, 0xF);
    message.mbFiredThisFrame = mbFiredThisFrame;
    message.mbRolling = unit->mRemote ? airOf(unit)->mbRollStartedRecently : rollStartedRecently(airOf(unit)->mpFlightPhysics);
    stateFillMessageBytes(this, &message.mSlotTargetIds);
    message.mFlightState = slotsOf(unit)->getAirController()->mFlightState;
    if (gGame.mIsNetworkGame) {
        cNetObjectTable* messages = gGame.mpSession->mpMessages;
        msgQueueDispatch(messages, &message, cNetAirVehicleStateMessage::typeId());
    }
}

// deleting destructor: empty
cAirVehicleNetState::~cAirVehicleNetState() {
}
