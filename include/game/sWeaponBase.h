// Reflected class (cWeapon). The type of a weapon (cWeapon): firing, ranges,
// turret and barrel limits, effectiveness against each target class, rumble, muzzle light, bullet and effect.
// Members and names from the registration; initial values from the constructor.
#ifndef GAME_SWEAPONBASE_H
#define GAME_SWEAPONBASE_H

#include "game/cBase.h"
#include "game/sVector4.h"
#include "game/sU8Color.h"

class sProjectileBase;
class cTequilaEffect;
class cWeaponSoundBase;
class cObjectCreateArgs;
class cTypeList;

// the values of the registered enum "eWeaponEffectiveness", the type of the Against... members
enum eWeaponEffectiveness {
    WE_INEFFECTIVE = 0,
    WE_POOR = 1,
    WE_AVERAGE = 2,
    WE_GOOD = 3,
    WE_PERFECT = 4
};

class sWeaponBase : public cBase {
public:
    sWeaponBase();
    virtual ~sWeaponBase();
    virtual void onPropertyChanged(const cFxString&, int);      // empty
    virtual void onLevelLoaded();                                      // the override of cBase::onLevelLoaded
    REFLECT_DECLARE(sWeaponBase)
    REFLECT_DECLARE_SUPER(sWeaponBase)
    virtual int getAdvancedWeaponType();                                         // returns 0 (cAdvancedWeaponBase overrides it)
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();                                    // empty
    static cTypeList sBaseTypes;

    // the bits of Flags: the items of the registered flags type "eWeaponBaseFlag"
    enum {
        WEPFLAG_FIREBARRELGRANDCHILDREN = 0x1,
        WEPFLAG_FIREFROMBARRELCHILDREN = 0x2,
        WEPFLAG_MULTIBARRELFIRE = 0x4,
        WEPFLAG_YROTATETURRET = 0x8,
        WEPFLAG_XROTATEBARREL = 0x10,
        WEPFLAG_NOPARENTVEL = 0x20,
        WEPFLAG_INFINITEAMMO = 0x40,
        WEPFLAG_SHOTLEAD = 0x80,
        WEPFLAG_HUMAN_WEAPON = 0x100,
        WEPFLAG_IGNORE_LOS = 0x200,
        WEPFLAG_NEVER_ATTACK_IF_INEFFECTIVE = 0x1000,
        WEPFLAG_INSTANT = 0x2000,
        WEPFLAG_CAN_DRIVE_ATTACK_ACTIONS = 0x4000,
        WEPFLAG_USE_AIM_ASSIST = 0x8000,
        WEPFLAG_BALLISTIC_HIGH_LOW = 0x10000,
        WEPFLAG_AI_SCATTER_ONLY = 0x20000,
        WEPFLAG_FIRE_ALL_IN_SEQUENCE = 0x40000
    };

  u8 pad_14[4];
  sVector4 LaunchVec;
  f32 TimeBetweenBullets;
  f32 ReloadTime;
  f32 ScatterAngle;
  f32 TimeToMaxScatterAngle;
  f32 MinFireAngle;
  f32 MinTurretAngle;
  f32 MaxTurretAngle;
  f32 MinBarrelAngle;
  f32 MaxBarrelAngle;
  f32 TurretSlewRate;
  f32 BarrelSlewRate;
  f32 MinRange;
  f32 MaxRange;
  f32 OptimumRange;
  f32 OptimumRangeSpread;
  f32 OptimumRangeBonus;
  f32 mMinReticuleRangeHint;
  f32 mMaxReticuleRangeHint;
  u8 mRumbleMin;
  u8 mRumbleMax;
  u8 pad_72[2];
  f32 mRumbleTime;
  u32 PreferredTargetType;
  f32 TargettingRangePenalty;
    // eWeaponEffectiveness, 28 members (all 2 after construction)
  s32 AgainstStratofortress;
  s32 AgainstBomber;
  s32 AgainstTransport;
  s32 AgainstGunship;
  s32 AgainstFighter;
  s32 AgainstDreadnaught;
  s32 AgainstBattleship;
  s32 AgainstFrigate;
  s32 AgainstSubmarine;
  s32 AgainstGunboat;
  s32 AgainstBattleStation;
  s32 AgainstAnitAir;
  s32 AgainstArtilliery;
  s32 AgainstHeavyTank;
  s32 AgainstLightTank;
  s32 AgainstHeavyTransport;
  s32 AgainstLightTransport;
  s32 AgainstRecon;
  s32 AgainstVetShotGun;
  s32 AgainstVetAntiAir;
  s32 AgainstVetGrenade;
  s32 AgainstVetFlamer;
  s32 AgainstVetAntiArmour;
  s32 AgainstVetHMG;
  s32 AgainstGrunt;
  s32 AgainstBuilding;
  s32 AgainstTroopInCover;
  s32 AgainstTroopInCapturePoint;
  u16 mTotalAmmo;                                      // 10000 after construction (not registered)
  u16 MaxAmmoInClip;
  u32 Flags;                                       // 0x40 after construction
  f32 mEffectLightRadius;
  sU8Color mEffectLightColour;
  u32 mEffectLightDuration;
  sProjectileBase* BulletType;
  cTequilaEffect* mTequilaEffect;
  f32 mAttack;
  f32 mDecay;
  u32 mSustain;
  f32 mPreferentialBias;
  cWeaponSoundBase* mpSoundBase;
  u8 mFreeAttackFlags;
  u8 pad_121[3];
  s32 mUsesAlternatePowerBar;                     // eBoolean
};

#endif
