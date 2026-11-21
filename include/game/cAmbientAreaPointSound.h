// Reflected class, abstract. The area test and the spread of the positions belong to the derived shapes
// (cAmbientAreaPointSoundBox, cAmbientAreaPointSoundSphere).
// Bases: cWorldObject.
#ifndef GAME_CAMBIENTAREAPOINTSOUND_H
#define GAME_CAMBIENTAREAPOINTSOUND_H

#include "game/cWorldObject.h"
#include "game/cTypeList.h"

class cSoundBase;

// The members of "eAmbientAreaPointSounds"; mFlags also carries the internal bit 2
// (playing: the area test passed on the last update).
enum eAmbientAreaPointSounds {
    AAPS_VARY_POSITION = 1,
    AAPS_NOT_USER_ACTIVE = 4
};

class cAmbientAreaPointSound : public cWorldObject {
public:
    REFLECT_DECLARE(cAmbientAreaPointSound)
    REFLECT_DECLARE_SUPER(cAmbientAreaPointSound)

    cAmbientAreaPointSound();
    virtual ~cAmbientAreaPointSound();
    virtual void onLevelLoaded();                  // (cEntity's)
    virtual int onUpdate();                   // (cWorldObject's): the update
    virtual void stopLoopingSound();                 // (soundHandleMuteLoopOrLetPlayOut on mLoopHandle; the destructor calls it)
    virtual int isCameraInArea() = 0;              // nonzero while the sounds should play
    virtual void randomizePosition(sVector4*) = 0;    // called for AAPS_VARY_POSITION
    virtual void onOneShotPlayed(sVector4*) = 0;    // called with the position of each one-shot sound
    virtual void onUpdated() = 0;             // called every update

    static cTypeList sBaseTypes;
    static u32 sNextUpdateSlot;

  u32 mFlags;                  // "mFlags" (eAmbientAreaPointSounds)
  cSoundBase* mSoundBase;     // "mSoundBase": the one-shot sound
  f32 mOccuranceDelay;         // "mOccuranceDelay": 10; the time between two one-shot sounds
  f32 mDelayVariation;         // "mDelayVariation": 5; the delay varies by up to twice this
  f32 mHeightAboveGround;      // "mHeightAboveGround": 1
  cSoundBase* mLoopingSoundBase;   // "mLoopingSoundBase"
  u32 mUpdateSlot;             // the update runs on the frames whose counter matches it modulo 32
  f32 mNextPlayTime;           // game time of the next one-shot sound
  u32 mLoopHandle;             // the looping sound's voice
};

extern "C" void ambientSoundSetActive(cAmbientAreaPointSound*, bool);     // SetActive of the Lua binding: the area sounds only while the user-active flag is clear

#endif
