// Reflected class. The type of an advanced weapon (cAdvancedWeapon): its
// power bar (limit and fill / drain times), rumble, overheat and permanent effects, and the envelope of its three phases.
// Members and types from the registrations in the static initialiser.
#ifndef GAME_CADVANCEDWEAPONBASE_H
#define GAME_CADVANCEDWEAPONBASE_H

#include "game/sWeaponBase.h"
#include "game/cTypeList.h"

class cAttackSustainReleaseEnvelope;
class cTequilaEffect;
class cSoundBase;
class cObjectCreateArgs;

class cAdvancedWeaponBase : public sWeaponBase {
public:
    cAdvancedWeaponBase();
    virtual ~cAdvancedWeaponBase();
    virtual void onPropertyChanged(const cFxString& name, int index);   // empty
    virtual int getAdvancedWeaponType();                                         // mAdvancedWeaponType
    REFLECT_DECLARE(cAdvancedWeaponBase)
    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();                                    // empty
    static cTypeList sBaseTypes;

  cAttackSustainReleaseEnvelope* mAttackSustainReleaseEnvelope;
  s32 mAdvancedWeaponType;                        // eAdvancedWeaponType
  f32 mPowerUpTime;
  f32 mPowerDownTime;
  f32 mPowerBarMax;
  u8 mRumbleAtMaxPower;                           // 150 in the constructor
  u8 mRumbleAtMinPower;
  u8 pad_13E[2];
  cTequilaEffect* mOverheatEffect;
  cTequilaEffect* mPermanentEffect;
  cSoundBase* mpOverheatSound;
  u8 pad_14C[4];
};

#endif
