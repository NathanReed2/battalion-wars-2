// Reflected class. The engine loops of a ground vehicle: members
// the property table; the mGearChangeValues count is mGearChangeCount.
#ifndef GAME_CGROUNDVEHICLEENGINESOUNDBASE_H
#define GAME_CGROUNDVEHICLEENGINESOUNDBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"

class cSurfaceVehicleSoundBase;

class cSoundBase;
class cSoundCurve;
class cTypeList;

class cGroundVehicleEngineSoundBase : public cBase {
public:
    REFLECT_DECLARE(cGroundVehicleEngineSoundBase)

    cGroundVehicleEngineSoundBase();
    virtual ~cGroundVehicleEngineSoundBase();
    virtual void onLevelLoaded();                                          // counts the gear values, scans the rumble loops
    virtual void onPropertyChanged(const cFxString& name, int index);   // mGearChangeValues recounts them

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    void countGearChanges();

    static cTypeList sBaseTypes;

  cSoundBase* mIdleLoopSoundBase;
  cSoundBase* mIdleLoopSoundBaseUnderwater;
  cSoundCurve* mIdleLoopVolumeCurve;
  u32 mIdleLoopVolumeCurveController;      // eCurveController
  cSoundCurve* mIdleLoopPitchCurve;
  u32 mIdleLoopPitchCurveController;
  cSoundBase* mEngineLoop1SoundBase;
  cSoundBase* mEngineLoop1SoundBaseUnderwater;
  cSoundCurve* mEngineLoop1VolumeCurve;
  u32 mEngineLoop1VolumeCurveController;
  cSoundCurve* mEngineLoop1PitchCurve;
  u32 mEngineLoop1PitchCurveController;
  f32 mEngineLoop1OffGroundPitchModifier;
  f32 mEngineLoop1OffGroundHeight;
  cSoundBase* mEngineLoop2SoundBase;
  cSoundBase* mEngineLoop2SoundBaseUnderwater;
  cSoundCurve* mEngineLoop2PitchCurve;
  u32 mEngineLoop2VolumeCurveController;
  cSoundCurve* mEngineLoop2VolumeCurve;
  u32 mEngineLoop2PitchCurveController;
  f32 mEngineLoop2OffGroundPitchModifier;
  f32 mEngineLoop2OffGroundHeight;
  cSoundBase* mRumbleLoopSoundBase[27];
  cSoundCurve* mRumbleLoopVolumeCurve;
  u32 mRumbleLoopVolumeCurveController;
  cSoundCurve* mRumbleLoopPitchCurve;
  u32 mRumbleLoopPitchCurveController;
  u32 mGearChangeCount;                    // not registered; the gear values above 0 (onLevelLoaded)
  cSoundBase* mGearChangeSoundBase;
  u32 mGearChangeController;
  f32 mGearChangeValues[5];
  f32 mMaxPowerIncreasePerSecond;
  f32 mMaxPowerDecreasePerSecond;
  f32 mReversePowerMultiplier;
  cSoundBase* mWakeLoopSoundBase;
  f32 mWakeDelayFactor;
  f32 mSpeedForMaxWake;
  f32 mUnderwaterFadeTime;
};

extern "C" {
bool groundEngineSoundHasCrossedGearChange(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1, f32 previous0, f32 previous1);
cSoundBase* groundEngineSoundGetRumbleLoop(cGroundVehicleEngineSoundBase* engine, s8 index);
f32 groundEngineSoundGetEngineLoop1Pitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetEngineLoop1Volume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetEngineLoop2Pitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetEngineLoop2Volume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetIdleLoopPitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetIdleLoopVolume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetRumbleLoopPitch(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 groundEngineSoundGetRumbleLoopVolume(cGroundVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 surfaceVehicleSoundGetRattleVolume(cSurfaceVehicleSoundBase* sound, f32 input);
f32 surfaceVehicleSoundGetSpringVolume(cSurfaceVehicleSoundBase* sound, f32 input);
}

#endif
