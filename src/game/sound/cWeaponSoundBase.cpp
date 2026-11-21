// The water vehicle's spray sounds (cWaterVehicleSounds), the follower of the waypoint chain (cWaypointFollower) and cWeaponSoundBase.
#include "game/cWeaponSoundBase.h"         // the vtables come out last defined class first: before
#include "game/cWaterVehicleSounds.h"
#include "game/cWaypointFollower.h"
#include "game/cWaterVehicleSoundBase.h"
#include "game/cWaypoint.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSoundBase.h"
#include "game/cEnumDescriptor.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/frame_time.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/spline.h"
#include "game/soundEngine.h"

extern f32 gGameTime;                                // game time (seconds)

extern "C" void splineEvalCatmullRom(const sVector4* points, sVector4* out, f32 t);

cWaterVehicleSounds::cWaterVehicleSounds(cWaterVehicleSoundBase* owner) : cSurfaceVehicleSounds(owner) {
    mSprayHandle = 0;
    mGroundingHandle = 0;
    mpSoundBase = owner;
}

void cWaterVehicleSounds::stopSounds() {
    soundHandleMuteLoopOrLetPlayOut(&mSprayHandle);
    cSurfaceVehicleSounds::stopSounds();
}

void cWaterVehicleSounds::setSprayVolume(f32 a, f32 b) {
    if (mSprayHandle) {
        soundSetVoiceVolume(mSprayHandle, (a + b) / 2.0f);
    }
}

void cWaterVehicleSounds::startGrounding(const sVector4* position) {
    if (mGroundingHandle == 0 && mpSoundBase->mpGroundingDamageSoundBase) {
        mGroundingHandle = soundPlay(mpSoundBase->mpGroundingDamageSoundBase, 'WVE1', 0, position, 0, 0, 0, 0);
    }
}

void cWaterVehicleSounds::stopGrounding() {
    if (mGroundingHandle) {
        soundHandleRelease(&mGroundingHandle);
    }
}

void cWaterVehicleSounds::updateSounds(const sVector4* position) {
    cSurfaceVehicleSounds::updateSounds(position);
    if (mSprayHandle == 0 && mpSoundBase && mpSoundBase->mpSprayLoopSoundBase && mpSoundBase->mpSprayLoopSoundBase->mHasLoop) {
        mSprayHandle = soundPlay(mpSoundBase->mpSprayLoopSoundBase, 'WVE0', 0, position, 0, 0, 0, 0);
    }
}

// The next waypoint is copied before the offset to it is taken, the start after it.
int cWaypointFollower::start(cWaypoint* waypoint) {
    int result = 0;
    if (waypoint) {
        mpFrom = waypoint;
        if (waypoint->mFlags & 0x20) {
            mFlags &= ~1;
        } else {
            mFlags |= 1;
        }
        mPosition.x = waypoint->mPosition.x;
        mPosition.y = waypointGetPositionY(waypoint);
        mPosition.z = waypoint->mPosition.z;
        mPosition.w = 1.0f;
        psCopyVec4HiFirst(&mPoints[1], &mPosition);
        cWaypoint* next = waypointChooseNext(waypoint, 0);
        if (next) {
            mpTo = next;
            sVector4 delta;
            delta.x = next->mPosition.x;
            delta.y = waypointGetPositionY(next);
            delta.z = next->mPosition.z;
            delta.w = 1.0f;
            psCopyVec4HiFirst(&mPoints[2], &delta);
            psSubVec3(&delta, &delta, &mPosition);
            psCopyVec4HiFirst(&mPoints[0], &mPosition);
            psSubVec3(&mPoints[0], &mPoints[0], &delta);
            next = waypointChooseNext(next, 0);
            if (next) {
                mPoints[3].x = next->mPosition.x;
                mPoints[3].y = waypointGetPositionY(next);
                mPoints[3].z = next->mPosition.z;
                mPoints[3].w = 1.0f;
            } else {
                psCopyVec4(&mPoints[3], &mPoints[2]);
                psAddVec3(&mPoints[3], &mPoints[3], &delta);
            }
            resetProgress();
            mWait = waypoint->mPauseTime;
        } else {
            mpTo = 0;
            psCopyVec4HiFirst(&mPoints[0], &mPosition);
            psCopyVec4HiFirst(&mPoints[2], &mPosition);
            psCopyVec4HiFirst(&mPoints[3], &mPosition);
            mProgress = 0.0f;
            mWait = 0.0f;
        }
        result = 1;
    } else {
        reset();
    }
    mSteps = 1;
    return result;
}

void cWaypointFollower::carryOver() {
    mProgress -= 1.0f;
}

void cWaypointFollower::resetProgress() {
    mProgress = 0.0f;
}

void cWaypointFollower::reset() {
    mState = 3;
    mProgress = 0.0f;
    mWait = 0.0f;
    psCopyVec4(&mPosition, &gOrigin);
    mPosition.w = 1.0f;
    mpTo = 0;
    mpFrom = 0;
    mFlags = 0;
    mSteps = 0;
}

// The result is set again on the way out without a target.
int cWaypointFollower::update() {
    f32 dt;
    int result = 0;
    if (mpTo) {
        f32 speed;
        f32 progress = mProgress;
        speed = mpFrom->mSpeed;
        speed += progress * (waypointChooseNext(mpFrom, 0)->mSpeed - speed);
        if (mWait > 0.0f) {
            mWait -= gFrameTime;
        } else {
            sVector4 ahead = evaluate(0.01f + mProgress);
            sVector4 direction = psSub3(ahead, mPosition);
            f32 length = fastSqrt(vecLengthSq(&direction));
            f32 span = 100.0f * length;
            dt = gFrameTime;
            mProgress += speed * dt / span;
        }
        if (mProgress < 1.0f) {
            updatePosition();
            result = 2;
        } else {
            switch (advance(true)) {
            case 2:
                result = 1;
                break;
            case 1:
                result = 0;
                mProgress = 0.0f;
                break;
            }
            updatePosition();
        }
    } else {
        result = 0;
    }
    return result;
}

sVector4 cWaypointFollower::evaluate(f32 t) {
    sVector4 point;
    if (!(mFlags & 1)) {
        splineEvalCatmullRom(mPoints, &point, t);
    } else {
        sVector4 step = psSub3(mPoints[2], mPoints[1]);
        psScaleVec4InPlace(&step, t);
        sVector4 sum = psAdd3(mPoints[1], step);
        psCopyVec4(&point, &sum);
    }
    return point;
}

void cWaypointFollower::updatePosition() {
    sVector4 point = evaluate(mProgress);
    psCopyVec4(&mPosition, &point);
    mPosition.w = 1.0f;
}

int cWaypointFollower::advance(bool carry) {
    int result;
    if (mpTo) {
        mpFrom = mpTo;
        mpTo = waypointChooseNext(mpTo, 0);
        if (mpTo) {
            if (mpTo->mFlags & 0x20) {
                mFlags &= ~1;
            } else {
                mFlags |= 1;
            }
            cWaypoint* after = waypointChooseNext(mpTo, 0);
            sVector4 next;
            if (after) {
                next.x = after->mPosition.x;
                next.y = waypointGetPositionY(after);
                next.z = after->mPosition.z;
                next.w = 1.0f;
                splineShiftPoints(mPoints, &next);
            } else {
                sVector4 step = psSub3(mPoints[3], mPoints[2]);
                psCopyVec4Pairs(next, &step);
                psAddVec3(&next, &next, &mPoints[3]);
                splineShiftPoints(mPoints, &next);
            }
            if (carry) {
                carryOver();
            } else {
                resetProgress();
            }
            mWait = mpFrom->mPauseTime;
            result = 2;
        } else {
            psCopyVec4HiFirst(&mPoints[0], &mPoints[2]);
            psCopyVec4HiFirst(&mPoints[1], &mPoints[2]);
            psCopyVec4HiFirst(&mPoints[3], &mPoints[2]);
            result = 1;
        }
    } else {
        result = 0;
    }
    mSteps++;
    return result;
}

REFLECT_REGISTER_PROPERTY(cWeaponSoundBase)
REFLECT_SAVE(cWeaponSoundBase)
REFLECT_CREATE(cWeaponSoundBase)
REFLECT_ISKINDOF(cWeaponSoundBase, cBase)
REFLECT_RESOLVE(cWeaponSoundBase, cBase)
REFLECT_GET_CLASS(cWeaponSoundBase)
REFLECT_PROPERTIES(cWeaponSoundBase, cBase)

cWeaponSoundBase::cWeaponSoundBase() {
    mLaunchSoundBase = 0;
    mReloadSoundBase = 0;
    mEndFireSoundBase = 0;
    mpDrawSound = 0;
    mpFirePowerLevelLow = 0;
    mpFirePowerLevelMedium = 0;
    mpFirePowerLevelHigh = 0;
    mpFirePowerLevelLowDistant = 0;
    mpFirePowerLevelMediumDistant = 0;
    mpFirePowerLevelHighDistant = 0;
    mpBarrelRotateSound = 0;
    mFireType = 0;
    mReloadDelay = 0.0f;
    mDistantCheckDelay = 0.8f;
    mDistantLaunchDistance = 100.0f;
    mDistantLaunchSoundBase = 0;
    mStamp = 0.0f;
    mChooseRandomLaunchPitchAtStart = 0;
    mDelayForLaunchSound = 0.0f;
    mfBarrelRotateVolumeIncreaseRate = 1.0f;
}

int cWeaponSoundBase::getPool() {
    return 0;
}

void cWeaponSoundBase::endCreate() {
}

void cWeaponSoundBase::onLevelLoaded() {
}

void cWeaponSoundBase::stampTime() {
    mStamp = gGameTime;
}

bool cWeaponSoundBase::isDelayPending() const {
    return gGameTime < mStamp + mDelayForLaunchSound;
}

// the shot types of a weapon
#define ENUM_VALUE(name, value) cEnumValue(name, value)
static cEnumDescriptor sFireTypes("eWeaponSoundBaseFireTypes",
    ENUM_VALUE("WSBFT_SINGLE", 0) | ENUM_VALUE("WSBFT_DOUBLE", 1) | ENUM_VALUE("WSBFT_ASMANYASITTAKES", 2));

REFLECT_STATICS(cWeaponSoundBase, cBase, cWeaponSoundBase::create, cTypeLink(0))

REFLECT_REGISTRAR(cWeaponSoundBaseRegistrar, sWeaponSoundBaseRegistrar)

inline cWeaponSoundBaseRegistrar::cWeaponSoundBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mLaunchSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mEndFireSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mReloadSoundBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpDrawSound, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelLow, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelMedium, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelHigh, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelLowDistant, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelMediumDistant, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpFirePowerLevelHighDistant, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mpBarrelRotateSound, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cWeaponSoundBase, "eWeaponSoundBaseFireTypes", mFireType, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWeaponSoundBase, "sFloat", mReloadDelay, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWeaponSoundBase, "sFloat", mDistantCheckDelay, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWeaponSoundBase, "sFloat", mDistantLaunchDistance, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWeaponSoundBase, "cSoundBase", mDistantLaunchSoundBase, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, cWeaponSoundBase, "sUInt8", mChooseRandomLaunchPitchAtStart, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWeaponSoundBase, "sFloat", mDelayForLaunchSound, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWeaponSoundBase, "sFloat", mfBarrelRotateVolumeIncreaseRate, 1, 4);
}
