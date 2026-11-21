// The ground vehicle's network state and the other state callbacks of cSurfaceVehicleController.
#include "game/sControlOrder.h"
#include "game/cMovingUnit.h"
#include "game/cGroundVehicleController.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cGroundVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/cSceneRenderer.h"
#include "game/cGroundVehicleNetState.h"
#include "game/net/cGame.h"
#include "game/net/cNetGroundVehicleStateMessage.h"
#include "game/pathSearchKeys.h"
#include "game/cMovementController.h"
#include "game/cWeapon.h"
#include "game/cTroop.h"

// ---- vector helpers (paired singles) ----

extern f32 gFrameTime;                        // the time of one frame
inline f32 lengthSquaredXZ(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);       // cMovementController: the controller's current order
}

// ---- the state callbacks of the movement state machine ----

#define MOVE_FLAGS 0x700                        // moveWatchGetFlags's bits 0x100 .. 0x400

// ---- cGroundVehicleNetState ----

// |x| as a float
static inline f32 absDouble(f32 x) {
    return __fabs(x);
}

void cGroundVehicleNetState::sendState() {
    cNetGroundVehicleStateMessage message;
    unitStateFillMessage(this, &message);
    if (gGame.mIsNetworkGame) {
        message.dispatch(gGame.mpSession->mpMessages);
    }
}

cGroundVehicleNetState::~cGroundVehicleNetState() {
}

void cSurfaceVehicleController::state4Enter() {
}

void cSurfaceVehicleController::state4Update() {
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerDebugDrawLeg(this);
}

void cSurfaceVehicleController::state4Decide() {
}

void cSurfaceVehicleController::state4Exit() {
    if (hasReachedGoal()) {
        steerSeekStopped(this);
    } else {
        steerSeekMoving(this);
    }
}

int cSurfaceVehicleController::wantsForward() {
    return !wantsReverse();
}

void cSurfaceVehicleController::state1Enter() {
    moveWatchClearCounters(&mMoveWatch);
}

void cSurfaceVehicleController::state1Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerProbeTerrainBehind(this);
}

void cSurfaceVehicleController::state1Decide() {
    if (wantsForward()) {
        mStateId = 0;
    }
    sMoveWatch* block = &mMoveWatch;
    if (!moveIsCurrentOrderTravel(this) || moveWatchCountersExceeded(block) || (moveWatchGetFlags(block) & MOVE_FLAGS)) {
        mStateId = 0;
    }
}

void cSurfaceVehicleController::state1Exit() {
    if (hasReachedGoal()) {
        steerSeekStopped(this);
    } else {
        steerSeekTarget(this, 0);
    }
}

void cSurfaceVehicleController::state2Enter() {
    moveWatchReset(&mMoveWatch);
}

void cSurfaceVehicleController::state2Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerProbeTerrainBehind(this);
}

void cSurfaceVehicleController::state2Decide() {
    if (moveWatchGetFlags(&mMoveWatch) & MOVE_FLAGS) {
        moveEndCurrentOrder(this, 1);
        mStateId = 0;
    }
    sMoveWatch* block = &mMoveWatch;
    f32 frame = gFrameTime;
    moveWatchAccumulate(block, mpUnit->mSpeed * frame);
    if (moveWatchIsExpired(block) || (moveWatchGetFlags(block) & MOVE_FLAGS)) {
        mStateId = 0;
    }
}

void cSurfaceVehicleController::state2Exit() {
    if (hasReachedGoal()) {
        steerSeekStopped(this);
    } else {
        steerSeekTarget(this, 0);
    }
}

void cSurfaceVehicleController::state6Enter() {
}

void cSurfaceVehicleController::state6Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerDebugDrawLeg(this);
}

void cSurfaceVehicleController::state6Decide() {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order) {
        switch (order->mKind) {                 // only the move order (kind 2) is handled
        case 2: {
            sMoveWatch* block = &mMoveWatch;
            u32 flags = moveWatchGetFlags(block);
            if (moveWatchCountersExceeded(block) || (flags & MOVE_FLAGS)) {
                if (flags & 0x200) {
                    mStateId = 2;
                    return;
                }
                if (flags & 0x100) {
                    if (mbHadSteerTarget) {
                        if (mCrossTrackDistance < 3.0f) {
                            return;
                        }
                    } else {
                        mStateId = 7;
                        return;
                    }
                } else {
                    mStateId = 2;
                    return;
                }
            }
            if (mbFollowOrderLeg) {
                mStateId = 5;
                return;
            }
            if (!mbInsideSceneryCluster) {
                mStateId = 0;
                return;
            }
            if (mpUnit->getPhysicsController()->getParams()->mPhysicsParams->mSteeringMode == 1) {
                if (wantsReverse()) {
                    mStateId = 1;
                }
            } else if (wantsReverse2()) {
                mStateId = 3;
            }
            break;
        }
        }
    }
}

void cSurfaceVehicleController::state6Exit() {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order && isTravelOrder(order)) {
        if (hasReachedGoal()) {
            steerSeekStopped(this);
        } else {
            steerSeekTarget(this, 1);
        }
        steerKeepBelowLimit(this);
    } else {
        mWantedSpeed = 0.0f;
    }
}

int cSurfaceVehicleController::wantsReverse() {
    int moving = 1;
    if (!(absDouble(mHeadingX) > 0.1f) && (absDouble(mHeadingZ) > 0.1f) == 0) {
        moving = 0;
    }
    if (moving) {
        f32 z = mpUnit->mForward.z;
        sVectorXZ forward;
        forward.x = mpUnit->mForward.x;
        forward.z = z;
        return forward.x * mHeadingX + forward.z * mHeadingZ < 0.0f;
    }
    return 0;
}

// the same code as wantsReverse
int cSurfaceVehicleController::wantsReverse2() {
    int moving = 1;
    if (!(absDouble(mHeadingX) > 0.1f) && (absDouble(mHeadingZ) > 0.1f) == 0) {
        moving = 0;
    }
    if (moving) {
        f32 z = mpUnit->mForward.z;
        sVectorXZ forward;
        forward.x = mpUnit->mForward.x;
        forward.z = z;
        return forward.x * mHeadingX + forward.z * mHeadingZ < 0.0f;
    }
    return 0;
}

void cSurfaceVehicleController::state0Enter() {
    moveWatchClearCounters(&mMoveWatch);
}

void cSurfaceVehicleController::state0Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerDebugDrawLeg(this);
    mpUnit->isKindOf(&cGroundVehicle::sClass);
}

void cSurfaceVehicleController::state0Decide() {
    if (mGoal.mSpeed < 0.01f && mGoal.mbFaceDestination != 0) {
        mStateId = 3;
        return;
    }
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order) {
        switch (order->mKind) {                 // only the move order (kind 2) is handled
        case 2: {
            sMoveWatch* block = &mMoveWatch;
            u32 flags = moveWatchGetFlags(block);
            if (moveWatchCountersExceeded(block)) {
                switch (moveWatchNextStep(block)) {
                case 2:
                    if ((mpUnit->mDrawFlags & 1) == 0) {
                        mStateId = 12;
                        return;
                    }
                case 0:
                    if (mpUnit->isKindOf(&cGroundVehicle::sClass)) {
                        mStateId = 2;
                        return;
                    }
                    break;
                case 1:
                    moveEndCurrentOrder(this, 1);
                    return;
                case 3:                         // a fourth state, not used by the move order
                    break;
                }
            }
            if (flags & MOVE_FLAGS) {
                if (flags & 0x200) {
                    mStateId = 2;
                    return;
                }
                if (flags & 0x100) {
                    if (mbHadSteerTarget) {
                        if (mCrossTrackDistance < 3.0f) {
                            return;
                        }
                    } else {
                        mStateId = 7;
                        return;
                    }
                } else {
                    mStateId = 2;
                    return;
                }
            }
            if (mbFollowOrderLeg) {
                mStateId = 5;
                return;
            }
            if (mbInsideSceneryCluster) {
                mStateId = 6;
                return;
            }
            if (mpUnit->getPhysicsController()->getParams()->mPhysicsParams->mSteeringMode == 1) {
                if (wantsReverse()) {
                    mStateId = 1;
                }
            } else if (wantsReverse2()) {
                mStateId = 3;
            }
            break;
        }
        }
    }
}

// leaving the idle state for a travel order
void cSurfaceVehicleController::state0Exit() {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order && isTravelOrder(order)) {
        if (order->mbShortened) {
            sVector4 target;
            sOrderPath* path = &order->mPath;
            int count = path->mCount;
            sPathItem* last;
            if (count == 0) {
                last = 0;
            } else {
                last = &path->mItems[count - 1];
            }
            pathItemGetPosition(last, &target, 0);
            if (lengthSquaredXZ(psSub3Pairs(target, mpUnit->mPosition)) < 144.0f) {
                mWantedSpeed = 0.0f;
                return;
            }
        }
        if (hasReachedGoal()) {
            steerSeekStopped(this);
        } else {
            steerSeekTarget(this, 1);
        }
        steerKeepBelowLimit(this);
        if (steerIsNearlyAtRest(this)) {
            moveStopOrEndOrder(this);
        }
    } else {
        mWantedSpeed = 0.0f;
    }
}

// a 0.0 constant no function reads
extern const f32 kGroundNetStateZero;
__declspec(export) const f32 kGroundNetStateZero = 0.0f;

void cSurfaceVehicleController::state12Enter() {
    mMoveWatch.mStuckTime = 0.0f;
}

void cSurfaceVehicleController::state12Update() {
}

void cSurfaceVehicleController::state12Decide() {
    f32 frame = gFrameTime;
    mMoveWatch.mStuckTime += frame;
    if (mMoveWatch.mStuckTime > 15.0f) {
        mStateId = 0;
    }
}

void cSurfaceVehicleController::state12Exit() {
    sMoveWatch* block = &mMoveWatch;
    if (block->mStuckTime < 15.0f) {
        cMovingUnit* unit = mpUnit;
        sMatrix placement;
        placement.mRow[0] = unit->mRight;
        placement.mRow[1] = unit->mUp;
        placement.mRow[2] = unit->mForward;
        placement.mRow[3] = unit->mPosition;
        f32 elapsed;
        f32 radius = unit->getModel()->mBoundingRadius;
        if (!isSphereVisible(&placement.mRow[3], 1, radius)) {
            elapsed = block->mStuckTime;
            f32 speed = unit->getPhysicsController()->getParams()->attackSpeed;
            if (moveFindClearPositionAlongOrder(this, &placement.mRow[3], radius, elapsed * speed)) {
                moveSetPlacement(this, &placement);
                moveWatchClearCounters(block);
                mStateId = 0;
            }
        } else {
            mStateId = 0;
            block->mStuckTime += 30.0f;
        }
    }
}

int cSurfaceVehicleController::wantsForward2() {
    return !wantsReverse2();
}

void cSurfaceVehicleController::state3Enter() {
}

void cSurfaceVehicleController::state3Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerDebugDrawLeg(this);
}

void cSurfaceVehicleController::state3Decide() {
    if (mGoal.mSpeed < 0.01f && mGoal.mbFaceDestination != 0) {
        return;
    }
    if (!moveIsCurrentOrderTravel(this) || wantsForward2()) {
        mStateId = 0;
    }
}

void cSurfaceVehicleController::state3Exit() {
    steerFaceTarget(this);
}
