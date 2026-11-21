// Reflection functions of cScriptable.
#include "game/cScriptable.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cGameScriptResource.h"
#include "game/cWeapon.h"
#include "game/cUnit.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cWeaponSoundBase.h"
#include "game/cSoundBase.h"
#include "game/scalar_ops.h"
#include "game/frame_time.h"
#include "game/physics_calls.h"
#include "game/cCamera.h"
#include "game/camera_fade_calls.h"
#include "game/net/cGameLoop.h"
#include "game/soundEngine.h"
#include "game/cCubicCurve.h"

// ---- sWeaponSoundPlayer ----

sWeaponSoundPlayer::sWeaponSoundPlayer(cWeaponSoundBase* set) {
    mpSet = set;
    mDrawHandle = 0;
    mBarrelHandle = 0;
    mIndex = 0;
    mReloadTime = 0.0f;
    mNextDistantCheck = 0.0f;
    mFlags = 0;
    mPitch = 0.0f;
    mBarrelVolume = 0.0f;
    mHandle[0] = 0;
    mHandle[1] = 0;
}

sWeaponSoundPlayer::~sWeaponSoundPlayer() {
    release();
}

void sWeaponSoundPlayer::release() {
    for (u32 i = 0; i < 2; i++) {
        soundHandleMuteLoopOrLetPlayOut(&mHandle[i]);
        mHandle[i] = 0;
    }
    soundHandleMuteLoopOrLetPlayOut(&mDrawHandle);
    mDrawHandle = 0;
    soundHandleMuteLoopOrLetPlayOut(&mBarrelHandle);
    mBarrelHandle = 0;
}

void sWeaponSoundPlayer::startReloadTimer() {
    f32 delay = 0.0f;
    if (!(mFlags & 8)) {
        if (mpSet) {
            delay = mpSet->mReloadDelay;
        }
        mFlags |= 1;
        mReloadTime = delay + gGameTime;
    }
}

void sWeaponSoundPlayer::playReload(const sVector4* position, int flag) {
    if (mpSet && mpSet->mReloadSoundBase) {
        soundPlay(mpSet->mReloadSoundBase, 'WIN0', 0, position, 0, 0, 0, flag);
    }
}

void sWeaponSoundPlayer::playEndFire(const sVector4* position, int flag) {
    if (mpSet && mpSet->mEndFireSoundBase && !mpSet->mEndFireSoundBase->mHasLoop) {
        soundPlay(mpSet->mEndFireSoundBase, 'WIN1', 0, position, 0, 0, 0, flag);
    }
}

void sWeaponSoundPlayer::fire(cWeapon* weapon, const sVector4* position, int flag) {
    f32 now = gGameTime;
    if (!mpSet || mpSet->isDelayPending()) {
        cUnit* owner = weapon->mpOwner;
        if (!owner) {
            return;
        }
        if (!owner->mpPlayer) {
            return;
        }
    }
    mpSet->stampTime();
    cSoundBase* launch = static_cast<cSoundBase*>(weapon->getLaunchSound());
    if (mpSet->mChooseRandomLaunchPitchAtStart && mPitch == 0.0f && launch) {
        f32 variation = launch->mPitchMultiplierVariation;
        f32 multiplier = launch->mPitchMultiplier;
        f32 random = randomFloatBelow(2.0f * variation);
        mPitch = random + (multiplier - variation);
    }
    cSoundBase* distant = static_cast<cSoundBase*>(weapon->getDistantLaunchSound());
    if (distant && now > mNextDistantCheck) {
        f32 limit = mpSet->mDistantLaunchDistance;
        if (cameraNearestDistance(position, 0, 0) > limit) {
            mFlags |= 8;
        } else {
            mFlags &= ~8;
        }
        f32 delay = mpSet->mDistantCheckDelay;
        mNextDistantCheck = mNextDistantCheck + delay;
    }
    cSoundBase* sound;
    if (mFlags & 8) {
        sound = distant;
    } else {
        sound = launch;
    }
    if (sound) {
        u32 handle = 0;
        if (sound->mHasLoop) {
            if (mHandle[0] == 0) {
                handle = soundPlay(sound, 'WIN2', &mHandle[0], position, 0, 0, 0, flag);
                mHandle[0] = handle;
            }
        } else {
            s32 type = mpSet->mFireType;
            if (type == 2) {
                handle = soundPlay(sound, 'WIN3', 0, position, 0, 0, 0, flag);
            } else if (type == 0) {
                if (mHandle[0]) {
                    soundHandleMuteAndRelease2(&mHandle[0]);
                }
                if (mHandle[0] == 0) {
                    handle = soundPlay(sound, 'WIN4', &mHandle[0], position, soundClearOwnerHandle, 0, 0, flag);
                    mHandle[0] = handle;
                }
            } else if (type == 1) {
                if (mHandle[mIndex]) {
                    soundHandleMuteAndRelease2(&mHandle[mIndex]);
                }
                if (mHandle[mIndex] == 0) {
                    handle = soundPlay(sound, 'WIN5', &mHandle[mIndex], position, soundClearOwnerHandle, 0, 0, flag);
                    mHandle[mIndex] = handle;
                }
                mIndex++;
                if (mIndex >= 2) {
                    mIndex = 0;
                }
            }
        }
        if (mpSet->mChooseRandomLaunchPitchAtStart && handle) {
            soundVoiceSetPitch(handle, mPitch);
        }
    }
}

void sWeaponSoundPlayer::checkLoop() {
    if (mHandle[0] && soundIsVoiceLooped(mHandle[0])) {
        mFlags |= 2;
    }
}

void sWeaponSoundPlayer::startDraw(const sVector4* position, int flag) {
    if (mpSet && mpSet->mpDrawSound) {
        cSoundBase* sound = mpSet->mpDrawSound;
        if (sound->mHasLoop) {
            if (mDrawHandle == 0) {
                mDrawHandle = soundPlay(sound, 'WIN6', &mDrawHandle, position, 0, 0, 0, flag);
            }
        } else {
            if (mDrawHandle) {
                soundHandleMuteAndRelease2(&mDrawHandle);
            }
            if (mDrawHandle == 0) {
                mDrawHandle = soundPlay(sound, 'WIN7', &mDrawHandle, position, soundClearOwnerHandle, 0, 0, flag);
            }
        }
    }
}

void sWeaponSoundPlayer::stopDraw() {
    soundHandleReleaseMutingUnlooped(&mDrawHandle);
}

void sWeaponSoundPlayer::startBarrel(const sVector4* position, int flag) {
    if (mpSet && mpSet->mpBarrelRotateSound && mpSet->mpBarrelRotateSound->mHasLoop) {
        if (mBarrelHandle == 0) {
            mBarrelHandle = soundPlay(mpSet->mpBarrelRotateSound, 'WIN8', &mBarrelHandle, position, 0, 0, 0, flag);
        }
        mBarrelVolume = 0.0f;
        if (mBarrelHandle) {
            soundSetVoiceVolume(mBarrelHandle, 0.0f);
        }
    }
}

void sWeaponSoundPlayer::stopBarrel() {
    soundHandleReleaseMutingUnlooped(&mBarrelHandle);
    mBarrelVolume = 0.0f;
}

void sWeaponSoundPlayer::raiseBarrelVolume() {
    if (mBarrelHandle && mBarrelVolume < 1.0f && mpSet) {
        f32 rate = mpSet->mfBarrelRotateVolumeIncreaseRate;
        f32 dt = gFrameTime;
        mBarrelVolume += dt * rate;
        mBarrelVolume = minByDifference(mBarrelVolume, 1.0f);
        soundSetVoiceVolume(mBarrelHandle, mBarrelVolume);
    }
}

void sWeaponSoundPlayer::update(const sVector4* position, int flag) {
    if (mpSet) {
        if (mFlags & 4) {
            soundHandleRelease(&mHandle[0]);
            mFlags &= ~4;
        }
        if ((mFlags & 1) && gGameTime > mReloadTime) {
            playReload(position, flag);
            mFlags &= ~1;
        }
        if (mFlags & 2) {
            if (!(mFlags & 8)) {
                playEndFire(position, flag);
            }
            mFlags = (mFlags & ~2) | 4;
        }
    }
}

// cScriptable: registerProperty, save, isKindOf, getClass and getClassName
REFLECT_SUPER_RESOLVE(cScriptable)
REFLECT_REGISTER_PROPERTY(cScriptable)
REFLECT_SUPER_PROPERTIES(cScriptable)
REFLECT_SAVE(cScriptable)
REFLECT_ISKINDOF(cScriptable, cWorldObject)

REFLECT_RESOLVE(cScriptable, cWorldObject)
REFLECT_GET_CLASS(cScriptable)
REFLECT_PROPERTIES(cScriptable, cWorldObject)

cScriptable::cScriptable() {
    mpScript = 0;
}

cScriptable::~cScriptable() {
    delete mpScript;
}

// the script resource member "mpScript" of cScriptable
inline cGameScriptResource::cGameScriptResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                                int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_STATICS(cScriptable, cWorldObject, 0, cTypeLink(0))

REFLECT_REGISTRAR(cScriptableRegistrar, sScriptableRegistrar)

inline cScriptableRegistrar::cScriptableRegistrar() {
    REFLECT_PROPERTY(cGameScriptResource, cScriptable, "cGameScript", mpScript, 1, 4);
}
