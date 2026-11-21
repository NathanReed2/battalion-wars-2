// Reflected class. The sounds of a weapon.
#ifndef GAME_CWEAPONSOUNDBASE_H
#define GAME_CWEAPONSOUNDBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cSoundBase;

class cWeaponSoundBase : public cBase {
public:
    REFLECT_DECLARE(cWeaponSoundBase)
    cWeaponSoundBase();
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    void stampTime();                                           // the time now
    bool isDelayPending() const;                                // the time now is before the stamp plus the delay

  cSoundBase* mLaunchSoundBase;        // "mLaunchSoundBase"
  cSoundBase* mReloadSoundBase;        // "mReloadSoundBase"
  cSoundBase* mEndFireSoundBase;       // "mEndFireSoundBase"
  cSoundBase* mpDrawSound;             // "mpDrawSound"
  cSoundBase* mpFirePowerLevelLow;     // "mpFirePowerLevelLow"
  cSoundBase* mpFirePowerLevelMedium;  // "mpFirePowerLevelMedium"
  cSoundBase* mpFirePowerLevelHigh;    // "mpFirePowerLevelHigh"
  cSoundBase* mpFirePowerLevelLowDistant;      // "mpFirePowerLevelLowDistant"
  cSoundBase* mpFirePowerLevelMediumDistant;   // "mpFirePowerLevelMediumDistant"
  cSoundBase* mpFirePowerLevelHighDistant;     // "mpFirePowerLevelHighDistant"
  cSoundBase* mpBarrelRotateSound;     // "mpBarrelRotateSound"
  s32 mFireType;                       // "mFireType" (eWeaponSoundBaseFireTypes)
  f32 mReloadDelay;                    // "mReloadDelay"
  f32 mDistantCheckDelay;              // "mDistantCheckDelay"
  f32 mDistantLaunchDistance;          // "mDistantLaunchDistance"
  cSoundBase* mDistantLaunchSoundBase; // "mDistantLaunchSoundBase"
  f32 mStamp;                          // the time of stampTime
  u8 mChooseRandomLaunchPitchAtStart;  // "mChooseRandomLaunchPitchAtStart"
  f32 mDelayForLaunchSound;            // "mDelayForLaunchSound"
  f32 mfBarrelRotateVolumeIncreaseRate;    // "mfBarrelRotateVolumeIncreaseRate"
};

#endif
