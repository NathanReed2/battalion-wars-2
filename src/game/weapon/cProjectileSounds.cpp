// cProjectileSounds: a projectile's sounds.
#include "game/cProjectileSounds.h"
#include "game/cProjectileSoundBase.h"
#include "game/cCamera.h"
#include "game/cWorld.h"
#include "game/cSoundBase.h"
#include "game/frame_time.h"
#include "game/cWaterVehicleSounds.h"
#include "game/soundEngine.h"
#include "game/net/cGame.h"
#include "game/cCubicCurve.h"

extern u32 gGameFrame;                                                  // the frame counter

cProjectileSounds::cProjectileSounds() : mpSoundBase(0), mVoiceHandle(0), mFlags(0) {
}

cProjectileSounds::~cProjectileSounds() {
    releaseVoice();
}

void cProjectileSounds::setSoundBase(cProjectileSoundBase* soundBase) {
    mpSoundBase = soundBase;
}

void cProjectileSounds::releaseVoice() {
    soundHandleMuteLoopOrLetPlayOut(&mVoiceHandle);
}

// bit 1 of mFlags: the position is more than 1 below the water level
bool cProjectileSounds::updateUnderwater(const sVector4* position) {
    if (position) {
        f32 water = gWorld->mWaterLevel;
        if (position->y < water - 1.0f) {
            mFlags |= 2;
            return true;
        }
    }
    mFlags &= ~2;
    return false;
}

// starts the travelling loop, again when the projectile crosses the water level
void cProjectileSounds::updateTravellingSound(const sVector4* position, int starting) {
    u32 flags = mFlags;
    if (flags & 4) {
        u32 wasUnderwater = (flags >> 1) & 1;
        u32 underwater = updateUnderwater(position);
        if (!mVoiceHandle || wasUnderwater != underwater) {
            releaseLoopingSound();
            cSoundBase* sound;
            if (underwater) {
                sound = mpSoundBase->mTravellingUnderwaterSoundBase;
            } else {
                sound = mpSoundBase->mTravellingSoundBase;
            }
            if (sound && position && sound->mHasLoop && !mVoiceHandle) {
                mVoiceHandle = soundPlay(sound, 'PRJ0', &mVoiceHandle, position, soundClearOwnerHandle, (int)&mVoiceHandle, 0, 0);
            }
        }
    }
}

void cProjectileSounds::playAt(const sVector4* position) {
    if (mpSoundBase) {
        updateTravellingSound(position, 1);
        mByTime = gGameTime + mpSoundBase->mByActivationDelay;
    }
    cCamera* camera = cameraFindNearestToPosition(position, 0);
    if (camera) {
        sVector4 offset = psSub3(camera->mPosition, *position);
        if (psLengthSq3(&offset) < 2500.0f) {
            addFade(0.02f);
        }
    }
}

void cProjectileSounds::releaseLoopingSound() {
    if (mVoiceHandle && soundIsVoiceLooped(mVoiceHandle)) {
        soundHandleRelease(&mVoiceHandle);
    }
}

// once per projectile, on the frame of its id's 16: within mByDistance of a camera, the "by" sound at mByChance percent
void cProjectileSounds::update(u32 id, const sVector4* position) {
    if (mpSoundBase) {
        updateTravellingSound(position, 0);
    }
    if (gGameTime > mByTime && mpSoundBase && mpSoundBase->mBySoundBase && !(mFlags & 1) &&
        (id & 0xF) == (gGameFrame & 0xF)) {
        if (cameraNearestDistance(position, 0, 0) < mpSoundBase->mByDistance) {
            mFlags |= 1;
            f32 chance = mpSoundBase->mByChance;
            if (randomFloatBelow(100.0f) <= chance) {
                playBySound(position);
            }
            addFade(0.1f);
        }
    }
}

void cProjectileSounds::playBySound(const sVector4* position) {
    if (mpSoundBase && mpSoundBase->mBySoundBase && !mpSoundBase->mBySoundBase->mHasLoop) {
        soundPlay(mpSoundBase->mBySoundBase, 'PRJ1', 0, position, 0, 0, 0, 0);
    }
}
