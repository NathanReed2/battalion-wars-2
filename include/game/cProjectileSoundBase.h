// Which sound a projectile makes.
#ifndef GAME_CPROJECTILESOUNDBASE_H
#define GAME_CPROJECTILESOUNDBASE_H

#include "game/cBase.h"

class cSoundBase;
class cTypeList;
struct cObjectCreateArgs;

class cProjectileSoundBase : public cBase {
public:
    REFLECT_DECLARE(cProjectileSoundBase)

    cProjectileSoundBase();
    virtual ~cProjectileSoundBase();
    virtual void onLevelLoaded();                                          // empty

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cSoundBase* mTravellingSoundBase;
  cSoundBase* mTravellingUnderwaterSoundBase;
  cSoundBase* mBySoundBase;
  f32 mByDistance;
  f32 mByChance;
  f32 mByActivationDelay;
};

#endif
