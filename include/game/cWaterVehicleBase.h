// Reflected class. The type
// data of the water vehicles (boats, submarines): the physics and sound bases and the dive values.
#ifndef GAME_CWATERVEHICLEBASE_H
#define GAME_CWATERVEHICLEBASE_H

#include "game/cSurfaceVehicleBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSoundBase;
class cTequilaEffect;
class cWaterVehiclePhysicsBase;
class cWaterVehicleSoundBase;

class cWaterVehicleBase : public cSurfaceVehicleBase {
public:
    cWaterVehicleBase();
    virtual void onPropertyChanged(const cFxString& name, int index);   // builds the function-local static string "mSubmergeChannelFXSlots" and does nothing else
    virtual ~cWaterVehicleBase();
    virtual void onLevelLoaded();                                          // cSurfaceVehicleBase::onLevelLoaded, then copies each physics base into its new-engine member that is still 0
    virtual cSurfaceVehicleSoundBase* getSoundBase();               // returns mpWaterVehicleSoundBase
    virtual cSurfaceVehiclePhysicsBase* getPhysicsBase(int engine); // returns mPhysicsBase for any engine
    virtual cWaterVehicleSoundBase* getWaterVehicleSoundBase();     // returns mpWaterVehicleSoundBase
    REFLECT_DECLARE(cWaterVehicleBase)

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    // the physics bases for an engine (1 is the new one)
    cWaterVehiclePhysicsBase* getEnginePhysicsBase(int engine) {
        return engine == 1 ? mPhysicsBaseNewEngine : mPhysicsBase;
    }
    f32 getDiveDepth();
    cWaterVehiclePhysicsBase* getEngineAltPhysicsBase(int engine) {
        return engine == 1 ? mAltPhysicsBaseNewEngine : mAltPhysicsBase;
    }

    // the members of the dive
  cWaterVehiclePhysicsBase* mPhysicsBase;             // "mPhysicsBase"
  cWaterVehiclePhysicsBase* mAltPhysicsBase;          // "mAltPhysicsBase"
  cWaterVehiclePhysicsBase* mPhysicsBaseNewEngine;    // "mPhysicsBaseNewEngine"; filled from mPhysicsBase when the level loads and it is 0
  cWaterVehiclePhysicsBase* mAltPhysicsBaseNewEngine; // "mAltPhysicsBaseNewEngine"; filled from mAltPhysicsBase when the level loads and it is 0
  cWaterVehicleSoundBase* mpWaterVehicleSoundBase;    // "mpWaterVehicleSoundBase"
  u32 mWaterVehicleFlags;                             // "mWaterVehicleFlags"; bit 0 allows the dive order
  f32 mDiveDepth;                                     // "mDiveDepth"
  f32 mDiveTime;                                      // "mDiveTime"
  f32 mOxygenTime;                                    // "mOxygenTime"
  f32 mOxygenRechargeTime;                            // "mOxygenRechargeTime"
  u16 mDrownDamagePerSecond;                          // "mDrownDamagePerSecond"
  u8 pad_46A[0x46C - 0x46A];
  cTequilaEffect* mpOneShotSurfacingEffect;           // "mpOneShotSurfacingEffect"
  cTequilaEffect* mpOneShotDivingEffect;              // "mpOneShotDivingEffect"
  cSoundBase* mpDivingSound;                          // "mpDivingSound"
  cSoundBase* mpSurfacingSound;                       // "mpSurfacingSound"
  cSoundBase* mpSurfacingAlarm;                       // "mpSurfacingAlarm"
  s8 mSubmergeChannelFXSlots[2];                      // "mSubmergeChannelFXSlots"; not set by the constructor
  u8 pad_482[0x488 - 0x482];
};

#endif
