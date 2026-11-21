// Reflected class. The engine loops of an air vehicle: members from the
// property table. The airEngineSoundGetIdleLoopVolume.. readers (volume, pitch) of the loops
// take two curve inputs and pick one per eAirVehicleCurveController.
#ifndef GAME_CAIRVEHICLEENGINESOUNDBASE_H
#define GAME_CAIRVEHICLEENGINESOUNDBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSoundBase;
class cSoundCurve;

class cAirVehicleEngineSoundBase : public cBase {
public:
    REFLECT_DECLARE(cAirVehicleEngineSoundBase)
    cAirVehicleEngineSoundBase();
    virtual void onLevelLoaded();                                          // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cSoundBase* mIdleLoopSoundBase;
  cSoundCurve* mIdleLoopVolumeCurve;
  u32 mIdleLoopVolumeCurveController;      // eAirVehicleCurveController
  cSoundCurve* mIdleLoopPitchCurve;
  u32 mIdleLoopPitchCurveController;
  cSoundBase* mEngineLoop1SoundBase;
  cSoundCurve* mEngineLoop1VolumeCurve;
  cSoundCurve* mEngineLoop1PitchCurve;
  cSoundBase* mEngineLoop2SoundBase;
  cSoundCurve* mEngineLoop2PitchCurve;
  cSoundCurve* mEngineLoop2VolumeCurve;
  u32 mEngineLoopVolumeCurveController;
  u32 mEngineLoopPitchCurveController;
  cSoundBase* mAirLoopSoundBase;
  cSoundCurve* mAirLoopVolumeCurve;
  u32 mAirLoopVolumeCurveController;
  cSoundCurve* mAirLoopPitchCurve;
  u32 mAirLoopPitchCurveController;
};

extern "C" {
f32 airEngineSoundReadCurve(cAirVehicleEngineSoundBase*, cSoundCurve* curve, u32 controller, f32 input0, f32 input1);
f32 airEngineSoundGetAirLoopPitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetAirLoopVolume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetEngineLoop1Pitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetEngineLoop1Volume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetEngineLoop2Pitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetEngineLoop2Volume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetIdleLoopPitch(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
f32 airEngineSoundGetIdleLoopVolume(cAirVehicleEngineSoundBase* engine, f32 input0, f32 input1);
}

#endif
