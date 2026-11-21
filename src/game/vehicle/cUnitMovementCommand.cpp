// The unit movement commands (cUnitMovementCommand: work on the unit's movement controller).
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
#include "game/net/sAirMovementControl.h"
#include "game/cReflectionManager.h"
#include "game/cObjectId.h"
#include "game/msl_math_calls.h"
#include "game/cAirVehicleRigSetup.h"
#include "game/pathSearchKeys.h"

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
int unitHasLocalPlayer(cUnit* unit);
}

// the unit's controllers: the movement controller (cMovementController) and the animation controller
static inline cMovementController* moveController(cUnit* unit) {
    return reinterpret_cast<cMovementController*>(unit->getMoveController());
}

cUnitMovementCommand::cUnitMovementCommand(cUnit* owner) {
    mpOwner = owner;
}

// the unit seen through the table of all its virtuals (cOrderUnit)
static inline cOrderUnit* slotsOf(cUnit* unit) {
    return reinterpret_cast<cOrderUnit*>(unit);
}

static inline f32 minf(f32 a, f32 b) {
    return (b - a >= 0.0f) ? a : b;
}

// scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept
static inline void normalize(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// normalize for unitTurnToPosition
static inline void normalizeNewton(sVector4& v) {
    f32 length = psSqrtNewton(psLengthSq3(&v));
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// an order that walks a path (kind 2, path type 1 or 2); type 2 is the one that does not end at the last point
static inline bool followsPath(const sControlOrder* order) {
    return order->mKind == 2 && (order->mPath.mType == 1 || order->mPath.mType == 2);
}

static inline bool isPathType2(const sControlOrder* order) {
    return order->mKind == 2 && order->mPath.mType == 2;
}

extern "C" int unitHeadForPosition(cUnitMovementCommand* self, const sVector4* position, f32 reach, f32 speed, cReflect* object) {
    f32 turn;
    if (!moveController(self->mpOwner)) {
        return 2;
    }
    bool close = false;
    sControlOrder* order = moveGetCurrentOrder(moveController(self->mpOwner));
    if (order && followsPath(order) && !isPathType2(order)) {
        sVector4 goal = order->mQuery.mRequestedEnd;
        sVector4 offset = psSub3(goal, *position);
        if (psLengthSq3(&offset) < 0.010000001f) {
            sOrderPath* path = &order->mPath;
            u8 count = path->mCount;
            sPathItem* last;
            if (count == 0) {
                last = 0;
            } else {
                last = &path->mItems[count - 1];
            }
            sVector4 end;
            pathItemGetPosition(last, &end, 0);
            if (lengthSqXZ(psSub3Pairs(end, self->mpOwner->mPosition)) < 16.0f) {   // on the ground: x and z only
                close = true;
            }
        }
    }
    if (!close) {
        sVector4 flat = psSub3Pairs(self->mpOwner->mPosition, *position);
        flat.y = 0.0f;
        f32 distanceSquared = psLengthSq3(&flat);
        cAnimatedModel* modelA = self->mpOwner->getModel();
        cAnimatedModel* modelB = self->mpOwner->getModel();
        close = distanceSquared < (reach + modelB->mBoundingRadius) * (reach + modelA->mBoundingRadius);
    }
    if (close) {
        psCopyVec4(&moveController(self->mpOwner)->mGoal.mCurrentTarget, position);
        psCopyVec4(&moveController(self->mpOwner)->mGoal.mDestination, position);
        moveController(self->mpOwner)->mGoal.mStopRadius = reach;
        return 1;
    }
    if (speed > 0.0f) {
        speed = minf(speed, slotsOf(self->mpOwner)->getForwardSpeed());
    } else {
        speed = slotsOf(self->mpOwner)->getForwardSpeed();
    }
    int moving = unitHasLocalPlayer(self->mpOwner) == 0;
    turn = slotsOf(self->mpOwner)->getMaxTurnRate();
    moveController(self->mpOwner)->goToPosition(position, 1, moving, reinterpret_cast<int>(object), 0, reach, speed, turn, 0.0f);
    return 0;
}

extern "C" int unitTurnToPosition(cUnitMovementCommand* self, const sVector4* position, f32 angle) {
    if (!moveController(self->mpOwner)) {
        return 2;
    }
    sVector4 facing = self->mpOwner->mForward;
    facing.y = 0.0f;
    normalizeNewton(facing);
    sVector4 toTarget = psSub3(*position, self->mpOwner->mPosition);
    toTarget.y = 0.0f;
    normalizeNewton(toTarget);
    if ((f32)acos(psDot3(&facing, &toTarget)) > angle) {
        moveController(self->mpOwner)->turnTowardsPosition(position);
        return 0;
    }
    moveController(self->mpOwner)->stop();
    return 1;
}

extern "C" int unitFacePosition(cUnitMovementCommand* self, const sVector4* position, f32 value) {
    cMovementController* controller = moveController(self->mpOwner);
    if (controller) {
        if (controller->mGoal.mMode == 0 || (controller->mGoal.mMode == 1 && controller->getSpeed() < 0.1f)) {
            return unitTurnToPosition(self, position, value);
        }
        psCopyVec4(&controller->mGoal.mFacePosition, position);
        controller->mGoal.mbFacePending = 1;
        return 0;
    }
    return 2;
}

extern "C" int unitSetMoveGoal(cUnitMovementCommand* self, int arg, const sVector4* position, f32 value) {
    if (moveController(self->mpOwner)) {
        moveSetGoalAndEnterState3(moveController(self->mpOwner), arg, position, value);
        return 0;
    }
    return 2;
}

extern "C" int unitStopMovement(cUnitMovementCommand* self, int reset) {
    if (moveController(self->mpOwner)) {
        moveController(self->mpOwner)->stop();
        if (reset) {
            moveGoalSetMode0(&moveController(self->mpOwner)->mGoal.mMode);
        }
        if (self->mpOwner->mSpeed > 0.5f) {
            return 0;
        }
        return 1;
    }
    return 2;
}

extern "C" int unitSteerAlongDirection(cUnitMovementCommand* self, const sVector4* direction, int, f32 value) {
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        characterControllerSetVelocityAndTurn(slotsOf(self->mpOwner)->getCharacterMovementController(), direction, value);
    } else if (self->mpOwner->isKindOf(&cSurfaceVehicle::sClass)) {
        value = vecLengthZLate(direction);
        steerSetDriveSpeed(reinterpret_cast<cSurfaceVehicleController*>(slotsOf(self->mpOwner)->getSurfaceController()), value);
    }
    return 0;
}

extern "C" bool characterSteerToHeading(cUnitMovementCommand* self, f32 speed) {
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        return reinterpret_cast<cCharacterMovementController*>(self->mpOwner->getMoveController())->steerToHeading(speed);
    }
    return true;
}

extern "C" void unitSetMovePlacement(cUnitMovementCommand* self, const sMatrix* placement) {
    if (moveController(self->mpOwner)) {
        moveSetPlacement(moveController(self->mpOwner), placement);
    }
}

extern "C" void characterResetMovement(cUnitMovementCommand* self) {
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        moveController(self->mpOwner)->resetMovement();
    }
}

extern "C" cMovementController* unitGetMoveController(cUnitMovementCommand* self) {
    return moveController(self->mpOwner);
}

extern "C" cMovementController* characterGetMoveController(cUnitMovementCommand* self) {
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        return moveController(self->mpOwner);
    }
    return 0;
}

extern "C" cMovementController* airVehicleGetMoveController(cUnitMovementCommand* self) {
    if (self->mpOwner->isKindOf(&cAirVehicle::sClass)) {
        return moveController(self->mpOwner);
    }
    return 0;
}

extern "C" cMovementController* waterVehicleGetMoveController(cUnitMovementCommand* self) {
    if (self->mpOwner->isKindOf(&cWaterVehicle::sClass)) {
        return moveController(self->mpOwner);
    }
    return 0;
}

extern "C" int unitIsJumping(cUnitMovementCommand* self) {
    return moveController(self->mpOwner)->isJumping();
}

extern "C" int unitIsSwimming(cUnitMovementCommand* self) {
    return moveController(self->mpOwner)->isSwimming();
}

// ---- the table of entries (cUnitObjectTable) and its searches ----
