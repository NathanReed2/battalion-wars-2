// Reflected class.
#ifndef GAME_CWATERVEHICLESOUNDBASE_H
#define GAME_CWATERVEHICLESOUNDBASE_H

#include "game/cSurfaceVehicleSoundBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSoundBase;

class cWaterVehicleSoundBase : public cSurfaceVehicleSoundBase {
public:
    REFLECT_DECLARE(cWaterVehicleSoundBase)
    cWaterVehicleSoundBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static cTypeList sBaseTypes;

  cSoundBase* mpSprayLoopSoundBase;            // "mSprayLoopSoundBase"
  cSoundBase* mpGroundingDamageSoundBase;      // "mGroundingDamageSoundBase"
};

#endif
