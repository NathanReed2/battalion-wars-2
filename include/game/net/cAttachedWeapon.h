// A unit's weapon (a cWeapon, as weaponCreateFromType makes it) as the unit code sees it: unitSelectWeapon,
// the weapon table, a character's mpAttachedWeapon
#ifndef GAME_CATTACHEDWEAPON_H
#define GAME_CATTACHEDWEAPON_H

#include "game/gtypes.h"
#include "game/net/cOrderUnit.h"
#include "game/cObjectId.h"
#include "game/cObjectIdRef.h"

// The weapon's data.
struct sWeaponProjectileInfo {
  u8 pad_00[0x7C];
  u32 mFlags7C;                   // added to the collision groups of its line query
  u8 pad_80[4];
  u32 mFlags84;                   // bit 0x1000 and 0x2000 are tested
  u8 pad_88[0xDC - 0x88];
    f32 mBombDropDistance;
};

// The weapon's type data.
struct sWeaponInfo {
  u8 pad_00[0x2C];
  f32 mReloadTime;                     // the weapon has ammo to fire when its count is above 0 or this is 0 or less
  u8 pad_30[8];
  f32 mMinFireAngle;                     // compared with pi (a turret that turns all the way round needs no aiming)
  f32 mMinTurretAngle;                     // the turret's lower limit; with mMaxTurretAngle the whole circle when they reach -pi and pi
  f32 mMaxTurretAngle;                     // the upper limit
  f32 mMinBarrelAngle;                     // the barrel's lower limit
  f32 mMaxBarrelAngle;                     // the barrel's upper limit
  u8 pad_4C[0x54 - 0x4C];
  f32 mMinRange;                      // handed to the controller as the first float of its move
  f32 mMaxRange;                      // a distance: the squared distance to the watched unit is compared with its square
  f32 mOptimumRange;                      // a second distance, tested like mMaxRange for the order's flag 2
  u8 pad_60[0xF4 - 0x60];
    u32 mFlagsF4;
    u8 pad_F8[0x104 - 0xF8];
  sWeaponProjectileInfo* mpBulletType;
  u8 pad_108[0x120 - 0x108];
  u8 mFreeAttackFlags;                     // compared with 0xFF
};

struct cModelNode;

// The weapon's aiming state.
struct sWeaponMount {
  u8 pad_00[0x48];
  sVector4 mPosition;
};

struct sHeader1AC {
  sWeaponInfo* mpInfo;
  u8 pad_004;
  u8 mbMuzzleShotClear;                      // weaponIsFirstResultFresh: the first aim test's cached result
  u8 mbShotClear;                      // weaponIsSecondResultFresh: the second aim test's cached result
  u8 pad_007[0x0D];
  u8 pad_014[0x30 - 0x14];
  s32 mpTurretNode;
  u8 pad_034[4];
  sWeaponMount* mpMount;
  u8 pad_03C[4];
  cModelNode* mpNode;             // a model node: its position and matrix rows are read
  u8 pad_044[0x68 - 0x44];
  sVector4 mMatrixForward;                // a direction: cSurfaceVehicleControlOrder::updateWeapons takes it into the unit's frame for the recoil
  sVector4 mMatrixPosition;                // a position: cAirVehicleControlOrder::updateWeapons aims from it
  u8 pad_088[0x90 - 0x88];
  s16 mAmmoInClip;                     // the ammunition
  u8 pad_092[0xA8 - 0x92];
  u32 mFlags;                   // 0x40, 0x1040 and 0x1000 are tested
    u8 pad_0AC[0xC0 - 0xAC];
  f32 mIdleAimTime;
  u8 mbFiringBlocked;
  u8 pad_0C5[0x1AC - 0xC5];
};

class cAttachedWeapon : public sHeader1AC {
public:
    virtual void destroyWeapon();
    virtual void updateWeapon();
    virtual void getFirstSound();
    virtual void getSecondSound();
    virtual cObjectIdRef fireShot(cObjectIdRef target, const sVector4* direction);   // fires at the target (an id, the id of no object for none) along the direction
    virtual void fireAtTarget(cObjectId target);       // the id of the order's target
    virtual void stopEffects();
    virtual bool isAdvanced();                       // cAdvancedWeapon::isAdvancedWeapon returns 1
    virtual bool updatePlayerInput(cPlayerController* controller);   // cAdvancedWeapon::wantsToFire takes the player's input
    virtual bool isReloading();
    virtual void stopFiring();
    virtual bool hasCharge();
    virtual void onAimStart();
    virtual void onAimStop();
    virtual void onTargetLost();
    virtual void startCharge();
    virtual bool firesOnRelease();                       // cAdvancedWeapon::usesPowerBar returns 0
};

extern "C" cAttachedWeapon* unitSelectWeapon(const cOrderUnit* entity, int flag);

#endif
