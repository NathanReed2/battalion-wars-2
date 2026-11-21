// A projectile's sounds: the travelling sound of its
// cProjectileSoundBase (the underwater one below the water level) and the one-shot "by" sound near a camera.
#ifndef GAME_CPROJECTILESOUNDS_H
#define GAME_CPROJECTILESOUNDS_H

#include "game/gtypes.h"

struct sVector4;

class cProjectileSoundBase;

class cProjectileSounds {
public:
    cProjectileSounds();
    ~cProjectileSounds();                                    // releaseVoice(), then the delete when the flag is above 0
    void setSoundBase(cProjectileSoundBase* soundBase);
    void releaseVoice();                                 // soundHandleMuteLoopOrLetPlayOut on the voice
    bool updateUnderwater(const sVector4* position);
    void updateTravellingSound(const sVector4* position, int starting);
    void playAt(const sVector4* position);           // starts the sound at the position (the nearest camera's listener);
    void releaseLoopingSound();
    void update(u32 id, const sVector4* position);
    void playBySound(const sVector4* position);

  cProjectileSoundBase* mpSoundBase;
  u32 mVoiceHandle;
  f32 mByTime;                              // playAt: the game time plus mByActivationDelay; no "by" sound before it
    u32 mFlags;                                // 0; bit 0: the "by" sound was tried; bit 1: under water; bit 2: travelling
};

#endif
