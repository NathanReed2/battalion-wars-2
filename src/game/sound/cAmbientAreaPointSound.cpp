// cAmbientAreaPointSound: a world object that plays a one-shot sound at random times and a looping sound while the
// area (the derived shape's test) is active; and its static initialiser.
#include "game/cAmbientAreaPointSound.h"
#include "game/cCamera.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSoundBase.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cWorldObject.h"
#include "game/cCubicCurve.h"
#include "game/soundEngine.h"

extern f32 gGameTime;                                              // game time
extern u32 gGameFrame;                                              // frame counter
u8 kAmbientAreaPointSoundOneShotHookEnabled = 1;                                                  // debug switch: onOneShotPlayed is called
u8 kAmbientAreaPointSoundUpdateHookEnabled = 1;                                                  // debug switch: onUpdated is called

REFLECT_SUPER_RESOLVE(cAmbientAreaPointSound)
REFLECT_REGISTER_PROPERTY(cAmbientAreaPointSound)
REFLECT_SUPER_PROPERTIES(cAmbientAreaPointSound)
REFLECT_SAVE(cAmbientAreaPointSound)
REFLECT_ISKINDOF(cAmbientAreaPointSound, cWorldObject)
REFLECT_RESOLVE(cAmbientAreaPointSound, cWorldObject)

REFLECT_GET_CLASS(cAmbientAreaPointSound)
REFLECT_PROPERTIES(cAmbientAreaPointSound, cWorldObject)

cAmbientAreaPointSound::cAmbientAreaPointSound()
    : mFlags(0), mSoundBase(0), mOccuranceDelay(10.0f), mDelayVariation(5.0f), mHeightAboveGround(1.0f),
      mLoopingSoundBase(0), mNextPlayTime(0.0f), mLoopHandle(0) {
    mUpdateSlot = sNextUpdateSlot++;
    setHandle(1);
}

cAmbientAreaPointSound::~cAmbientAreaPointSound() {
    stopLoopingSound();
}

void cAmbientAreaPointSound::onLevelLoaded() {
    if (mSoundBase) {
        mSoundBase->isStationary();
    }
    if (mLoopingSoundBase) {
        mLoopingSoundBase->isStationary();
    }
}

int cAmbientAreaPointSound::onUpdate() {
    int inRange = 0;
    int timed = 0;
    if (mFlags & AAPS_NOT_USER_ACTIVE) {
        mFlags &= ~2;
        soundHandleMuteLoopOrLetPlayOut(&mLoopHandle);
        return 1;
    }
    if (mFlags & 2) {
        inRange = 1;
    } else {
        timed = 1;
        if ((mUpdateSlot & 0x1F) == (gGameFrame & 0x1F)) {
            inRange = 1;
            mPosition.y = mHeightAboveGround + objectProbeGroundHeight(this);
        }
    }
    if (inRange) {
        cameraNearestDistance(&mPosition, 0, 0);
        if (!isCameraInArea()) {
            mFlags &= ~2;
            soundHandleMuteLoopOrLetPlayOut(&mLoopHandle);
        } else {
            f32 now = gGameTime;
            mFlags |= 2;
            if (mSoundBase) {
                if (timed) {
                    mNextPlayTime = now + mOccuranceDelay + (2.0f * randomFloatBelow(mDelayVariation) - mDelayVariation);
                }
                if (now > mNextPlayTime) {
                    sVector4 position;
                    position.x = mPosition.x;
                    position.y = mPosition.y;
                    position.z = mPosition.z;
                    position.w = mPosition.w;
                    if (mFlags & AAPS_VARY_POSITION) {
                        randomizePosition(&position);
                    }
                    soundPlay(mSoundBase, 0x414D4230, 0, &position, 0, 0, 0, 0);
                    mNextPlayTime = now + mOccuranceDelay + (2.0f * randomFloatBelow(mDelayVariation) - mDelayVariation);
                    if (kAmbientAreaPointSoundOneShotHookEnabled == 1) {
                        onOneShotPlayed(&position);
                    }
                }
            }
            if (mLoopingSoundBase && mLoopHandle == 0) {
                mLoopHandle = soundPlay(mLoopingSoundBase, 0x414D4231, &mLoopHandle, &mPosition, soundClearOwnerHandle, 0, 0, 0);
            }
        }
    }
    if (kAmbientAreaPointSoundUpdateHookEnabled == 1) {
        onUpdated();
    }
    return 1;
}

void cAmbientAreaPointSound::stopLoopingSound() {
    soundHandleMuteLoopOrLetPlayOut(&mLoopHandle);
}

// SetActive of the Lua binding: the area sounds only while the flag is clear
extern "C" void ambientSoundSetActive(cAmbientAreaPointSound* sound, bool on) {
    if (on) {
        sound->mFlags &= ~AAPS_NOT_USER_ACTIVE;
    } else {
        sound->mFlags |= AAPS_NOT_USER_ACTIVE;
    }
}

// The flags of mFlags
static cFlagsDescriptor sAmbientAreaPointSoundFlags("eAmbientAreaPointSounds",
    cFlagValue("AAPS_VARY_POSITION", AAPS_VARY_POSITION) | cFlagValue("AAPS_NOT_USER_ACTIVE", AAPS_NOT_USER_ACTIVE));

REFLECT_STATICS(cAmbientAreaPointSound, cWorldObject, 0, cTypeLink(0))

REFLECT_REGISTRAR(cAmbientAreaPointSoundRegistrar, sAmbientAreaPointSoundProperties)

inline cAmbientAreaPointSoundRegistrar::cAmbientAreaPointSoundRegistrar() {
    REFLECT_PROPERTY(cSUInt32PropertyDef, cAmbientAreaPointSound, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmbientAreaPointSound, "cSoundBase", mSoundBase, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmbientAreaPointSound, "sFloat32", mOccuranceDelay, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmbientAreaPointSound, "sFloat32", mDelayVariation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cAmbientAreaPointSound, "sFloat32", mHeightAboveGround, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cAmbientAreaPointSound, "cSoundBase", mLoopingSoundBase, 1, 4);
}

u32 cAmbientAreaPointSound::sNextUpdateSlot;
