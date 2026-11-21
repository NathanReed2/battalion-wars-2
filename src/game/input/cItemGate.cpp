// The player controller's air vehicle inputs (sAirVehicleInput) and the controller item gates.
#include "game/cPlayerSettings.h"
#include "game/ReflectClass.h"
#include "game/net/cPlayerController.h"
#include "game/cAirVehicle.h"
#include "game/frame_time.h"
#include "game/cControllerSet1ItemGate.h"
#include "game/cControllerSet2ItemGate.h"
#include "game/cPointerItemGate.h"
#include "game/cStickItemGate.h"
#include "game/cPlayerAim.h"
#include "game/cUnitGroupSelector.h"
#include "game/cUnit.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cOrderUnit.h"
#include "game/net/sVec2.h"
#include "game/cLevelSettings.h"
#include "game/cSKUSpecificData.h"
#include "game/kuju_ps.h"
#include "game/cHUD.h"
#include "game/cHUDSoundBlock.h"
#include "game/cCamera.h"
#include "game/camera_fade_calls.h"
#include "game/cReflectionManager.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cMemTag.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"

class cHUD;
class cUnit;

extern cMemTag gLevelTag;

extern "C" {
// cPlayerController's
sVec2 controllerReadPointer(cPlayerController* self);
// other units'
void aimSelectLockTarget(cPlayerAim* self, cOrderUnit* object, tAimScore score);
void hudReticuleSetLocked(cHUD* hud, cOrderUnit* target);  // passes the arguments on to the reticule
}

// the aim part of a controller
static inline cPlayerAim* aimOf(cPlayerController* controller) {
    return controller->aim();
}

// the cursor state
static inline cUnitGroupSelector* cursorOf(cPlayerController* controller) {
    return reinterpret_cast<cUnitGroupSelector*>(controller->mpCursorState);
}

// the input of the controller at index (the float of the axis, 0 while its flag byte is set; cPlayerController)
static inline f32 inputOf(const cPlayerController* controller, int index) {
    if (controller->mAxisDisabled[index]) {
        return 0.0f;
    }
    return controller->mAxes[index].mValue;
}

// the state bit 1 of a controller item, false while the item is disabled (cPlayerController's itemState1)
static inline bool itemState1(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState1;
}

// the state bit 0 of a controller item, false while the item is disabled (cPlayerController's itemState2)
static inline bool itemState2(const cPlayerController* controller, int item) {
    return controller->mItemDisabled[item] ? false : controller->mItemStates[item].mState2;
}

// an axis pair: the first input less the second (the second read first)
static inline f32 inputDifference(const cPlayerController* controller, int plus, int minus) {
    f32 negative = inputOf(controller, minus);
    return inputOf(controller, plus) - negative;
}

// the same difference for an axis pair
static inline f32 axisDifference(const cPlayerController* controller, int plus, int minus) {
    return inputDifference(controller, plus, minus);
}

// ---- sAirVehicleInput: the air vehicle inputs of the controller ----

sAirVehicleInput::sAirVehicleInput() : mpController(0) {
}

void sAirVehicleInput::init(cPlayerController* controller) {
    mpController = controller;
    reset();
}

sAirVehicleInput::~sAirVehicleInput() {
}

void sAirVehicleInput::reset() {
    mPitch = 0.0f;
    mTurn = 0.0f;
    mForward = 0.0f;
    mClimb = 0.0f;
    mStrafe = 0.0f;
    mClimbRamp = 1.0f;
}

// the magnitude through the double fabs
static inline f32 absf(f32 x) {
    return __fabs(x);
}

// the min as if / else, the max in place
static inline f32 clampInPlace(f32 x, f32 lo, f32 hi) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }
// the inputs of the player's air vehicle from the controller's axes
void sAirVehicleInput::update() {
    u8 hold = mpController->mbLookModifierHeld;
    bool fire = itemState2(mpController, 0x3C);
    cAirVehicle* unit = static_cast<cAirVehicle*>(static_cast<cReflect*>(mpController->mpOwnUnit));
    cAirVehicleController* flight = unit->getAirController();
    if (mpController->mbAimLocked && itemState2(mpController, 0x3D) && unit &&
        (unit->aimTiltExceedsMax() || unit->isMovingForwardBelowMinHAG())) {
        controllerRequestAimUnlock(mpController);
    }
    mPitch = axisDifference(mpController, 24, 25);
    mForward = axisDifference(mpController, 18, 19);
    if (flight->canHover()) {
        mStrafe = axisDifference(mpController, 23, 22);
    } else {
        mStrafe = axisDifference(mpController, 15, 14);
    }
    mClimb = axisDifference(mpController, 9, 10);
    if (!mpController->interaction().mbCanUseCursor) {
        mTurn = axisDifference(mpController, 21, 20);
    } else {
        mTurn = axisDifference(mpController, 13, 12);
    }
    if (flight->canHover()) {
        if (!mpController->interaction().mbCanUseCursor) {
            if (hold) {
                unit->mbHoverHeld = 1;
                mPitch = 0.0f;
                mForward = 0.0f;
                mClimb = -mClimb;
            } else {
                mPitch = 0.0f;
                mClimb = 0.0f;
            }
        } else {
            unit->mbHoverHeld = 1;
            mClimbRamp = clampInPlace(mClimbRamp + gFrameTime / 2.0f, 0.0f, 1.0f);
            mClimb = -mClimb;
            mClimb *= mClimbRamp;
        }
    } else {
        if (absf(mStrafe) > absf(mTurn)) {
            mTurn = mStrafe;
        }
        if (!mpController->interaction().mbCanUseCursor) {
            if (hold) {
                unit->mbHoverHeld = 1;
                mPitch = 0.0f;
                mForward = 0.0f;
                mClimb = -mClimb;
            } else if (fire) {
                mPitch = 0.0f;
                mTurn = 0.0f;
                mClimb = 0.0f;
            } else {
                mPitch = 0.0f;
                mClimb = 0.0f;
            }
        } else {
            unit->mbHoverHeld = 1;
            mPitch = 0.0f;
            mClimb = -mClimb;
        }
    }
    if (unit && unit->getAirController()->isGroundState() && !hold) {
        mPitch = 0.0f;
    }
}

// ---- the controller item gates ----

int cControllerItemGate::isOpen(cPlayerController* controller) {
    return 0;
}

int cPointerItemGate::isOpen(cPlayerController* controller) {
    return 0;
}

int cStickItemGate::isOpen(cPlayerController* controller) {
    return 1;
}

// while active, the target's aim point; without one under the KW setup the aim's mDecalPos when its query found a
// point (mbHitPoint / mbWaterPoint), else mAimPosition
int cControllerItemGate::getAimPoint(cPlayerController* controller, sVector4* point, int flag) {
    if (controller->mActive) {
        cOrderUnit* target = controller->mTimer.mpTarget;
        if (target) {
            target->getAimPoint(point, unitSelectWeapon(controller->mpOwnUnit, 1), 0);
            return 1;
        }
        if (gLevelSettings->mpSkuSpecificData->mbUseKWRevconsetup) {
            bool found = false;
            if (aimOf(controller)->mbHitPoint || aimOf(controller)->mbWaterPoint) {
                found = true;
            }
            if (found) {
                psCopyVec4(point, &aimOf(controller)->mDecalPos);
                return 1;
            }
            psCopyVec4(point, &controller->mAimPosition);
            return 1;
        }
    }
    return 0;
}

// the aimed object's aim point while mbAimLocked is set
int cStickItemGate::getAimPoint(cPlayerController* controller, sVector4* point, int flag) {
    cOrderUnit* aimed = controller->mpPicked;
    if (aimed && controller->mbAimLocked) {
        aimed->getAimPoint(point, unitSelectWeapon(controller->mpOwnUnit, 1), 0);
        return 1;
    }
    return 0;
}

void cControllerItemGate::updateAim(cPlayerController* controller) {
    if (controller->mAimLockMode == 0) {
        controllerUpdateAimUnlocked(controller);
    } else if (controller->mAimLockMode == 1) {
        controllerUpdateAimLocked(controller);
    }
}

void cControllerItemGate::select(cPlayerController* controller) {
}

void cControllerSet1ItemGate::select(cPlayerController* controller) {
    hudActivateSelection(controller->mpHUD);
    controller->mbSelectionActive = 1;
}

void cControllerItemGate::deselect(cPlayerController* controller) {
}

void cControllerSet1ItemGate::deselect(cPlayerController* controller) {
    hudDeactivateSelection(controller->mpHUD);
    controller->mbSelectionActive = 0;
}

void cControllerItemGate::updateSelection(cPlayerController* controller) {
}

// item 0x1E activates the HUD's selection (and clears mActive)
void cControllerSet1ItemGate::updateSelection(cPlayerController* controller) {
    if (itemState1(controller, 0x1E) && !controller->mbSelectionActive) {
        hudActivateSelection(controller->mpHUD);
        controller->mActive = 0;
        controller->mbSelectionActive = 1;
    }
}

// a menu is open, or (zeroing eight axes) a target is held while active
int cControllerItemGate::keepsLookAxes(cPlayerController* controller) {
    if (hudIsAnyMenuOpen()) {
        return 1;
    }
    bool held = false;
    if (controller->mTimer.mpTarget && controller->mActive) {
        held = true;
    }
    if (held) {
        controller->mAxes[24].mValue = 0.0f;
        controller->mAxes[25].mValue = 0.0f;
        controller->mAxes[21].mValue = 0.0f;
        controller->mAxes[20].mValue = 0.0f;
        controller->mAxes[4].mValue = 0.0f;
        controller->mAxes[5].mValue = 0.0f;
        controller->mAxes[7].mValue = 0.0f;
        controller->mAxes[6].mValue = 0.0f;
        return 1;
    }
    return 0;
}

// the fixed look area
void cControllerSet1ItemGate::updateLookArea(cPlayerController* controller) {
    controller->mGateUpperTop = 0.0f;
    controller->mGateLowerTop = 0.2f;
    controller->mGateLowerBottom = 0.8f;
    controller->mGateUpperBottom = 1.0f;
    controller->mGateUpperLeft = -0.1f;
    controller->mGateLowerLeft = 0.0f;
    controller->mGateLowerRight = 1.0f;
    controller->mGateUpperRight = 1.1f;
}

void cControllerSet2ItemGate::updateLookArea(cPlayerController* controller) {
    lookAreaFromRegion(&controller->mLookArea19B4, &controller->mLookArea194C);
}

void cPointerItemGate::updateLookArea(cPlayerController* controller) {
    lookAreaFromRegion(&controller->mLookArea19B4, &controller->mLookArea194C);
}

void cStickItemGate::updateLookArea(cPlayerController* controller) {
}

// the screen centre, or the pointer while not active
void cControllerSet1ItemGate::getPointer(cPlayerController* controller, sVec2* point) {
    point->x = 320.0f;
    point->y = 240.0f;
    if (!controller->mActive) {
        *point = controllerReadPointer(controller);
    }
}

void cControllerSet2ItemGate::getPointer(cPlayerController* controller, sVec2* point) {
    *point = controllerReadPointer(controller);
}

// under the KW setup as cControllerSet1ItemGate's; otherwise the pointer, the screen centre while a target is held
void cPointerItemGate::getPointer(cPlayerController* controller, sVec2* point) {
    if (gLevelSettings->mpSkuSpecificData->mbUseKWRevconsetup) {
        point->x = 320.0f;
        point->y = 240.0f;
        if (!controller->mActive) {
            *point = controllerReadPointer(controller);
        }
    } else {
        *point = controllerReadPointer(controller);
        bool held = false;
        if (controller->mTimer.mpTarget && controller->mActive) {
            held = true;
        }
        if (held) {
            point->x = 320.0f;
            point->y = 240.0f;
        }
    }
}

void cStickItemGate::getPointer(cPlayerController* controller, sVec2* point) {
    point->x = 320.0f;
    point->y = 240.0f;
}

void cControllerSet1ItemGate::updateCursorCommands(cPlayerController* controller) {
    controllerUpdateCursorCommandTimer(controller);
}

// after 0.3 of mCursorCommandTimer items 0x24 / 0x25 send the cursor's kind 1 / kind 0 message and restart it
void cControllerSet1ItemGate::issueCursorCommands(cPlayerController* controller) {
    f32 delay = 0.3f;
    if (controller->mCursorCommandTimer > delay) {
        if (itemState1(controller, 0x24)) {
            cursorOf(controller)->sendKind1(1, 1);
            controller->mCursorCommandTimer = 0.0f;
        } else if (itemState1(controller, 0x25)) {
            cursorOf(controller)->sendKind0(1, 1);
            controller->mCursorCommandTimer = 0.0f;
        }
    }
}

void cStickItemGate::adjustAimPoint(cPlayerController* controller, sVector4* point) {
    psCopyVec4(&controller->mAimPosition, point);
}

void cControllerItemGate::updateAimPoint(cPlayerController* controller) {
    if (!controller->mActive) {
        aimComputePoint(aimOf(controller), &controller->mAimPosition);
    } else {
        aimTraceAimPoint(aimOf(controller), &controller->mAimPosition);
    }
}

// while active the held target's aim point, the target dropped once it is lost
void cPointerItemGate::updateAimPoint(cPlayerController* controller) {
    if (controller->mActive && controller->mTimer.mpTarget) {
        if (!controllerIsTargetLost(controller, controller->mTimer.mpTarget)) {
            cOrderUnit* target = controller->mTimer.mpTarget;
            target->getAimPoint(&controller->mAimPosition, unitSelectWeapon(controller->mpOwnUnit, 1), 0);
        } else {
            aimOf(controller)->mTimer.mFlag = 0;
            aimOf(controller)->mTimer.mpTarget = 0;
            aimOf(controller)->mTimer.mpPreviousTarget = 0;
            aimOf(controller)->mTimer.mTime = 0.0f;
        }
    } else {
        aimComputePoint(aimOf(controller), &controller->mAimPosition);
    }
}

void cStickItemGate::updateAimPoint(cPlayerController* controller) {
    aimComputePoint(aimOf(controller), &controller->mAimPosition);
}

void cControllerItemGate::updateLockTarget(cPlayerController* controller) {
    if (!controller->mActive) {
        aimComputePoint(aimOf(controller), &controller->mAimPosition);
    }
}

void cPointerItemGate::updateLockTarget(cPlayerController* controller) {
    if (!controller->mActive) {
        aimComputePoint(aimOf(controller), &controller->mAimPosition);
    } else {
        cOrderUnit* target = controller->mTimer.mpTarget;
        if (target) {
            target->getAimPoint(&controller->mAimPosition, unitSelectWeapon(controller->mpOwnUnit, 1), 0);
        }
    }
}

// the aim searches by distance from the aimed object
void cStickItemGate::updateLockTarget(cPlayerController* controller) {
    cOrderUnit* aimed = controller->mpPicked;
    aimSelectLockTarget(aimOf(controller), aimed, &cUnit::aimScoreDistance);
    if (!aimed) {
        controller->mpLockTarget = aimed;
    }
    aimUpdateReticuleLock(aimOf(controller));
}

// ---- sHUDFeedback: the controller's HUD sounds and reticule calls ----
