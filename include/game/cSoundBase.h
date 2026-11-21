// A sound: up to five samples (alternatives, picked
// by their likelihoods), with volume, pitch, falloff and play flags.
// A sound with a single sample file can have numbered variations of it on disc; a small cache then holds some of them
// in the sample slots 1.. (soundAttachVariationStream, the cache functions).
#ifndef GAME_CSOUNDBASE_H
#define GAME_CSOUNDBASE_H

#include "game/cBase.h"
#include "game/cSample.h"
#include "game/cObjectCreateArgs.h"
#include "game/cClassDescriptor.h"

struct sVector4;

class cVoiceOverSampleNamer;

// The flags of mFlags
enum {
    PLAY_PAN = 0x1,
    PLAY_ATTENUATE = 0x2,
    PLAY_DOPPLER = 0x4,
    PLAY_STATIONARY = 0x10,
    PLAY_NOT_TV = 0x800,
    PLAY_REMOTE = 0x1000
};

// A cached variation (mSlot[i] belongs to mSample[i + 1])
struct sSoundCacheSlot {
    u8 mVariation : 7;                  // the variation held, 1 to mVariationCount
    u8 mUsed : 1;                       // played since it was loaded: the next one to be replaced
};

class cSoundBase : public cBase {
public:
    REFLECT_DECLARE(cSoundBase)
    cSoundBase();
    virtual void onLevelLoaded();                                  // after the load

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    bool isStationary() const;
    void updateSamples();                                   // count, likelihood sum, loop flag and mean duration of the samples
    int pickSample() const;                                     // a sample by likelihood, not the loading or the last played one
    void* slotBuffer(int);                                  // the data of a sample slot (0: the sample's own)
    void finishLoad();                                      // once the sample being loaded is ready
    int pickVariation();                                    // a variation that is not cached, or -1
    void replaceUsed(u32);                                  // after sample slot n was played, loads another variation over a used slot
    void preloadSlots();
    bool loadSlot(u32, u32, bool);                          // variation into sample slot, without waiting if the last is set

  cSample* mSample[5];
  f32 mLikelyhood[5];
  f32 mVolume;
  f32 mVolumeVariation;
  f32 mFalloffMin;
  f32 mFalloffMax;
  f32 mPitchMultiplier;
  f32 mPitchMultiplierVariation;
  f32 mPriority;                   // onLevelLoaded multiplies it by 0.01
  u32 mPlayingCount;                      // cleared by the constructor
  u32 mFlags;                      // eSoundFlags
  f32 mRemoteVolumeMultiplier;
  u32 mSampleCount;                // samples that are set and valid
  f32 mLikelyhoodSum;              // their likelihoods added
  u8 mHasLoop;                     // a sample is a loop: BuildingImp starts the sound as its ambient loop
  f32 mMeanDuration;               // their durations averaged
  u32 miCacheSize;                 // variations kept in the cache
  cVoiceOverSampleNamer* mpStream;          // set by soundAttachVariationStream
  u8 mVariationCount;              // variations of mSample[0] found by the stream
  s8 mLoading;                     // sample slot being loaded, -1 none
  s8 mLastPlayed;                  // sample slot played last, -1 none
  sSoundCacheSlot mSlot[4];
  u8* mpCache;                   // the slots' data
  u32 mSlotSize;                   // bytes of one slot
};

extern "C" {
void soundHandleRelease(u32* handle);
u32 soundPlayWithDefaultTag(cSoundBase* sound, void* owner, const sVector4* position, void (*callback)(void*), int userData, int unscaled, int forceTv);
void soundHandleLetPlayOut(u32* handle);  // stops the sound of the handle
void soundHandleReleaseMutingUnlooped(u32* handle);
bool soundAttachVariationStream(cSoundBase* sound, cVoiceOverSampleNamer* stream);
void soundHandleMuteAndRelease(u32* handle);
}

#endif
