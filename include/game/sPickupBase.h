// Reflected class (cPickup).
// A collectable item: its models, effects, timings and sound. Member names are the property names registered by the
// static initialiser (cPickupInit).
#ifndef GAME_SPICKUPBASE_H
#define GAME_SPICKUPBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"

class cTypeList;
class cNodeHierarchy;
class cSoundBase;
class cTequilaEffect;

class sPickupBase : public cBase {
public:
    REFLECT_DECLARE(sPickupBase)
    virtual ~sPickupBase();
    virtual void onLevelLoaded();                              // mRotationRate scaled; files itself in the pickup base table (index byte mTableIndex)

    sPickupBase();
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  cNodeHierarchy* mModel;
  cSoundBase* mHitSoundBase;
  int mType;                               // ePickupType
  s32 mData;
  f32 mRotationRate;
  u32 mCollideType;                              // set by the factory (0x100000), not registered
  f32 mfGroundLightFactor;
  f32 mfGroundLightColourSaturation;
  f32 mDespawnTimeOut;
  f32 mAutoRespawnTime;
  f32 mAbsoluteHeight;
  f32 mActiveEffectStartTime;
  f32 mFallSpeed;
  f32 mFallTime;
  f32 mRiseSpeed;
  f32 mRiseTime;
  cTequilaEffect* mSpawnEffect;
  cTequilaEffect* mActiveEffect;
  cTequilaEffect* mHitEffect;
  cTequilaEffect* mDespawnEffect;
  u8 mTableIndex;                          // the number of the entry in the pickup base table
  u8 pad_65[3];
};

#endif
