// The water vehicle's spray and grounding sounds on top of cSurfaceVehicleSounds, created by cWaterVehicle.
#ifndef GAME_CWATERVEHICLESOUNDS_H
#define GAME_CWATERVEHICLESOUNDS_H

#include "game/cSurfaceVehicleSounds.h"

class cWaterVehicleSoundBase;
class cSoundBase;

extern "C" {
// (sound, tag, owner, position, callback, user data, unscaled, force on tv): starts the sound, returns the voice handle
u32 soundPlay(cSoundBase* sound, u32 tag, void* owner, const sVector4* position, void (*callback)(void*), int userData, int unscaled, int forceTv);
void soundHandleMuteLoopOrLetPlayOut(u32*);
void soundHandleMuteAndRelease2(u32*);                 // the same code as soundHandleMuteAndRelease
void soundHandleReleaseMutingUnlooped(u32*);
void soundHandleRelease(u32*);
}

class cWaterVehicleSounds : public cSurfaceVehicleSounds {
public:
    cWaterVehicleSounds(cWaterVehicleSoundBase* owner);
    virtual void stopSounds();
    virtual void updateSounds(const sVector4* position);               // starts the spray loop when the owner has one

    void setSprayVolume(f32 a, f32 b);                          // the mean of both
    void startGrounding(const sVector4* position);
    void stopGrounding();

  u32 mSprayHandle;                                // mpSprayLoopSoundBase's voice
  u32 mGroundingHandle;                            // mpGroundingDamageSoundBase's voice
  cWaterVehicleSoundBase* mpSoundBase;
};

#endif
