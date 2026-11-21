// A voice of the audio engine: one playing sound (taken from the freelist "Sound Instances";
// the game keeps it as a u32 handle, sound_calls.h).
#ifndef GAME_SVOICE_H
#define GAME_SVOICE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cSample;

// sVoice::mFlags
enum {
    VOICE_FOLLOW_LISTENER = 0x01,   // pans by the listener
    VOICE_FADE_BY_DISTANCE = 0x02,  // fades it by its distance to the listener
    VOICE_DOPPLER = 0x04,           // pitch shift from the distance change
    VOICE_PINNED = 0x10,            // its position is the voice's own copy (mPosition)
    VOICE_PAN_LEFT = 0x20,          // pan -1
    VOICE_PAN_RIGHT = 0x40,         // pan +1
    VOICE_PAN_SWEEP = 0x100,        // pan = sin(phase * pi/2)
    VOICE_PAN_MASK = 0x161,
    VOICE_FULL_GAIN = 0x200,        // gain 1 (no distance fade); picks the volume group
    VOICE_SLOT1_VOLUME_ONLY = 0x400,        // the voice's volume is the slot volume alone, not getVolume() * slot volume
    VOICE_MIX_CLEAR_1 = 0x800,      // clears mMixFlags bit 0
    VOICE_MIX_SET_2 = 0x1000,       // sets mMixFlags bit 1
    VOICE_ENDED = 0x40000000,       // the slot gave it up; the voice is released
    VOICE_PITCH_DIRTY = 0x80000000  // the pitch changed; it is applied
};

struct sVoice {
  sVoice* mpNext;                  // list of the live voices
  u32 mTag;                      // the sound's tag; copied into the release history
  u32 mFlags;
  f32 mVolume;
  f32 mPitch;
  f32 mGainScale;                  // multiplied with the attenuation into mGain
  u32* mpOwner;                    // the owner's handle slot; cleared on release
  sVector4* mpPosition;            // the owner's position, or mPosition once the voice is pinned
  sVector4 mPosition;
  void (*mpCallback)(sVoice*, int);    // called when the voice ends
  f32 mPanSweep;
  int mUserData;                   // the callback's second argument
  f32 mNear;                       // full volume up to this distance
  f32 mFar;                        // silent beyond it
  s32 mSlot;                       // index into the mixer slot table, -1: none
  f32 mLastDistance;
  f32 mAttenuation;
  u8 mSlotVolumeSet;                       // set when the slot volume was set
  u8 pad_51[3];
  f32 mGain;
  f32 mRemoteVolume;                      // the remote volume, applied to the AX voice
  u32 mMixFlags;
  cSample* mpSample;
  u8 pad_64[4];
};

#endif
