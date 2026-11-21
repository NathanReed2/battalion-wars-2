// The sound settings of a surface vehicle's engine.
#ifndef GAME_CSURFACEVEHICLESOUNDBASE_H
#define GAME_CSURFACEVEHICLESOUNDBASE_H

#include "game/cBase.h"

class cSoundBase;
class cSoundCurve;
class cTypeList;
class cGroundVehicleEngineSoundBase;

class cSurfaceVehicleSoundBase : public cBase {
public:
    REFLECT_DECLARE(cSurfaceVehicleSoundBase)
    REFLECT_DECLARE_SUPER(cSurfaceVehicleSoundBase)

    cSurfaceVehicleSoundBase();
    virtual ~cSurfaceVehicleSoundBase() {}
    virtual void onLevelLoaded();

    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // members from the property table
  cSoundBase* mOnFireScreamSoundBase;
  cSoundBase* mSkidSoundBase;
  cSoundBase* mBurningLoopSoundBase;
  cSoundBase* mKilledSoundBase;
  cSoundBase* mTurretMovingSoundBase;
  cSoundBase* mBarrelMovingSoundBase;
  f32 mSkidFrequency;
  cSoundBase* mSuspensionSpringSoundBase;
  cSoundCurve* mSuspensionSpringVolumeCurve;
  cSoundBase* mRattleSoundBase;
  cSoundCurve* mRattleVolumeCurve;
  cGroundVehicleEngineSoundBase* mGroundVehicleEngineSoundBase;
};

#endif
