// cSoundBase, a sound of up to five samples: its reflection, the choice of a sample, the cache of numbered variations,
// and the function that starts a voice.
#include "game/cSoundBase.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/sSampleResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cVoiceOverSampleNamer.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/cGameFile.h"
#include "game/cWaterVehicleSounds.h"
#include "game/fxMath.h"
#include "game/sAdpcmVoice.h"
#include "game/soundEngine.h"
#include "game/cCubicCurve.h"

REFLECT_REGISTER_PROPERTY(cSoundBase)
REFLECT_SAVE(cSoundBase)
REFLECT_CREATE(cSoundBase)
REFLECT_ISKINDOF(cSoundBase, cBase)
REFLECT_RESOLVE(cSoundBase, cBase)

REFLECT_GET_CLASS(cSoundBase)
REFLECT_PROPERTIES(cSoundBase, cBase)

cSoundBase::cSoundBase() {
    mVolume = 0.5f;
    mVolumeVariation = 0.0f;
    mFalloffMin = 50.0f;
    mFalloffMax = 100.0f;
    mPitchMultiplier = 1.0f;
    mPitchMultiplierVariation = 0.0f;
    mPriority = 5.0f;
    mPlayingCount = 0;
    mFlags = 0;
    mRemoteVolumeMultiplier = 0.5f;
    mSampleCount = 0;
    mHasLoop = 0;
    mMeanDuration = 0.0f;
    miCacheSize = 2;
    mpStream = 0;
    mVariationCount = 0;
    mLoading = -1;
    mLastPlayed = -1;
    mpCache = 0;
    mSlotSize = 0;
    for (int i = 0; i < 4; i++) {
        mSlot[i].mVariation = 0;
        mSlot[i].mUsed = 0;
    }
    mLikelyhoodSum = 0.0f;
    for (int i = 0; i < 5; i++) {
        mSample[i] = 0;
        mLikelyhood[i] = 0.5f;
        mLikelyhoodSum += 0.5f;
    }
}

int cSoundBase::getPool() {
    return 0;
}

void cSoundBase::endCreate() {
}

void cSoundBase::updateSamples() {
    int loops = 0;
    mSampleCount = 0;
    mLikelyhoodSum = 0.0f;
    f32 duration = 0.0f;
    for (int i = 0; i < 5; i++) {
        if (mSample[i]) {
            if (!(mSample[i]->mFlags & SAMPLE_INVALID)) {
                mSampleCount++;
                mLikelyhoodSum += mLikelyhood[i];
                if (mSample[i]->mFlags & SAMPLE_LOOPED) {
                    loops++;
                }
                duration += mSample[i]->mDuration;
            } else {
                mSample[i] = 0;
            }
        }
    }
    if (loops) {
        mHasLoop = 1;
    } else {
        mHasLoop = 0;
    }
    mMeanDuration = duration / mSampleCount;
}

void cSoundBase::onLevelLoaded() {
    updateSamples();
    mPriority *= 0.01f;
}

// the loop counter is the result
int cSoundBase::pickSample() const {
    bool found = false;
    f32 roll = randomFloatBelow(mLikelyhoodSum);
    f32 sum = 0.0f;
    u32 i = 0;
    // a sample that is not being loaded or the last played, and not already played from the cache
    for (; i < mSampleCount && !found; i++) {
        sum += mLikelyhood[i];
        if (i != mLoading && i != mLastPlayed && (i == 0 || mSlot[i - 1].mUsed != 1) && roll < sum) {
            found = true;
        }
    }
    if (!found) {
        sum = 0.0f;
        i = 0;
        for (; i < mSampleCount && !found; i++) {
            sum += mLikelyhood[i];
            if (i != mLoading && i != mLastPlayed && roll < sum) {
                found = true;
            }
        }
    }
    if (found) {
        i--;
    } else {
        i = 0;
    }
    if (i == mLastPlayed && mSampleCount > 1) {
        i++;
        if (i >= mSampleCount) {
            i = 0;
        }
    }
    return i;
}

// play with the tag "UKNW"

extern "C" u32 soundPlayWithDefaultTag(cSoundBase* sound, void* owner, const sVector4* position, void (*callback)(void*),
                           int userData, int unscaled, int forceTv) {
    return soundPlay(sound, 'UKNW', owner, position, callback, userData, unscaled, forceTv);
}

// the owner is a handle slot the voice clears through the callback (soundClearOwnerHandle) when it ends
extern "C" u32 soundPlay(cSoundBase* sound, u32 tag, void* owner, const sVector4* position,
                           void (*callback)(void*), int userData, int unscaled, int forceTv) {
    f32 falloffMin;
    f32 falloffMax;
    falloffMax = sound->mFalloffMax;
    falloffMin = sound->mFalloffMin;
    f32 falloff[2];
    falloff[0] = falloffMin;
    falloff[1] = falloffMax;
    u32 voice = 0;
    cSample* sample;
    u32 flags = sound->mFlags;
    if (!sound->mSampleCount) {
        return 0;
    }
    if (sound->mpStream) {
        sound->finishLoad();
    }
    int index = sound->pickSample();
    sample = sound->mSample[index];
    if (sample) {
        if (sound->mpStream) {
            sound->replaceUsed(index);
        }
        if (unscaled) {
            flags |= 0x400;
        }
        if ((flags & PLAY_REMOTE) && forceTv) {
            flags &= ~(PLAY_REMOTE | PLAY_NOT_TV);
        }
        if (sample->mFlags & SAMPLE_LOOPED) {
            voice = (u32)freelistTake(gVoiceFreelist, kVoicePoolNoReserve ? 0 : 2);   // the pool element is the voice
            if (voice) {
                voice = soundStartVoice((sVoice*)voice, tag, owner, sample, position, falloff, flags & 0x1F7F, callback, userData, 0,
                                    sound->mPriority, sound->mPitchMultiplierVariation, sound->mPitchMultiplier,
                                    sound->mRemoteVolumeMultiplier);
            }
            if (voice) {
                soundVoiceSetPitch(voice, sound->mPitchMultiplier);
                f32 volume;
                if (unscaled) {
                    volume = sound->mVolume;
                } else {
                    volume = sound->mVolume * gAudioPlayer->getVolume();
                }
                soundSetVoiceVolume(voice, volume);
            }
        } else {
            voice = (u32)freelistTake(gVoiceFreelist, kVoicePoolNoReserve ? 0 : 2);   // the pool element is the voice
            if (voice) {
                voice = soundStartVoice((sVoice*)voice, tag, owner, sample, position, falloff, flags & 0x1F7F, callback, userData, 0,
                                    sound->mPriority, 0.0f, 1.0f, sound->mRemoteVolumeMultiplier);
            }
            if (voice) {
                f32 pitch = sound->mPitchMultiplier;
                if (sound->mPitchMultiplierVariation > 0.0f) {
                    pitch *= 1.0f + (2.0f * randomFloatBelow(sound->mPitchMultiplierVariation) - sound->mPitchMultiplierVariation);
                }
                soundVoiceSetPitch(voice, pitch);
                f32 volume = sound->mVolume;
                if (sound->mVolumeVariation > 0.0f) {
                    volume *= 1.0f - randomFloatBelow(sound->mVolumeVariation);
                }
                volume = unscaled ? volume : volume * gAudioPlayer->getVolume();
                soundSetVoiceVolume(voice, volume);
            }
        }
    }
    return voice;
}

// the audio player's default volume
float cStreamedAudioPlayerBase::getVolume() {
    return 1.0f;
}

extern "C" void soundHandleLetPlayOut(u32* handle) {
    if (*handle) {
        soundPinVoicePosition(*handle);
        *handle = 0;
    }
}

extern "C" void soundHandleMuteAndRelease(u32* handle) {
    if (*handle) {
        soundSetVoiceVolume(*handle, 0.0f);
        soundReleaseVoice(*handle, 1);
        *handle = 0;
    }
}

extern "C" void soundHandleMuteLoopOrLetPlayOut(u32* handle) {
    if (*handle) {
        if (soundIsVoiceLooped(*handle)) {
            soundHandleMuteAndRelease(handle);
        } else {
            soundHandleLetPlayOut(handle);
        }
    }
}

// the same as
extern "C" void soundHandleMuteAndRelease2(u32* handle) {
    if (*handle) {
        soundSetVoiceVolume(*handle, 0.0f);
        soundReleaseVoice(*handle, 1);
        *handle = 0;
    }
}

extern "C" void soundHandleRelease(u32* handle) {
    if (*handle) {
        soundReleaseVoice(*handle, 1);
        *handle = 0;
    }
}

extern "C" void soundHandleReleaseMutingUnlooped(u32* handle) {
    if (*handle) {
        if (soundIsVoiceLooped(*handle)) {
            soundHandleRelease(handle);
        } else {
            soundHandleMuteAndRelease2(handle);
        }
    }
}

bool cSoundBase::isStationary() const {
    return (mFlags & PLAY_STATIONARY) != 0;
}

void* cSoundBase::slotBuffer(int slot) {
    if (slot) {
        return mpCache + (slot - 1) * mSlotSize;
    }
    return mSample[0]->mData;
}

extern "C" bool soundAttachVariationStream(cSoundBase* sound, cVoiceOverSampleNamer* stream) {
    void* loader;
    u32 slots;
    if (sound->mpStream) {
        return false;
    }
    if (sound->mSampleCount > 1) {
        return true;
    }
    sound->mpStream = stream;
    int size = 0;
    sound->mVariationCount = sound->mpStream->countVariations(sound->mSample[0]->mName, &size);
    if (sound->mVariationCount) {
        slots = sound->miCacheSize;
        if (slots) {
            loader = gSampleLoader;
            u32 total = size * slots;
            sound->mSlotSize = size;
            sound->mpCache = (u8*)sampleLoaderAlloc(loader, total);
            sampleLoaderGetUsed(loader);
            if (sound->mpCache) {
                if (slots > sound->mVariationCount) {
                    sound->miCacheSize = sound->mVariationCount;
                }
                for (u32 i = 0; i < slots; i++) {
                    sound->mSample[i + 1] = new cSample;
                }
                if (sound->mLikelyhood[0] >= 0.5f) {
                    sound->mLikelyhood[0] = 1.0f / (sound->mVariationCount + 1);
                }
                sound->preloadSlots();
                sound->updateSamples();
            }
        }
    }
    return true;
}

void cSoundBase::finishLoad() {
    s8 slot = mLoading;
    if (slot < 0) {
        return;
    }
    if (!(mSample[slot]->mFlags & SAMPLE_READY)) {
        return;
    }
    mSlot[slot - 1].mUsed = 0;
    mLoading = -1;
    updateSamples();
}

// the shared seed stepped, its top 28 bits below n
static inline u32 randomBelow(u32 n) {
    gVariationRandomSeed = gVariationRandomSeed * 1664525 + 1013904223;
    return (gVariationRandomSeed >> 4) % n;
}

int cSoundBase::pickVariation() {
    u32 variation;
    u32 slots = miCacheSize;
    if (slots >= mVariationCount) {
        return -1;
    }
    variation = -1;
    int tries = slots + 1;
    while (tries > 0) {
        variation = randomBelow(mVariationCount);
        variation++;
        bool free = true;
        for (u32 i = 0; i < slots; i++) {
            if (mSlot[i].mVariation == variation) {
                free = false;
            }
        }
        if (free) {
            break;
        }
        tries--;
    }
    if (tries <= 0) {
        return -1;
    }
    return variation;
}

void cSoundBase::replaceUsed(u32 played) {
    mLastPlayed = played;
    void* loader = gSampleLoader;
    if (loader) {
        if (!sampleLoaderIsReading(loader)) {
            int used = -1;
            for (u32 i = 0; i < miCacheSize; i++) {
                if (mSlot[i].mUsed == 1 && i + 1 != played) {
                    used = i;
                    break;
                }
            }
            if (used >= 0) {
                int variation = pickVariation();
                if (variation >= 0) {
                    loadSlot(used + 1, variation, true);
                }
            }
        }
        if (played) {
            mSlot[played - 1].mUsed = 1;
        }
    }
}

void cSoundBase::preloadSlots() {
    u32 slots = miCacheSize;
    for (u32 i = 0; i < slots; i++) {
        loadSlot(i + 1, i + 1, false);
    }
}

bool cSoundBase::loadSlot(u32 slot, u32 variation, bool tryOnly) {
    char path[0x100];
    char name[0x100];
    void* loader = gSampleLoader;
    if (!loader) {
        return false;
    }
    if (tryOnly && sampleLoaderIsReading(loader)) {
        return false;
    }
    if (!mpStream->getPath(path, name, mSample[0]->mName, variation)) {
        return false;
    }
    if (!tryOnly) {
        while (sampleLoaderIsReading(loader)) {
            sampleLoaderPollRead(loader);
        }
    }
    if (!sampleLoaderStartRead(loader, mSample[slot], slotBuffer(slot), path, name)) {
        return false;
    }
    mLoading = slot;
    mSlot[slot - 1].mVariation = variation;
    mSlot[slot - 1].mUsed = 0;
    if (!tryOnly) {
        while (sampleLoaderIsReading(loader)) {
            sampleLoaderPollRead(loader);
        }
        finishLoad();
    }
    return true;
}

// ---- static initialiser: the flags type, the class descriptor and the property definitions ----

#define SOUND_FLAG(flag) cFlagValue(#flag, flag)

static cFlagsDescriptor sSoundFlags("eSoundFlags",
    SOUND_FLAG(PLAY_PAN) | SOUND_FLAG(PLAY_ATTENUATE) | SOUND_FLAG(PLAY_DOPPLER) | SOUND_FLAG(PLAY_STATIONARY)
    | SOUND_FLAG(PLAY_NOT_TV) | SOUND_FLAG(PLAY_REMOTE));

REFLECT_STATICS(cSoundBase, cBase, cSoundBase::create, cTypeLink(0))

// The sample member's definition
inline sSampleResource::sSampleResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                        int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

REFLECT_REGISTRAR(cSoundBaseRegistrar, sSoundBaseRegistrar)

inline cSoundBaseRegistrar::cSoundBaseRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mPriority, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mVolume, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mVolumeVariation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mPitchMultiplier, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mPitchMultiplierVariation, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mFalloffMin, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mFalloffMax, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cSoundBase, "sUInt32", mFlags, 1, 4);
    REFLECT_PROPERTY(sSampleResource, cSoundBase, "sSample", mSample, 5, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mLikelyhood, 5, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cSoundBase, "sFloat32", mRemoteVolumeMultiplier, 1, 4);

    static cPropertyGroup sVariationCache(cFxString("VariationCache"), cFxStringBuf("Variation Cache"),
                                          &cSoundBase::sClass);
    REFLECT_PROPERTY(cSUInt32PropertyDef, cSoundBase, "sUInt32", miCacheSize, 1, 4);
    static cPropertyGroupEnd sVariationCacheEnd;
}
