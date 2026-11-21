// cTroopControlOrder: the order of a player-controlled troop (ACTION_STATE_PLAYER_IS_TROOP), and its message handler list.
#include "game/cObject.h"
#include "game/net/cTroopControlOrder.h"
#include "game/net/cPadControlOrder.h"
#include "game/net/cNetObject.h"
#include "game/net/event_ids.h"
#include "game/net/net6_calls.h"
#include "game/net/cCoverObject.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cCoverPointBase.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/kuju_ps.h"
#include "game/cUnitCarrier.h"
#include "game/cUnit.h"
#include "game/cAnimatedModel.h"
#include "game/cCharacter.h"
#include "game/cCapturePoint.h"
#include "game/cHUD.h"
#include "game/cCheatCodeReader.h"
#include "game/cUnitNetSender.h"
#include "game/cObjectId.h"
#include "game/cProbeHit.h"                     // gNoObject
#include "game/sPlayerSettingsValues.h"
#include "game/cCharacterMovementController.h"
#include "game/zoneProjection.h"
#include "game/msl_math_calls.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/relation_calls.h"
#include "game/net/cPlayerController.h"
#include "game/net/cMissionEndMessage.h"
#include "game/net/cPlayerRollOrder.h"
#include "game/net/cPlayerCombatDiveOrder.h"
#include "game/net/cPlayerSwimOrder.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cPlayerBackJumpOrder.h"
#include "game/net/cGame.h"
#include "game/net/sUnitProfile.h"
#include "game/net/cMsgQueue.h"
#include "game/cAdvancedWeapon.h"
#include "game/vec_inlines.h"
#include "game/unit_inlines.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cInputHelpers.h"

// normalizeXyz (include/game/zoneProjection.h) with a Newton square root, for findCoverAgainst
static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, psSqrtNewton(psLengthSq3(&v)));
}

f32 gCoverSeekStickForward = 0.125f;  // the update's thresholds (this and the seven below)
f32 gCoverSeekStickTurn = 0.125f;
f32 gCoverSeekStickSideways = 0.125f;
f32 gCoverHoldStickForward = 0.5f;
f32 gCoverHoldStickSideways = 0.5f;
f32 gCoverSearchRadius = 4.0f;
f32 gCoverSearchDelayAfterMove = 0.5f;
f32 gCoverHoldTime = 0.25f;
extern f32 gGameTime;                        // game time (seconds)
extern f32 gFrameRate;
extern f32 gFrameTime;                        // time of one frame
extern f32 kCameraSlideThreshold;
extern f32 gJumpHeightScale;

class cAdvancedWeapon;

extern "C" {
f32 gameGetTimeSeconds();                              // the float gGameTime
int unitCanFireSelectedWeapon(cOrderUnit* unit);
int unitIsInHighCover(cOrderUnit* unit);
int unitWeaponOutsideGroundGap(cOrderUnit* unit);
int weaponIsAiming(cAttachedWeapon* weapon);           // the byte at +4 of the weapon
void weaponSetAiming(cAttachedWeapon* weapon, int value);
bool weaponLeadTargetAimPoint(cAttachedWeapon* weapon, cOrderUnit* target, sVector4* hit, int);
void orderSendMessageToNearbyUnits(cOrder* behaviour, cOrderUnit* target);
cOrderUnit* getAimedTarget__12cHUDReticuleFv(void* view);
void characterUpdateLastAim(cOrderUnit* unit);
float __fabsf(float x);
}

// the type id of the message classes (the statics live with the message senders)
extern s8 gOutOfBoundsMessageTypeIdGuard;
extern s32 gOutOfBoundsMessageTypeId;
template <class M> int msgTypeId();
template <> inline int msgTypeId<cOutOfBoundsMessage>() { return getMsgTypeId(gOutOfBoundsMessageTypeIdGuard, gOutOfBoundsMessageTypeId); }
template <> inline int msgTypeId<cFallingMessage>() { return getMsgTypeId(gFallingMessageTypeIdGuard, gFallingMessageTypeId); }

bool cTroopControlOrder::onOutOfBoundsMessage(cOutOfBoundsMessage* msg) {
    return onMsgA(msg);
}

cTroopControlOrder::cTroopControlOrder(cOrderUnit* owner) : cOrder(owner, 4, 0) {
    mbAimPoseSet = 0;
    mbInCover = 0;
    mbMovingToCover = 0;
    mPitchFollower.mStepScale = 1.0f;
    mPitchOffset = 0.0f;
    mCoverTimeout = 0.0f;
    mpCover = 0;
    mSlot = 0;
    mbAimingAtPicked = 0;
    mLastJumpTime = -1.0f;
    mPitchFollower.mSpeed = 0.0f;
    mPitchFollower.mLimit = 0.034906585f;
    mPitchFollower.mStepFraction = 0.15f;
    mPitchFollower.mWrapAngle = 1;
}

cTroopControlOrder::~cTroopControlOrder() {
    cTroopAnimationStateMachine* leader = mpOwner->getAnimationStateMachine();
    if (leader && leader->mOverlayKind == 7) {
        leader->setOverlay(1);
    }
    releaseCover();
}

// the game time
static inline f32 gameSeconds() { return gGameTime; }

// |value| read through a reference
static inline f32 absOf(const f32& value) { return __fabsf(value); }

// the update of the unit the player drives on foot: the end-of-mission messages, the cover reservation, the roll and turn
// orders (the side and forward inputs), the aim of the weapon and the movement through the controller (characterControllerSetVelocityAndTurn)
bool cTroopControlOrder::update(f32 dt) {
    cActionStack* actions;
    cPlayerController* pad;
    if (gGame.mVictoryArmy != -1) {
        cMissionEndMessage message(gGame.mVictoryArmy, 0, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    cOrderUnit* owner = mpOwner;
    if (gGame.mVictoryDanceArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mVictoryDanceArmy, 1, 0);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    if (gGame.mDefeatLamentArmy == owner->mArmy) {
        cMissionEndMessage message(gGame.mDefeatLamentArmy, 0, 1);
        message.dispatch(queueOf(mpOwner));
        return false;
    }
    actions = mpActions;
    cCharacterMovementController* mover = owner->getMoveController();
    cUnitNetSender* net = 0;
    if (gGame.mIsNetworkGame) {
        cUnitNetSender* state = mpOwner->mpNetSender;
        if (state) {
            net = state;
        }
    }
    mActionMode = 0;
    if (mover->isSwimming()) {
        cPlayerSwimOrder* order = new cPlayerSwimOrder(mpOwner);
        if (order) {
            releaseCover();
            actionStackPushAction(actions, order);
        }
        return false;
    }
    pad = mpOwner->mpController;
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (pad->mFlags178C) {
        mbAimingAtPicked = 0;
    }
    if (tryTransferPlayer(pad)) {
        if (weapon) {
            weapon->stopFiring();
            mbAimingAtPicked = 0;
        }
        if (mbInCover) {
            mbInCover = 0;
            mbMovingToCover = 0;
            animEnterState(mpOwner->getAnimationStateMachine(), 1, 1.0f);
        }
        return false;
    }
    mpOwner->mbTransferReady = 1;
    f32 ahead = inputOf(pad, 18);
    f32 back = inputOf(pad, 19);
    f32 forward = ahead - back;
    f32 turnLeft = inputOf(pad, 20);
    f32 turnRight = inputOf(pad, 21);
    f32 turn = turnRight - turnLeft;
    f32 left = inputOf(pad, 22);
    f32 right = inputOf(pad, 23);
    f32 sideways = right - left;
    bool sideOk = true;
    if (pad->interaction().mbCanUseCursor) {
        f32 sideMagnitude = std::fabs(sideways);
        sideOk = sideMagnitude >= 0.5f;
    }
    if (inputOf(pad, 26) && forward < 0.0f) {
        pad->mItem1A.mState1 = 0;
        if (weapon) {
            weapon->stopFiring();
        }
        cPlayerBackJumpOrder* order = new cPlayerBackJumpOrder(mpOwner);
        if (order) {
            mActionMode = 10;
            releaseCover();
            actionStackPushAction(actions, order);
            return false;
        }
    }
    if ((inputOf(pad, 56) && (right - left) > gPlayerSettings->MIN_VALUE_ROLL_STRAFE_LR) ||
        (inputOf(pad, 57) && (left - right) > gPlayerSettings->MIN_VALUE_ROLL_STRAFE_LR)) {
        if (sideOk && pad->mbSideDodgeReady) {
            if (weapon) {
                weapon->stopFiring();
                mbAimingAtPicked = 0;
            }
            cOrder* order = 0;
            if (std::fabs(right - left) > gPlayerSettings->MIN_VALUE_ROLL_STRAFE_LR) {
                pad->mbSideDodgeReady = 0;
                order = new cPlayerCombatDiveOrder(mpOwner, right > left);
                mActionMode = right > left ? 6 : 5;
            } else if (forward != 0.0f) {
                order = new cPlayerRollOrder(mpOwner, forward < 0.0f, pad->mpPicked);
                mActionMode = forward < 0.0f ? 8 : 7;
            }
            if (order) {
                characterUpdateLastAim(mpOwner);
                releaseCover();
                actionStackPushAction(actions, order);
                return false;
            }
        }
    }
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    bool pressed;
    if (carrierIsCarrierNear(this)) {
        pressed = pad->mItemDisabled35 ? 0 : pad->mItem35.mState1;
    } else {
        pressed = pad->mItemDisabled36 ? 0 : pad->mItem36.mState1;
    }
    if (pressed && forward >= 0.0f && !sideOk) {
        pad->mItem35.mState1 = 0;
        if (weapon) {
            weapon->stopFiring();
        }
        if (forward < 0.0f) {
            animation->play(0x14, 1.0f);
            mActionMode = 9;
        } else if (!gGame.mIsNetworkGame || mLastJumpTime < 0.0f || gameSeconds() > 1.75f + mLastJumpTime) {
            mLastJumpTime = gameSeconds();
            f32 rect[4];
            cOrderUnit* unit = mpOwner;
            rect[0] = unit->mRect.x;
            rect[1] = unit->mRect.y;
            rect[2] = unit->mRect.z;
            rect[3] = unit->mRect.w;
            rect[1] = mpOwner->getTypeData()->mJumpHeight;
            cPlayerJumpOrder* order = new cPlayerJumpOrder(mpOwner, rect, false, 0, 0.0f, 0);
            if (order) {
                characterUpdateLastAim(mpOwner);
                releaseCover();
                actionStackPushAction(actions, order);
                mActionMode = 2;
            }
            return false;
        }
    }
    f32 now = gameGetTimeSeconds();
    if (mpCover) {
        if (std::fabs(forward) < gCoverHoldStickForward && std::fabs(sideways) < gCoverHoldStickSideways) {
            mCoverTimeout = now + gCoverHoldTime;
        }
        if (now > mCoverTimeout || !coverIsSlotSuitable(this, mpCover, mSlot, 1)) {
            releaseCover();
        }
    } else if (std::fabs(forward) < gCoverSeekStickForward && std::fabs(turn) < gCoverSeekStickTurn && std::fabs(sideways) < gCoverSeekStickSideways) {
        if (now > mCoverTimeout) {
            if (!coverSearchWithinRadius(this, gCoverSearchRadius)) {
                mCoverTimeout = 0.25f + now;
            }
        }
    } else {
        mCoverTimeout = now + gCoverSearchDelayAfterMove;
    }
    if (net) {
        net->mbFiredThisFrame = 0;
    }
    bool fired = aimAndFire(weapon, dt);
    f32 pitchDown = inputOf(pad, 25);
    f32 pitchUp = inputOf(pad, 24);
    f32 pitch = pitchUp - pitchDown;
    sVector4 aim = mpOwner->mAimAngles;
    f32 frameTime = gFrameTime;
    f32 scaled = pitch * gPlayerSettings->LOOK_FACTOR_PER_FRAME;
    aim.x -= mPitchOffset;
    mPitchOffset += 30.0f * (scaled * frameTime);
    pitch = 0.0f;
    controllerScalePitchStep(pad, &pitch, 0, 1, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, aim.x);
    if (pad->mAutoLevelState == 2) {
        angleFollowerUpdate(&mPitchFollower, 0.0f, mPitchOffset);
        f32 delta = mPitchFollower.mSpeed;
        mPitchOffset += delta;
    }
    u8 held = pad->mbAimLocked;
    if (held == 0 && mbLastAimLocked != held) {
        mPitchOffset = 0.0f;
    }
    mbLastAimLocked = held;
    pitch = pitch + mPitchOffset;
    if (absOf(pitch) > gPlayerSettings->mMinBarrelInput) {
        aim.x = clampInPlace(aim.x + pitch, gPlayerSettings->MIN_CAM_X, gPlayerSettings->MAX_CAM_X);
        psCopyVec4(&mpOwner->mAimAngles, &aim);
    }
    if (weapon && (fired || weaponIsAiming(weapon)) && unitCanFireSelectedWeapon(mpOwner)) {
        animation->setTwistTarget(-aim.x, reinterpret_cast<const sMatrix*>(&weapon->mpNode->mRight));
    }
    if (net) {
        stateSetNone(net);
        cOrderUnit* target = 0;
        if (pad->mActive) {
            target = pad->mTimer.mpTarget;
        }
        if (target) {
            cObjectId id;
            id.mValue = target->mId;
            stateSetObject(net, &id);
        } else {
            stateSetFloat(net, -aim.x);
        }
    }
    sVector4 direction;
    if (mbMovingToCover) {
        if (mpCover) {
            sVector4 slotPosition = mpCover->mCoverSlots[mSlot].mPosition;
            psCopyVec4Ref(&direction, psSub3(slotPosition, mpOwner->mPosition));
            direction.y = 0.0f;
            if (psLengthSq3(&direction) > 0.5f) {
                setLength(direction, 0.25f);
            } else {
                mbInCover = 1;
                mbMovingToCover = 0;
            }
            turn = psDot3(&mpOwner->mRight, &mpCover->mCoverSlots[mSlot].mDirection);
        } else {
            mbInCover = 1;
            mbMovingToCover = 0;
        }
    } else if (mbInCover) {
        if (animation->mState != 0x1C && animation->mState != 0x1D) {
            animation->play(0x1C, 1.0f);
        }
        psCopyVec4(&direction, &gOrigin);
    } else {
        sVector4 input(sideways * mpOwner->getStrafeSpeed(), 0.0f, forward * mpOwner->getForwardSpeed(), 0.0f);
        psXformDirInPlace(&direction, &input, &mpOwner->mRight);
    }
    f32 heading = atan2f(mpOwner->mForward.x, mpOwner->mForward.z);
    controllerRampTurnInput(pad, &turn, 1, gPlayerSettings->LOOK_FACTOR_PER_FRAME, gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME, heading);
    if (mbInCover && mActionMode == 0) {
        mActionMode = 1;
    }
    f32 frameRate = gFrameRate;
    characterControllerSetVelocityAndTurn(mover, &direction, turn * frameRate);
    return false;
}

// the weapon of the unit: aims it by the controller, starts or stops it and tells the animation; the answer says the unit is busy firing or aiming
bool cTroopControlOrder::aimAndFire(cAttachedWeapon* weapon, f32) {
    cPlayerController* pad;
    bool result = false;
    cTroopAnimationStateMachine* animation = mpOwner->getAnimationStateMachine();
    pad = mpOwner->mpController;
    sControllerCameraView* view = pad->mpCamera;
    sVector4 aim = pad->mAimPosition;
    if (!pad->interaction().mbCanUseCursor && view->mCameraSlide > kCameraSlideThreshold && !pad->mpPicked) {
        mpOwner->adjustAimPoint(&aim);
    }
    sVector4 toAim = psSub3Pairs(aim, weapon->mpMount->mPosition);
    divideXyz(toAim, vecLength(&toAim));
    if (psDot3(&toAim, &view->mForward) < 0.75f) {
        sVector4 ahead = psScale4PairsZwOwn(view->mForward, 20.0f);
        psAddVec3(&aim, &aim, &ahead);
    }
    if (weapon) {
        if (weapon->mFlags & 0x40) {
            if (!mbAimPoseSet) {
                animation->changeOverlay(3);
                mbAimPoseSet = 1;
                weaponSetAiming(weapon, 0);
            }
        } else {
            if (weapon->updatePlayerInput(pad)) {
                mbAimingAtPicked = 1;
            }
            if (mbAimingAtPicked) {
                weaponSetAiming(weapon, 1);
                weaponAimAtPickedTarget(this, weapon, animation, pad, &aim);
            } else if (weapon->isAdvanced() && advancedWeaponIsTriggerHeld(reinterpret_cast<cAdvancedWeapon*>(weapon)) &&
                       animation->mpAnimSet->mpSlots[0x50].mpClip) {
                animation->changeOverlay(5);
                weaponSetAiming(weapon, 1);
            } else if (weapon->hasCharge()) {
                weaponSetAiming(weapon, 1);
            } else {
                weaponSetAiming(weapon, 0);
            }
        }
        if (pad->mbLookModifierHeld || (inputOf(pad, 61) != 0.0f && pad->mpPicked && unitOwnersAreHostile(reinterpret_cast<cNetObject*>(pad->mpPicked), reinterpret_cast<cNetObject*>(mpOwner)))) {
            result = true;
        }
        if (pad->mbLookModifierHeld || mpCover) {
            if (!mbInCover) {
                mbMovingToCover = 1;
            }
        } else if (mbInCover) {
            mbMovingToCover = 0;
            mbInCover = 0;
            animation->play(1, 1.0f);
        }
        if (weapon->isAdvanced()) {
            int held;
            if (pad->mItemDisabled32) {
                held = 0;
            } else {
                held = pad->mItem32.mState2;
            }
            if (held) {
                result = true;
            }
        }
    }
    return result;
}

f32 cTroopControlOrder::getDamageScale(int) const {
    if (mbInCover) {
        return 0.75f;
    }
    return 1.0f;
}

extern "C" void weaponAimAtPickedTarget(cTroopControlOrder* self, cAttachedWeapon* weapon, cTroopAnimationStateMachine* animation, cPlayerController* pad, sVector4* aim) {
    cPlayerController* controller;
    self->mbAimPoseSet = 0;
    if (!(weapon->mAmmoInClip > 0 && !(weapon->mFlags & 0x1040)) || (weapon->isAdvanced() && weapon->firesOnRelease())) {
        self->mbAimingAtPicked = 0;
    }
    if (cCheatCodeReader::sInstance->mField48 && pad->mpPicked) {
        cCheatCodeReader::sInstance->sendToUnit(gNoObject);
    }
    bool unchanged = true;
    if (animation->mpAnimSet->mpSlots[0x52].mpClip) {
        if (animation->mOverlayKind != 7) {
            animation->changeOverlay(7);
            unchanged = false;
        }
    } else {
        int playing = animation->mChannel2.mAnim;
        if (playing != 0x1A && playing != 0x33 && playing != 0x8F) {
            int value = unitIsInHighCover(self->mpOwner) ? 10 : 1;
            if (animation->mOverlayKind == 7) {
                animation->setOverlay(value);
            } else {
                animation->changeOverlay(value);
            }
            unchanged = false;
        }
    }
    if (unchanged && animation->isSidewaysOrBlended()) {
        if (weapon->mAmmoInClip > 0 || weapon->mpInfo->mReloadTime <= 0.0f) {
            bool modelFlags = (self->mpOwner->getModel()->mFlags & 0x3C) != 0;
            bool alive = true;
            if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
                alive = reinterpret_cast<cCharacter*>(self->mpOwner)->mCharacterFlags >> 31;
            }
            sVector4 origin;
            if (modelFlags && alive) {
                psCopyVec4(&origin, &weapon->mpNode->mPosition);
            } else {
                cAnimatedModel* model = self->mpOwner->getModel();
                psCopyVec4(&origin, &model->mWorldEntry[0]);
                origin.w = 1.0f;
            }
            sVector4 delta = psSub3Pairs(*aim, origin);
            controller = self->mpOwner->mpController;
            if (controller->mpCamera->mCameraSlide > kCameraSlideThreshold) {
                if (psDot3(&delta, &self->mpOwner->mForward) < 0.0f || psLengthSq3(&delta) <= 25.0f) {
                    sVector4 point = psAdd3(origin, psScale4(self->mpOwner->mForward, 5.0f));
                    psCopyVec4(&delta, &psSub3Pairs(point, origin));
                }
            }
            if (unitWeaponOutsideGroundGap(self->mpOwner)) {
                cOrderUnit* target;
                bool useSelection = controller->interaction().mbCanUseCursor && controller->mActive;
                if (useSelection) {
                    target = controller->mTimer.mpTarget;
                } else {
                    target = controller->mpPicked;
                }
                if (!target && (weapon->mpInfo->mFlagsF4 & 0x8000)) {
                    target = getAimedTarget__12cHUDReticuleFv(controller->mpHUD->mpReticule);
                }
                cObjectIdRef hit;
                s32 hitValue;   // the hit's id, kept for both tests
                if (target) {
                    sVector4 point;
                    if (!weaponLeadTargetAimPoint(weapon, target, &point, 0)) {
                        target->getAimPoint(&point, weapon, 0);
                    }
                    psCopyVec4Pairs(delta, &psSub3Pairs(point, origin));
                    cObjectIdRef id;
                    id.mValue = target->mId;
                    hit = weapon->fireShot(id, &delta);
                    hitValue = hit.mValue;
                    if (hitValue != gNoObject[0] && !target->isKindOf(&cCapturePoint::sClass) &&
                        unitOwnersAreHostile(reinterpret_cast<cNetObject*>(target), reinterpret_cast<cNetObject*>(self->mpOwner))) {
                        orderSendMessageToNearbyUnits(self, target);
                    }
                } else {
                    cObjectIdRef none;
                    none.mValue = gNoObject[0];
                    hit = weapon->fireShot(none, &delta);
                    hitValue = hit.mValue;
                }
                if (hitValue != gNoObject[0] || (weapon->mFlags & 0x1000)) {
                    self->mbAimingAtPicked = 0;
                }
            } else {
                self->mbAimingAtPicked = 0;
            }
        }
    }
}

// the take-cover behaviour answers this message by starting a cPlayerJumpOrder action at the unit's rect (update starts the same one)
bool cTroopControlOrder::onFallingMessage(cFallingMessage* msg) {
    cActionStack* actions = mpActions;
    cAttachedWeapon* weapon = unitSelectWeapon(mpOwner, 1);
    if (weapon) {
        weapon->stopFiring();
    }
    f32 rect[4];
    cOrderUnit* unit = mpOwner;
    rect[0] = unit->mRect.x;
    rect[1] = unit->mRect.y;
    rect[2] = unit->mRect.z;
    rect[3] = unit->mRect.w;
    rect[1] = gJumpHeightScale * mpOwner->getTypeData()->mJumpHeight;
    cPlayerJumpOrder* order = new cPlayerJumpOrder(mpOwner, rect, false, 0, 0.0f, 0);
    if (order) {
        releaseCover();
        actionStackPushAction(actions, order);
    }
    return false;
}

extern "C" bool sphereQueryTakeFreeCoverSlot(sVector4* sphere, void* user) {
    sCollisionShape* shape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50);   // the query passes &shape->mSphere
    cTroopControlOrder* self = static_cast<cTroopControlOrder*>(user);
    if (shape && self) {
        cDestroyableObject* cover = reinterpret_cast<cDestroyableObject*>(shape->mpOwner);
        if (!cover->isCoverUsedBy(reinterpret_cast<cNetObject*>(self->mpOwner))) {
            for (u32 slot = 0; slot < cover->mNumCoverSlots; slot++) {
                if (!cover->isCoverSlotTaken(slot) && coverIsSlotSuitable(self, cover, slot, 0)) {
                    self->setCover(cover, slot);
                    return false;
                }
            }
        }
    }
    return true;
}

extern "C" int coverSearchWithinRadius(cTroopControlOrder* self, f32 radius) {
    sVector4 sphere;
    psCopyVec4Pairs(sphere, &self->mpOwner->mPosition);
    sphere.w = radius;
    worldQuerySphere(gWorld, &sphere, 0x4000, sphereQueryTakeFreeCoverSlot, self, 3);
    return 0;
}

// the slot argument is mSlot read back after its store
void cTroopControlOrder::setCover(cDestroyableObject* cover, u8 slot) {
    mpCover = cover;
    mSlot = slot;
    destroyableObjectOccupyCoverSlot(reinterpret_cast<cCoverObject*>(cover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
}

extern "C" bool coverIsSlotSuitable(cTroopControlOrder* self, cDestroyableObject* cover, u8 slot, int) {
    if (cover && objectIsLive(reinterpret_cast<cObject*>(cover))) {
        sCoverSlot* place = &cover->mCoverSlots[slot];
        const sMatrix* placement = reinterpret_cast<const sMatrix*>(&self->mpOwner->mRight);
        f32 arc = cover->mpShape->mCoverPointBase[slot]->mArcOfProtection;
        if (psDot3(&placement->mRow[2], &place->mDirection) > arc) {
            sVector4 delta = psSub3Pairs(placement->mRow[3], place->mPosition);
            if (psLengthSq3(&delta) < gCoverSearchRadius * gCoverSearchRadius) {
                return true;
            }
        }
    }
    return false;
}

void cTroopControlOrder::releaseCover() {
    if (mpCover) {
        destroyableObjectVacateCoverSlot(reinterpret_cast<cCoverObject*>(mpCover), mSlot, reinterpret_cast<cNetObject*>(mpOwner));
    }
    mpCover = 0;
    mSlot = 0;
    mCoverTimeout = 0.0f;
}

// the reserved slot's cover point is high cover
int cTroopControlOrder::isInHighCover() {
    if (mpCover) {
        return mpCover->mpShape->mCoverPointBase[mSlot]->mHighCover != 0;
    }
    return 0;
}

// the reserved cover when the point lies in the protected arc of the slot (no point: the cover itself), else 0
// a cover point's arc of protection
static inline f32 arcOf(const cCoverPointBase* point) {
    return point->mArcOfProtection;
}

void* cTroopControlOrder::findCoverAgainst(const sVector4* point) const {
    if (mpCover) {
        if (point) {
            sVector4 direction = psSub3Pairs(*point, mpCover->mPosition);
            sCoverSlot* place = &mpCover->mCoverSlots[mSlot];
            normalizeXyzNewton(direction);
            if (psDot3(&place->mDirection, &direction) < arcOf(mpCover->mpShape->mCoverPointBase[mSlot])) {
                return 0;
            }
        }
        return mpCover;
    }
    return 0;
}

// how far the reservation has run down (0..1)
f32 cTroopControlOrder::getCoverProgress() const {
    if (mpCover && mbInCover) {
        f32 remaining = mCoverTimeout - gameGetTimeSeconds();
        f32 t = 1.0f - remaining / gCoverHoldTime;
        return clampByNamedDifferences(t, 0.0f, 1.0f);
    }
    return 0.0f;
}

// the search of: the unit that looks for a carrier and the answer
struct sCarrierSearch {
  cOrderUnit* mpUnit;
  u8 mFound;
};

// the model's radius (an inline read: loaded after the 3.0)
static inline f32 radiusOf(const cAnimatedModel* model) { return model->mBoundingRadius; }
extern "C" int carrierIsCarrierNear(cTroopControlOrder* self) {
    sCarrierSearch search;
    sVector4 sphere;
    cAnimatedModel* model = self->mpOwner->mpModel;
    sphere.x = model->mWorldEntry[0];
    sphere.y = model->mWorldEntry[1];
    sphere.z = model->mWorldEntry[2];
    sphere.w = radiusOf(model);
    sphere.w *= 3.0f;
    search.mpUnit = self->mpOwner;
    search.mFound = 0;
    worldQuerySphere(gWorld, &sphere, 0x21C23, carrierQueryFlagCarrierWithSeat, &search, 3);
    return search.mFound;
}

extern "C" bool carrierQueryFlagCarrierWithSeat(sVector4* sphere, void* user) {
    sCarrierSearch* search = static_cast<sCarrierSearch*>(user);
    cPhysicsObject* object = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - 0x50)->mpOwner;   // the query passes &shape->mSphere
    cOrderUnit* view = reinterpret_cast<cOrderUnit*>(object);
    if (view != search->mpUnit && view->isKindOf(&cUnitCarrier::sClass) && objectIsLive(reinterpret_cast<cObject*>(view))) {
        if (object->mTeam == search->mpUnit->getArmy() || ((object->mFlags2EC & 0x100000) && !view->isManned())) {
            if (view->getSeats()->getBoardingSeat(search->mpUnit) != -1) {
                search->mFound = 1;
                return false;
            }
        }
    }
    search->mFound = 0;
    return true;
}

void* cTroopControlOrder::getClassId() {
    return &gTroopControlOrderMsgClassId;
}

int cTroopControlOrder::getOrderType() const {
    return 0x18;
}

// builds the handler list and the two message nodes
cMsgClassId gTroopControlOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cTroopControlOrder, cOutOfBoundsMessage> sOutOfBoundsMessageNode(gTroopControlOrderMsgClassId, msgTypeId<cOutOfBoundsMessage>(), &cTroopControlOrder::onOutOfBoundsMessage);
static cMsgNode<cTroopControlOrder, cFallingMessage> sFallingMessageNode(gTroopControlOrderMsgClassId, msgTypeId<cFallingMessage>(), &cTroopControlOrder::onFallingMessage);
