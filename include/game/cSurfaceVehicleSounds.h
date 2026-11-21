// The sounds of a surface vehicle; the owner is the vehicle's cSurfaceVehicleSoundBase.
#ifndef GAME_CSURFACEVEHICLESOUNDS_H
#define GAME_CSURFACEVEHICLESOUNDS_H

#include "game/sVector4.h"

struct sVector4;

class cSurfaceVehicleSoundBase;

class cSurfaceVehicleSounds {
public:
    cSurfaceVehicleSounds(void* owner);
    ~cSurfaceVehicleSounds();
    virtual void stopSounds();                               // lets go of its 13 sound handles
    virtual void updateSounds(const sVector4* position);       // updates the sounds at a position

    void setPower(f32);                                 // moves towards the power, limited per frame
    void setSpeed(f32);
    void playKilled(const sVector4*);
    void updateTurret(const sVector4*);
    void updateBarrel(const sVector4*);
    f32 movingVolume(f32);                              // (speed)
    bool updateUnderwater(const sVector4*);
    void stopFade();

  cSurfaceVehicleSoundBase* mpBase;
  u32 mHandle08;
  u32 mHandle0C;
  u32 mHandle10;
  u32 mTurretHandle;
  u32 mBarrelHandle;
  u32 mTrackHandle;
  f32 mPower;                              // the engine curves' two inputs
  f32 mSpeed;
  f32 mLastPower;                          // the last update's inputs (for the gear change)
  f32 mLastSpeed;
  u32 mIdleHandle;
  u32 mEngineLoop1Handle;
  u32 mEngineLoop2Handle;
  u32 mHandle3C;
  u32 mRumbleHandle;
  u32 mWakeHandle;
  u32 mFadeIdleHandle;                     // the loops left fading when the vehicle went into or out of the water
  u32 mFadeEngineLoop1Handle;
  u32 mFadeEngineLoop2Handle;
  u32 mFadeWakeHandle;
  f32 mFadeTimer;
  f32 mFadeTime;
  f32 mIdleVolume;
  f32 mIdlePitch;
  f32 mEngineLoop1Volume;
  f32 mEngineLoop1Pitch;
  f32 mEngineLoop2Volume;
  f32 mEngineLoop2Pitch;
  f32 mRumbleVolume;
  f32 mRumblePitch;
  f32 mLastSkidTime;                       // the game time of the last skid sound
  s8 mRumbleSurface;                       // the surface the rumble loop plays for, -1 none
  u8 mbSkidding;
  s8 mKeepBarrel;                          // the barrel sound goes on when the barrel stops
  u8 pad_87;
  f32 mTurretSpeed;
  f32 mBarrelSpeed;
  u8 mUnderwater;
  u8 pad_91[3];
  f32 mWake;
  const sVector4* mpPosition;              // the unit's mPosition
};

// The spring, rattle and skid sounds are C functions on it (physics_calls.h).

extern "C" {
void surfaceSoundPlaySkid(cSurfaceVehicleSounds* sound, f32 volume, const sVector4* position);
}

#endif
