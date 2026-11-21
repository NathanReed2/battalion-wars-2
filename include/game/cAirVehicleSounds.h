// The sounds a cAirVehicle keeps playing: its engine loops and
// landing gear sounds, as voice handles. The owner is the vehicle's cAirVehicleSoundBase. Not polymorphic.
#ifndef GAME_CAIRVEHICLESOUNDS_H
#define GAME_CAIRVEHICLESOUNDS_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cAirVehicleSoundBase;

class cAirVehicleSounds {
public:
    cAirVehicleSounds(cAirVehicleSoundBase* base);
    ~cAirVehicleSounds();
    void release();                                             // lets every voice go
    void playLandingGearDown(const sVector4* position);         // tag AVE2, stops the up sound, starts the loop
    void playLandingGearUp(const sVector4* position);           // tag AVE3, stops the down sound, starts the loop
    void startLandingGearLoop(const sVector4* position);        // tag AVE4
    void stopLandingGearLoop();
    void updateEngine(const sVector4* position);                // the four engine loops follow the curves

  cAirVehicleSoundBase* mpBase;
  u32 mHandle04;
  u32 mHandle08;
  u32 mExtraLoopHandle;
  f32 mCurveInput[2];                  // the two inputs of the engine curves
  u32 mIdleHandle;                     // AVE5: cAirVehicleEngineSoundBase::mIdleLoopSoundBase
  u32 mEngineLoop1Handle;              // AVE6
  u32 mEngineLoop2Handle;              // AVE7
  u32 mAirLoopHandle;                  // AVE8
  u32 mLandingGearDownHandle;
  u32 mLandingGearUpHandle;
  u32 mLandingGearLoopHandle;
  sVector4* mpSourcePosition;                    // cAirVehicle::onLevelLoaded stores the vehicle's position
};

#endif
