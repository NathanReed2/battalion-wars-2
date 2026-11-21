// Reflected class; members from the property table.
#ifndef GAME_CAIRVEHICLESOUNDBASE_H
#define GAME_CAIRVEHICLESOUNDBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSoundBase;
class cAirVehicleEngineSoundBase;

class cAirVehicleSoundBase : public cBase {
public:
    REFLECT_DECLARE(cAirVehicleSoundBase)
    cAirVehicleSoundBase();
    virtual void onLevelLoaded();                                          // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cSoundBase* mBurningLoopSoundBase;
  cSoundBase* mKilledSoundBase;
  cSoundBase* mTakeOffSoundBase;
  cSoundBase* mLandSoundBase;
  cSoundBase* mLandingGearUpSoundBase;
  cSoundBase* mLandingGearDownSoundBase;
  cSoundBase* mLandingGearLoopSoundBase;
  cAirVehicleEngineSoundBase* mAirVehicleEngineSoundBase;
};

#endif
