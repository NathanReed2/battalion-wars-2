// The HUD's reticule component (cHUDReticule, game/cHUDReticule.h), the four objects the game state hands its drawing to,
// and cHUDSoundBlock (game/cHUDSoundBlock.h), the HUD's sounds.
#include "game/cHUDSoundBlock.h"
#include "game/cHUDReticule.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cClassDescriptor.h"
#include "game/cSoundBase.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/cReticuleState.h"
#include "game/cSprite.h"
#include "game/msgQueue.h"
#include "game/cCamera.h"
#include "game/cObject.h"
#include "game/cScriptManager.h"
#include "game/cUnit.h"
#include "game/sVector4.h"
#include "game/sShort2.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/script_calls.h"
#include "game/sControllerStateSet.h"
#include "game/net/cPlayerController.h"
#include "game/net/cAttachedWeapon.h"
#include "game/gNoObject.h"
#include "game/cAirVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cCharacter.h"
#include "game/cBuildingImp.h"
#include "game/cUnitBase.h"
#include "game/cMatrix4x4.h"
#include "game/kuju_ps.h"
#include "game/cAdvancedWeapon.h"
#include "game/cAdvancedWeaponPowerBar.h"
#include "game/sWeaponBase.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/msl_math_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/hudTargetMarker.h"
#include "game/cHUDRadar.h"
#include "game/drawState.h"
#include "game/cShoreGrids.h"

class cViewer;

extern "C" {
sVec2 controllerReadPointer(cPlayerController* controller);
void unitCopyPlayerCameraMatrix(cUnit* unit, cMatrix4x4* view);        // the placement of the unit's player camera
void splineEvalCatmullRom(const sVector4* points, sVector4* out, f32 t);
void GXGetLineWidth(u8* width, GXTexOffset* texOffsets);
int unitIsHostileTo(cOrderUnit* a, cOrderUnit* b);
}
extern s32 gViewSplitMode;                    // split mode of the views (1: doubles the x of a projected point here)
extern u32 gNumLocalViews;                    // number of local views
extern cViewer* gLocalViews[];        // the views of the local players
extern f32 gFrameTime;                    // time of one frame
extern cViewer* gCurrentView;          // the view being drawn
extern u8 kColourByteRed[4];                  // the colour of the trail (its alpha is not read)

static u8 sPowerAboveThreshold;             // the advanced weapon's power went above 0.05 (back at 0.05 or less: 0)
static f32 sLockIndicatorScale = 1.0f;
static f32 sAimReachSquared = 1600.0f;      // the aim is on the lock target within 40 of it (getAimedTarget)
extern const sVec2 kVec2Zero;

static inline cUnit* asUnit(cOrderUnit* unit) {
    return reinterpret_cast<cUnit*>(unit);
}

static inline cWeapon* weaponOf(cAttachedWeapon* weapon) {
    return reinterpret_cast<cWeapon*>(weapon);
}

// The spline the trail draws (as the start of cWaypointFollower: the points before, from, to, after and the state 3)
struct sTrailSpline {
    sTrailSpline() {
        mState = 3;
    }
  sVector4 mPoints[4];
  u8 pad_40[0x10];
  s32 mState;
};

static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

static inline sU8Color lockColour(cOrderUnit* target, cOrderUnit* unit) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = hudGetRelationColour(target, unit);
    return colour.colour;
}

static inline f32 lengthSquared(sVec2 v) {
    return v.x * v.x + v.y * v.y;
}

static inline void setRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

static inline cViewer* getView(u32 index) {
    return index < gNumLocalViews ? gLocalViews[index] : 0;
}

static inline sU8Color armyColour(cOrderUnit* unit) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = unitGetArmyColour(asUnit(unit));
    return colour.colour;
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator*(sVec2 v, f32 factor) {
    sVec2 product;
    product.x = v.x * factor;
    product.y = v.y * factor;
    return product;
}

// the colour word of the lock target; the view of the unit's player camera and a
// colour word (one each for cBuildingImp, cCharacter, cSurfaceVehicle, cAirVehicle; the bodies are the same)
void reticuleLockColour(cBuildingImp* unit, u32* colour, cPlayerController* player);
void reticuleLockColour(cCharacter* unit, u32* colour, cPlayerController* player);
void reticuleLockColour(cSurfaceVehicle* unit, u32* colour, cPlayerController* player);
void reticuleLockColour(cAirVehicle* unit, u32* colour, cPlayerController* player);
void reticuleAimView(cBuildingImp* unit, cMatrix4x4* view, u32* colour, cPlayerController* player);
void reticuleAimView(cCharacter* unit, cMatrix4x4* view, u32* colour, cPlayerController* player);
void reticuleAimView(cSurfaceVehicle* unit, cMatrix4x4* view, u32* colour, cPlayerController* player);
void reticuleAimView(cAirVehicle* unit, cMatrix4x4* view, u32* colour, cPlayerController* player);

f32 reticuleHalfIntensity(f32 value) {
    return value * 127.0f;
}

// a 0.0 constant no function reads
extern const f32 gReticuleZero;
__declspec(export) const f32 gReticuleZero = 0.0f;

// the point on the screen of the view (x doubled when the views are split)
extern "C" void hudProjectPointToScreen(sVec2* out, const sVector4* point, u32 view) {
    sVector4 projected = *point;
    viewProjectPointToScreen(getView(view), &projected);
    out->x = projected.x;
    if (gViewSplitMode == 1) {
        out->x *= 2.0f;
    }
    out->y = projected.y;
}

cHUDReticule::cHUDReticule(cHUD* hud) {
    mpHUD = hud;
    mFrameCount = 0;
    mpPlayer = 0;
    mState = 0;
    mPulseTime = 1.0f;
    mPulse = 1.0f;
    mHasLock = 0;
    mScale.x = 1.0f;
    mScale.y = 1.0f;
    mRotation.x = sin(0.0);
    mRotation.y = cos(0.0);
    mRotationAngle = 0.0f;
    mAimDistance = 1500.0f;
    mAimHeight = 0.0f;
    resetPositions();
    mMode = 1;
    mpTarget = 0;
    mpLockTarget = 0;
    mbStateOverride = 0;
    mbTargetFlags[0] = 0;
    mbTargetFlags[1] = 0;
    mbTargetFlags[2] = 0;
    mbTargetFlags[3] = 0;
    mLockTime = 0.0f;
    mSpin = 0.0f;
    mLockScale = 5.0f;
    mLockAlpha = 0.0f;
    mPowerBar.mpHUD = mpHUD;
    mAmmoBar.mpHUD = mpHUD;
    mTrailIndex = 0;
    mpLastLock = 0;
}

void cHUDReticule::setTarget(cOrderUnit* target, s32 value) {
    if (target != mpTarget) {
        mpTarget = target;
        mTargetTimer = 210;
    }
    mTargetValue = value;
}

void cHUDReticule::setLockTarget(cOrderUnit* target, s32 value) {
    mpLockTarget = target;
    mLockValue = value;
    if (target) {
        sVector4 point;
        mpLockTarget->getAimPoint(&point, unitSelectWeapon(mpHUD->mpOwnUnit, 1), 0);
        hudProjectPointToScreen(&mLockPos, &point, mpHUD->mHUDNumber);
    }
}

extern "C" void reticuleSetStateOverride(cHUDReticule* self, u8 value) {
    self->mbStateOverride = value;
}

void cHUDReticule::drawState(cSprite* sprite) {
    cReticuleState* state = mpHUD->mVariables->m_ReticuleStateData[mState];
    if (state) {
        switch (state->m_eBlendMode) {
        case 0:
            sprite->draw(0, 0, 0);
            break;
        case 1:
            sprite->mFlags |= 0x40;
            sprite->draw(0, 0, 0);
            sprite->draw(0, 0, 0);
            sprite->mFlags &= ~0x40;
            break;
        }
    }
}

void cHUDReticule::render() {
    cOrderUnit* unit;
    bool show = true;
    unit = mpPlayer->mpOwnUnit;
    if (unit && !objectIsLive(asUnit(unit))) {
        show = false;
    }
    if (mMode == 3) {
        show = false;
    }
    if (!show && unit && asUnit(unit)->mpPlayer && asUnit(unit)->mpPlayer->mpCamera &&
        (asUnit(unit)->mpPlayer->mpCamera->mFlags & 8)) {
        show = true;
    }
    if (hudIsAnyMenuOpen() || hudIsMapMenuOpen(mpHUD)) {
        show = false;
    }
    if (show) {
        updateAimPosition();
        controllerStateSetGetCurrent()->reticuleDrawer()->draw(this);
    }
}

void cHUDReticule::updateAimPosition() {
    cPlayerController* controller = mpHUD->mpController;
    if (controller->interaction().mbCanUseCursor) {
        cOrderUnit* target = controller->mTimer.mpTarget;
        if (!target || !controller->mActive) {
            mAimPos = controllerGetPointer(controller);
        } else {
            sVector4 point;
            target->getAimPoint(&point, unitSelectWeapon(controller->mpOwnUnit, 1), 0);
            viewProjectPointToScreen(getView(0), &point);
            mAimPos.x = point.x;
            mAimPos.y = point.y;
        }
    }
}

void cHUDReticule::drawLine() {
    if (hudIsAnyMenuOpen() || hudIsMapMenuOpen(mpHUD)) {
        return;
    }
    sVec2 aim = controllerReadPointer(mpHUD->mpController);
    cSprite* sprite = mpHUD->mVariables->m_ReticuleStateData[mState]->m_primarySprite;
    if (sprite) {
        sU8Color colour;
        colour.r = kColourByteGrey[0];
        colour.g = kColourByteGrey[1];
        colour.b = kColourByteGrey[2];
        colour.a = 100;
        sprite->mPos = aim;
        sprite->mOrder = gDrawLayerCount - 5;
        sprite->setColour(colour);
        drawState(sprite);
        if (mpPlayer->mActive && mpPlayer->mTimer.mpTarget) {
            s16 from[2];
            s16 to[2];
            from[0] = mAimPos.x;
            from[1] = mAimPos.y;
            to[0] = aim.x;
            to[1] = aim.y;
            draw2dLineShorts(from, to, gDrawLayerCount - 5, &colour.r);
        }
    }
}

// projects the point into pos and, when smoothing, moves it from prev toward it by the rate
void cHUDReticule::smoothProject(f32 rate, const sVector4* point, int smooth, sVec2* pos, sVec2* prev) {
    hudProjectPointToScreen(pos, point, mpHUD->mHUDNumber);
    if (smooth) {
        if (0.0f == prev->x && 0.0f == prev->y) {
            prev->x = pos->x;
            prev->y = pos->y;
        }
        *pos = *prev + (*pos - *prev) * rate;
    }
    prev->x = pos->x;
    prev->y = pos->y;
}

void cHUDReticule::update() {
    mpPlayer = reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : mpHUD->mHUDNumber]);
    bool soldier = false;
    cOrderUnit* unit = mpPlayer->mpOwnUnit;
    if (unit && unit->isKindOf(&cCharacter::sClass) && characterGetReticuleMode(reinterpret_cast<cCharacter*>(unit))) {
        soldier = true;
    }
    if (soldier) {
        mState = 5;
    } else {
        mState = 0;
    }
    if (mbStateOverride) {
        mState = 4;
    } else if (mpPlayer->mbLookModifierOnly) {
        if (soldier) {
            mState = 7;
        } else {
            mState = 2;
        }
    } else if (mpPlayer->mbAimLocked && mpPlayer->mpPicked && !mpPlayer->mpPicked->getInfo()->mNonTargetable) {
        if (soldier) {
            mState = 6;
        } else if (mpPlayer->mbTargetInReach) {
            mState = 3;
            mPulse = 1.0f;
        } else {
            f32 time = mPulseTime;
            f32 wave = sin(6.2831855f * time);
            mState = 1;
            mPulse = __fabs(wave);
            f32 dt = gFrameTime;
            mPulseTime -= dt;
            if (mPulseTime < 0.0f) {
                mPulseTime = 1.0f;
            }
        }
    }
    if (mTargetTimer) {
        mTargetTimer--;
    }
    if (unit) {
        cMatrix4x4 view = gIdentityMatrix;
        u32 colour = 0;
        if (unit->isKindOf(&cAirVehicle::sClass)) {
            reticuleAimView(reinterpret_cast<cAirVehicle*>(unit), &view, &colour, mpPlayer);
        } else if (unit->isKindOf(&cSurfaceVehicle::sClass)) {
            reticuleAimView(reinterpret_cast<cSurfaceVehicle*>(unit), &view, &colour, mpPlayer);
        } else if (unit->isKindOf(&cCharacter::sClass)) {
            reticuleAimView(reinterpret_cast<cCharacter*>(unit), &view, &colour, mpPlayer);
        } else if (unit->isKindOf(&cBuildingImp::sClass)) {
            reticuleAimView(reinterpret_cast<cBuildingImp*>(unit), &view, &colour, mpPlayer);
        }
        sVector4 aim;
        sVector4 lockPoint;
        sVector4 ahead;
        sVector4 product;
        cOrderUnit* aimed;
        if (mpPlayer->mbAimLocked && (aimed = mpPlayer->mpPicked) != 0) {
            aimed->getAimPoint(&aim, unitSelectWeapon(unit, 1), 0);
        } else {
            psScaleVec4(&product, view.m[2], mAimDistance);
            ahead = product;
            psAddVec3KeepW(&aim, &ahead, view.m[3]);
        }
        if (unit->isKindOf(&cUnit::sClass)) {
            if (!mpHUD->mpController->interaction().mbCanUseCursor) {
                smoothProject(0.25f, &aim, 1, &mAimPos, &mAimPrev);
            }
            sU8Color targetColour;
            if (mpTarget && mpPlayer) {
                targetColour = armyColour(mpTarget);
            } else {
                targetColour.b = 0x80;
                targetColour.g = 0x80;
                targetColour.r = 0x80;
                targetColour.a = 0xFF;
            }
            mColour = targetColour;
            if (mpLockTarget) {
                u32 lockColour;
                if (mpLockTarget->isKindOf(&cAirVehicle::sClass)) {
                    reticuleLockColour(reinterpret_cast<cAirVehicle*>(mpLockTarget), &lockColour, mpPlayer);
                } else if (mpLockTarget->isKindOf(&cSurfaceVehicle::sClass)) {
                    reticuleLockColour(reinterpret_cast<cSurfaceVehicle*>(mpLockTarget), &lockColour, mpPlayer);
                } else if (mpLockTarget->isKindOf(&cCharacter::sClass)) {
                    reticuleLockColour(reinterpret_cast<cCharacter*>(mpLockTarget), &lockColour, mpPlayer);
                } else if (mpLockTarget->isKindOf(&cBuildingImp::sClass)) {
                    reticuleLockColour(reinterpret_cast<cBuildingImp*>(mpLockTarget), &lockColour, mpPlayer);
                }
                mpLockTarget->getAimPoint(&lockPoint, unitSelectWeapon(unit, 1), 0);
                smoothProject(1.0f, &lockPoint, 1, &mLockPos, &mLockPrev);
                sU8Color lockTargetColour;
                if (mpLockTarget && mpPlayer) {
                    lockTargetColour = armyColour(mpLockTarget);
                } else {
                    lockTargetColour.b = 0x80;
                    lockTargetColour.g = 0x80;
                    lockTargetColour.r = 0x80;
                    lockTargetColour.a = 0xFF;
                }
                mLockColour = lockTargetColour;
                mHasLock = 1;
            } else {
                mHasLock = 0;
            }
        }
    }
}

void reticuleLockColour(cBuildingImp* unit, u32* colour, cPlayerController* player) {
    *colour = player->mLockClass;
}

void reticuleLockColour(cCharacter* unit, u32* colour, cPlayerController* player) {
    *colour = player->mLockClass;
}

void reticuleLockColour(cSurfaceVehicle* unit, u32* colour, cPlayerController* player) {
    *colour = player->mLockClass;
}

void reticuleLockColour(cAirVehicle* unit, u32* colour, cPlayerController* player) {
    *colour = player->mLockClass;
}

void reticuleAimView(cBuildingImp* unit, cMatrix4x4* view, u32* colour, cPlayerController* player) {
    unitCopyPlayerCameraMatrix(unit, view);
    *colour = player->mPickedClass;
}

void reticuleAimView(cCharacter* unit, cMatrix4x4* view, u32* colour, cPlayerController* player) {
    unitCopyPlayerCameraMatrix(unit, view);
    *colour = player->mPickedClass;
}

void reticuleAimView(cSurfaceVehicle* unit, cMatrix4x4* view, u32* colour, cPlayerController* player) {
    unitCopyPlayerCameraMatrix(unit, view);
    *colour = player->mPickedClass;
}

void reticuleAimView(cAirVehicle* unit, cMatrix4x4* view, u32* colour, cPlayerController* player) {
    unitCopyPlayerCameraMatrix(unit, view);
    *colour = player->mPickedClass;
}

void cHUDReticule::placeSprite(cSprite* sprite, const sVec2* pos, const sVec2* scale) {
    sprite->drawFrame();
    sprite->setPos(*pos);
    sprite->setScale(*scale);
    sprite->mOrder = gDrawLayerCount - 5;
}

void cHUDReticule::placeStateSprites(int state, const sVec2* pos, const sVec2* scale) {
    cReticuleState* data = mpHUD->mVariables->m_ReticuleStateData[state];
    if (data) {
        if (data->m_primarySprite) {
            placeSprite(data->m_primarySprite, pos, scale);
        }
        if (data->m_secondarySprite) {
            placeSprite(data->m_secondarySprite, pos, scale);
        }
    }
}

void cHUDReticule::resetPositions() {
    sVec2 pos;
    pos.x = 320.0f;
    pos.y = 240.0f;
    mAimPos = kVec2Zero;
    mAimPrev = kVec2Zero;
    mLockPos = kVec2Zero;
    mLockPrev = kVec2Zero;
    sVec2 scale;
    scale.y = scale.x = mScale.x;
    for (int i = 0; i < 8; i++) {
        placeStateSprites(i, &pos, &scale);
    }
}

void cHUDReticule::setHidden(int hidden) {
    if (hidden) {
        mMode = 3;
        mAimPrev = kVec2Zero;
        mLockPrev = kVec2Zero;
    } else {
        mMode = 1;
    }
}

// the bar of the own unit's weapon: the advanced weapons' power (the alternate form when the type asks for it), else the ammunition
void cHUDReticule::drawPowerBars() {
    cOrderUnit* unit = mpPlayer->mpOwnUnit;
    cWeapon* weapon;
    if (unit && (weapon = weaponOf(unitSelectWeapon(unit, 1))) != 0) {
        if (weapon->isAdvancedWeapon()) {
            if (weapon->mpType->mUsesAlternatePowerBar == 1) {
                drawAlternatePowerBar(static_cast<cAdvancedWeapon*>(weapon));
            } else {
                drawAdvancedPowerBar(static_cast<cAdvancedWeapon*>(weapon));
            }
        } else {
            drawAmmoBar(weapon);
        }
    }
}

void cHUDReticule::drawAdvancedPowerBar(cAdvancedWeapon* weapon) {
    f32 percent = advancedWeaponGetPowerPercent(weapon);
    sVec2 pos;
    pos.x = mAimPos.x;
    pos.y = mAimPos.y;
    pos.y += 1.0f;
    if (weapon->usesPowerBar()) {
        if (weapon->mShotCooldown > 0.05f && advancedWeaponGetPowerValue(weapon) > 0.05f) {
            sPowerAboveThreshold = 1;
        }
        if (weapon->mShotCooldown <= 0.05f && advancedWeaponGetPowerValue(weapon) <= 0.05f) {
            sPowerAboveThreshold = 0;
        }
    }
    mPowerBar.mbCharging = 1;
    reticuleDrawPowerBar(percent, &mPowerBar, &pos, mState, weapon->mOverheated || sPowerAboveThreshold);
}

// sPoweringDown / sPowerDownTime are this function's statics
// while the weapon powers down (flag 0x400), the bar falls with the type's power-down time
void cHUDReticule::drawAlternatePowerBar(cAdvancedWeapon* weapon) {
    static bool sPoweringDown;
    static f32 sPowerDownTime;
    sVec2 pos;
    pos.x = mAimPos.x;
    pos.y = mAimPos.y;
    pos.y += 1.0f;
    f32 percent = advancedWeaponGetPowerPercent(weapon);
    if (weapon->usesPowerBar()) {
        if ((weapon->mFlags & 0x400) && !sPoweringDown) {
            sPoweringDown = 1;
            sPowerDownTime = 0.0f;
        }
        mPowerBar.mbCharging = 1;
        if (sPoweringDown) {
            f32 fraction = sPowerDownTime / advancedWeaponTypeGetPowerDownTime(advancedWeaponGetType(weapon));
            mPowerBar.mbCharging = 0;
            f32 dt = gFrameTime;
            f32 value = 100.0f * fraction;
            percent = clampInPlaceBySteps(value, 0.0f, 100.0f);
            sPowerDownTime += dt;
            f32 limit = advancedWeaponTypeGetPowerDownTime(advancedWeaponGetType(weapon));
            sPowerDownTime = clampInPlaceBySteps(sPowerDownTime, 0.0f, limit);
            sPoweringDown = (sPowerDownTime >= advancedWeaponTypeGetPowerDownTime(advancedWeaponGetType(weapon))) == 0;
        }
    }
    reticuleDrawPowerBar(percent, &mPowerBar, &pos, mState, 0);
}

// the ammunition left, or the reload done while reloading (flag 0x40)
void cHUDReticule::drawAmmoBar(cWeapon* weapon) {
    sVec2 pos;
    pos.x = mAimPos.x;
    pos.y = mAimPos.y;
    pos.y += 1.0f;
    f32 percent;
    if (weapon->mFlags & 0x40) {
        percent = 100.0f * (weapon->mReloadTimer / weapon->mpType->ReloadTime);
        percent = 100.0f - percent;
    } else {
        percent = 100.0f * weapon->mAmmoInClip / weapon->mClipSize;
    }
    mAmmoBar.mbCharging = 0;
    percent = maxByDifference(percent, 0.0f);
    { f32 d = 100.0f - percent; percent = d >= 0.0f ? percent : 100.0f; }
    reticuleDrawPowerBar(percent, &mAmmoBar, &pos, mState, 0);
}

void cHUDReticule::drawFull() {
    if (!hudIsPauseFrameActive(mpHUD)) {
        mTrailScale.x = 1.0f;
        mTrailScale.y = gCurrentView->mHeight / 480.0f;
        controllerStateSetGetCurrent()->reticuleDrawer()->drawBaseReticule(this);
        drawLock();
        drawTargetMarker();
        drawTrail();
    }
}

// stores the pointer position in the trail, then draws the 8 segments from 7 positions back to the newest, each a
// Catmull-Rom spline through its neighbours drawn as 10 lines, each segment wider (3 per step) and more opaque (12 per step)
void cHUDReticule::drawTrail() {
    sShort2 a;
    mTrail[mTrailIndex] = controllerGetPointer(mpPlayer);
    if (mpHUD->mVariables->m_ReticuleStateData[mState]) {
        int i = 0;
        sU8Color colour;
        colour.r = kColourByteRed[0];
        colour.g = kColourByteRed[1];
        colour.b = kColourByteRed[2];
        colour.a = 0;
        int index = mTrailIndex - 7;
        if (index < 0) {
            index += 29;
        }
        u16 saved = gGraphicsState.mBlendMode;
        u16 type = saved & 3;
        u16 source = (saved >> 2) & 7;
        u16 destination = (saved >> 5) & 7;
        u16 logicOp = (saved >> 8) & 0xF;
        setBlendMode(1, 4, 1, 0);
        u8 width;
        GXTexOffset texOffsets;
        GXGetLineWidth(&width, &texOffsets);
        for (; i < 8; i++) {
            GXSetLineWidth(i * 3, texOffsets);
            int prev = index - 1;
            if (prev < 0) {
                prev = 29;
            }
            a.x = mTrail[index].x;
            a.y = mTrail[index].y;
            sShort2 b;
            b.x = mTrail[prev].x;
            b.y = mTrail[prev].y;
            sTrailSpline spline;
            sShort2 c;
            if (prev == 0) {
                c.x = mTrail[29].x;
                c.y = mTrail[29].y;
            } else {
                c.x = mTrail[prev - 1].x;
                c.y = mTrail[prev - 1].y;
            }
            sShort2 d;
            if (i == 7) {
                d.x = a.x;
                d.y = a.y;
            } else if (index == 29) {
                d.x = mTrail[0].x;
                d.y = mTrail[0].y;
            } else {
                d.x = mTrail[index + 1].x;
                d.y = mTrail[index + 1].y;
            }
            psCopyVec4HiFirst(&spline.mPoints[0], &sVector4(d.x, d.y, 0.0f, 0.0f));
            psCopyVec4HiFirst(&spline.mPoints[1], &sVector4(a.x, a.y, 0.0f, 0.0f));
            psCopyVec4HiFirst(&spline.mPoints[2], &sVector4(b.x, b.y, 0.0f, 0.0f));
            psCopyVec4HiFirst(&spline.mPoints[3], &sVector4(c.x, c.y, 0.0f, 0.0f));
            for (int j = 0; j < 10; j++) {
                sVector4 start;
                sVector4 end;
                splineEvalCatmullRom(spline.mPoints, &start, 0.1f * j);
                splineEvalCatmullRom(spline.mPoints, &end, 0.1f * j + 0.1f);
                s16 line0[2];
                s16 line1[2];
                line0[0] = start.x;
                line0[1] = start.y;
                line1[0] = end.x;
                line1[1] = end.y;
                draw2dLineShorts(line0, line1, gDrawLayerCount - 5, &colour.r);
            }
            colour.a += 12;
            if (++index >= 30) {
                index = 0;
            }
        }
        GXSetLineWidth(width, texOffsets);
        setBlendMode(type, source, destination, logicOp);
    }
    if (++mTrailIndex >= 30) {
        mTrailIndex = 0;
    }
}

// turns the lock sprite while the controller is active (a turn a second, half of it unless mbTargetInReach)
void cHUDReticule::updateSpin() {
    if (mpPlayer->mActive) {
        f32 dt = gFrameTime;
        f32 step = 6.2831855f * dt;
        if (!mpPlayer->mbTargetInReach) {
            step *= 0.5f;
        }
        mSpin += step;
    } else {
        mSpin = 0.0f;
    }
}

static u8 sWasActive;  // the controller's mActive at the last updateLockScale
// not read or written
__declspec(export) u32 sReticuleUnusedWord;

// when the controller becomes active the lock sprite starts at scale 5 and alpha 0, shrinks to 1 and fades
// to 0.75; inactive, both are 1; flash() makes the next scale 2
void cHUDReticule::updateLockScale() {
    if (!sWasActive && mpPlayer->mActive) {
        mLockScale = 5.0f;
        mLockAlpha = 0.0f;
    }
    if (!mpPlayer->mActive) {
        mLockScale = 1.0f;
        mLockAlpha = 1.0f;
    }
    f32 dt = gFrameTime;
    mLockScale -= 3.0f * (4.0f * dt);
    f32 frame = gFrameTime;
    mLockAlpha += 2.0f * frame;
    mLockScale = clampInPlaceBySteps(mLockScale, 1.0f, 5.0f);
    mLockAlpha = clampInPlaceBySteps(mLockAlpha, 0.0f, 0.75f);
    u8 flash = mFlash;
    sWasActive = mpPlayer->mActive;
    if (flash) {
        mLockScale = 2.0f;
        mFlash = 0;
    }
}

inline void cHUDReticule::spinSprite(cSprite* sprite) {
    sVec2 rotation;
    rotation.x = sin(mSpin);
    rotation.y = cos(mSpin);
    setRotation(sprite, rotation);
}

void cHUDReticule::drawLock() {
    if (mpLockTarget) {
        u8 aiming = mpPlayer->mbAimLocked;
        sVec2 lockPos = mLockPos;
        if (unitArmiesAreEqualOrArmy5(mpLockTarget, mpHUD->mpOwnUnit, 1) || unitIsHostileTo(mpLockTarget, mpHUD->mpOwnUnit)) {
            cReticuleState* state = mpHUD->mVariables->m_ReticuleStateData[mState];
            cSprite* sprite = state->m_secondarySprite;
            if (!mpPlayer->mActive) {
                sprite = state->m_secondaryNonLockSprite;
            }
            updateSpin();
            updateLockScale();
            if (mHasLock && sprite) {
                spinSprite(sprite);
                if (!mpLockTarget->getInfo()->mNonTargetable) {
                    sU8Color colour;
                    if (mpPlayer->mbTargetInReach) {
                        colour = lockColour(mpLockTarget, mpPlayer->mpOwnUnit);
                    } else {
                        colour.b = 0x4B;
                        colour.g = 0x4B;
                        colour.r = 0x4B;
                    }
                    colour.a = 0xFF;
                    colour.a = colour.a * mAlphaScale;
                    colour.a = colour.a * mLockAlpha;
                    if (!mpPlayer->mActive) {
                        sprite->setPos(mLockPos);
                    } else {
                        sprite->setPos(mAimPos);
                    }
                    sprite->mOrder = gDrawLayerCount - 5;
                    sprite->setColour(colour);
                    sprite->setScale(mLockScale);
                    drawState(sprite);
                }
            }
            if (!mpPlayer->mActive) {
                drawLockIndicator(mpLockTarget, mLockPos);
            } else {
                drawLockIndicator(mpLockTarget, mAimPos);
            }
        }
        if (!mpLockTarget->getInfo()->mNonTargetable && (!aiming || (mpTarget && unitIsHostileTo(mpLockTarget, mpTarget)))) {
            hudDrawTargetMarker(mpLockTarget, lockPos, getAlphaScale(), mpHUD);
        }
    }
}

// the HUD's lock indicator (widget 0xE5) over the lock target while it stays the same and is in range,
// pulsing by the target's recent hit timer, faded unless the aim is on it
void cHUDReticule::drawLockIndicator(cOrderUnit* target, sVec2 pos) {
    if (target == mpLastLock && target && unitIsHostileTo(target, mpHUD->mpOwnUnit) && !target->getInfo()->mNonTargetable) {
        cSprite* sprite = mpHUD->getWidget(0xE5);
        sprite->setScale(sLockIndicatorScale);
        if (asUnit(target)->mRecentHitTimer > 0.0f && mpPlayer->mbTargetInReach) {
            f32 wave = sin(6.2831855f * (asUnit(target)->mRecentHitTimer / 0.5f));
            sprite->setScale(1.25f * std::fabs(wave));
        }
        sU8Color colour;
        colour.r = 0xF0;
        colour.g = 0x20;
        colour.b = 0x16;
        colour.a = 0xFF;
        if (!getAimedTarget()) {
            colour.a = 0x80;
        }
        if (!mpPlayer->mbTargetInReach) {
            sprite->setScale(sprite->mScale * 1.5f);
            colour.r = colour.g = colour.b = 0xA0;
        }
        sprite->mOrder = gDrawLayerCount - 5;
        sprite->setColour(colour);
        sprite->setPos(pos);
        sprite->draw(0, 0, 0);
    }
    mpLastLock = target;
}

// the primary sprite at the aim point, in the target's colour or (aiming at the lock target) kColourByteRed's,
// unless the controller is active with a target
void cHUDReticule::drawSimple() {
    if (mpPlayer->mActive && mpPlayer->mTimer.mpTarget) {
        return;
    }
    cSprite* sprite = mpHUD->mVariables->m_ReticuleStateData[mState]->m_primarySprite;
    if (sprite) {
        sU8Color colour;
        if (!getAimedTarget()) {
            colour.r = mColour.r;
            colour.g = mColour.g;
            colour.b = mColour.b;
        } else {
            colour.r = kColourByteRed[0];
            colour.g = kColourByteRed[1];
            colour.b = kColourByteRed[2];
        }
        colour.a = 0xFF;
        colour.a = colour.a * mAlphaScale;
        sprite->mFlags &= ~SPRPROP_ADDITIVE;
        sprite->setPos(mAimPos);
        sprite->mOrder = gDrawLayerCount - 5;
        sprite->setColour(colour);
        drawState(sprite);
    }
}

// hudDrawTargetMarker at the target's aim point while the controller aims (mbAimLocked) at a targetable target
void cHUDReticule::drawTargetMarker() {
    if (mpPlayer->mbAimLocked && mpTarget && !mpTarget->getInfo()->mNonTargetable) {
        sVector4 point;
        mpTarget->getAimPoint(&point, unitSelectWeapon(mpPlayer->mpOwnUnit, 1), 0);
        sVec2 pos;
        hudProjectPointToScreen(&pos, &point, mpHUD->mHUDNumber);
        hudDrawTargetMarker(mpTarget, pos, getAlphaScale(), mpHUD);
    }
}

cOrderUnit* cHUDReticule::getAimedTarget() {
    return lengthSquared(mLockPos - mAimPos) < sAimReachSquared ? mpLockTarget : 0;
}

void cHUDReticule::flash() {
    mFlash = 1;
}

// The reticule drawers of the four game state tables of cControllerStateSets; draw is the same for all:
// the simple reticule while the own unit's camera has flag 8, else drawFull and the power bars
class cControllerSet1ReticuleDrawer : public cReticuleDrawer {
public:
    virtual void draw(cHUDReticule* reticule);
    virtual void drawBaseReticule(cHUDReticule* reticule);     // drawSimple while the HUD's entity is not active
};

class cControllerSet2ReticuleDrawer : public cReticuleDrawer {
public:
    virtual void draw(cHUDReticule* reticule);
    virtual void drawBaseReticule(cHUDReticule* reticule);     // drawSimple
};

class cPointerReticuleDrawer : public cReticuleDrawer {
public:
    virtual void draw(cHUDReticule* reticule);
    virtual void drawBaseReticule(cHUDReticule* reticule);     // drawSimple
};

class cStickReticuleDrawer : public cReticuleDrawer {
public:
    virtual void draw(cHUDReticule* reticule);
    virtual void drawBaseReticule(cHUDReticule* reticule);     // nothing
};

static inline void drawReticule(cHUDReticule* reticule) {
    if (!(asUnit(reticule->mpPlayer->mpOwnUnit)->mpPlayer->mpCamera->mFlags & 8)) {
        reticule->drawFull();
        reticule->drawPowerBars();
    } else {
        reticule->drawSimple();
    }
}

void cControllerSet1ReticuleDrawer::draw(cHUDReticule* reticule) {
    drawReticule(reticule);
}

void cControllerSet2ReticuleDrawer::draw(cHUDReticule* reticule) {
    drawReticule(reticule);
}

void cPointerReticuleDrawer::draw(cHUDReticule* reticule) {
    drawReticule(reticule);
}

void cStickReticuleDrawer::draw(cHUDReticule* reticule) {
    drawReticule(reticule);
}

void cControllerSet1ReticuleDrawer::drawBaseReticule(cHUDReticule* reticule) {
    if (!reticule->mpHUD->getUnitSelector()->mActive) {
        reticule->drawSimple();
    }
}

void cControllerSet2ReticuleDrawer::drawBaseReticule(cHUDReticule* reticule) {
    reticule->drawSimple();
}

void cPointerReticuleDrawer::drawBaseReticule(cHUDReticule* reticule) {
    reticule->drawSimple();
}

void cStickReticuleDrawer::drawBaseReticule(cHUDReticule*) {
}

cHUDReticule::~cHUDReticule() {
}

// ---- cHUDSoundBlock ----

REFLECT_REGISTER_PROPERTY(cHUDSoundBlock)

REFLECT_SAVE(cHUDSoundBlock)

REFLECT_CREATE(cHUDSoundBlock)

REFLECT_ISKINDOF(cHUDSoundBlock, cBase)

REFLECT_RESOLVE(cHUDSoundBlock, cBase)

REFLECT_GET_CLASS(cHUDSoundBlock)

REFLECT_PROPERTIES(cHUDSoundBlock, cBase)

cHUDSoundBlock::cHUDSoundBlock() {
    mCall = 0;
    mSend = 0;
    mMoveSelection = 0;
    mNegativeMoveSelection = 0;
    mSelectItem = 0;
    mEnterLookMode = 0;
    mExitLookMode = 0;
    mTargetLock = 0;
    mControlTransfer = 0;
    mIncomingRadioMessage = 0;
    mLeavingMissionArea = 0;
    mMissileWarning = 0;
    mSendToAttack = 0;
    mDismiss = 0;
    mPrimaryObjectiveComplete = 0;
    mSecondaryObjectiveComplete = 0;
    mPauseTransition = 0;
    mPauseConfirm = 0;
    mPauseCancel = 0;
    mPauseNavigate = 0;
    mPausePopUp = 0;
    mStackExpand = 0;
    mStackCollapse = 0;
    mClearMessageQue = 0;
    mInstallationCaptureAlarmPlayer = 0;
    mInstallationCaptureAlarmEnemy = 0;
    mInstallationCapturedByPlayer = 0;
    mInstallationCapturedByEnemy = 0;
    mSonarPing = 0;
    mEnterMeleeCamMode = 0;
    mExitMeleeCamMode = 0;
    mTransfer = 0;
    mLockOn = 0;
    mLockOff = 0;
    mMissileLockLost = 0;
    mFacilitiesUnitRespawn = 0;
    mOxygenLow = 0;
    mUnitDied = 0;
    mLowHealth = 0;
    mCoopMarkerPlaced = 0;
    mTorpedoWarning = 0;
    mTorpedoLockLost = 0;
    mIneffectiveAttack = 0;
}

int cHUDSoundBlock::getPool() {
    return 1;
}

void cHUDSoundBlock::endCreate() {
}

// the sound of the id (its member's index) at the position, without owner or callback
extern "C" int soundBlockPlay(cHUDSoundBlock* block, int id, const sVector4* position) {
    return soundBlockPlaySound(block, id, position, 0, 0);
}

// the sound of the id (the index of its member from mCall), played with the tag 'HUD0'
extern "C" int soundBlockPlaySound(cHUDSoundBlock* block, int id, const sVector4* position, int a, int b) {
    cSoundBase* sound = (&block->mCall)[id];
    if (sound) {
        return soundPlay(sound, 0x48554430, (void*)b, position, (void (*)(void*))a, 0, 0, 0);
    }
    return 0;
}

cHUDSoundBlock::~cHUDSoundBlock() {
}

// ---- reflection statics and property table ----
// The 43 properties are split over two registrars.
REFLECT_STATICS(cHUDSoundBlock, cBase, cHUDSoundBlock::create, cTypeLink(0))

#define SOUND_PROPERTY(Member) REFLECT_PROPERTY(cObjectPropertyDef, cHUDSoundBlock, "cSoundBase", Member, 1, 4)

REFLECT_REGISTRAR(cHUDSoundBlockRegistrar, sHUDSoundBlockRegistrar)

inline cHUDSoundBlockRegistrar::cHUDSoundBlockRegistrar() {
    SOUND_PROPERTY(mCall);
    SOUND_PROPERTY(mSend);
    SOUND_PROPERTY(mMoveSelection);
    SOUND_PROPERTY(mNegativeMoveSelection);
    SOUND_PROPERTY(mSelectItem);
    SOUND_PROPERTY(mEnterLookMode);
    SOUND_PROPERTY(mExitLookMode);
    SOUND_PROPERTY(mTargetLock);
    SOUND_PROPERTY(mControlTransfer);
    SOUND_PROPERTY(mIncomingRadioMessage);
    SOUND_PROPERTY(mLeavingMissionArea);
    SOUND_PROPERTY(mMissileWarning);
    SOUND_PROPERTY(mSendToAttack);
    SOUND_PROPERTY(mIneffectiveAttack);
    SOUND_PROPERTY(mDismiss);
    SOUND_PROPERTY(mPrimaryObjectiveComplete);
    SOUND_PROPERTY(mSecondaryObjectiveComplete);
    SOUND_PROPERTY(mPauseTransition);
    SOUND_PROPERTY(mPauseConfirm);
    SOUND_PROPERTY(mPauseCancel);
    SOUND_PROPERTY(mPauseNavigate);
    SOUND_PROPERTY(mPausePopUp);
}

REFLECT_REGISTRAR_CLASS(cHUDSoundBlockRegistrar2)
struct cHUDSoundBlockRegistrar2Object : cHUDSoundBlockRegistrar2 {};
static cHUDSoundBlockRegistrar2Object sHUDSoundBlockRegistrar2;

inline cHUDSoundBlockRegistrar2::cHUDSoundBlockRegistrar2() {
    SOUND_PROPERTY(mStackExpand);
    SOUND_PROPERTY(mStackCollapse);
    SOUND_PROPERTY(mClearMessageQue);
    SOUND_PROPERTY(mInstallationCaptureAlarmPlayer);
    SOUND_PROPERTY(mInstallationCaptureAlarmEnemy);
    SOUND_PROPERTY(mInstallationCapturedByPlayer);
    SOUND_PROPERTY(mInstallationCapturedByEnemy);
    SOUND_PROPERTY(mSonarPing);
    SOUND_PROPERTY(mEnterMeleeCamMode);
    SOUND_PROPERTY(mExitMeleeCamMode);
    SOUND_PROPERTY(mTransfer);
    SOUND_PROPERTY(mLockOn);
    SOUND_PROPERTY(mLockOff);
    SOUND_PROPERTY(mMissileLockLost);
    SOUND_PROPERTY(mFacilitiesUnitRespawn);
    SOUND_PROPERTY(mOxygenLow);
    SOUND_PROPERTY(mUnitDied);
    SOUND_PROPERTY(mLowHealth);
    SOUND_PROPERTY(mCoopMarkerPlaced);
    SOUND_PROPERTY(mTorpedoWarning);
    SOUND_PROPERTY(mTorpedoLockLost);
}
