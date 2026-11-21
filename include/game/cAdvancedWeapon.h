// The advanced weapon: a weapon with a power bar and a phase state (0, 1, 2; 3 when idle) that calls the
// derived class's onState. The advanced weapon types derive from it.
#ifndef GAME_CADVANCEDWEAPON_H
#define GAME_CADVANCEDWEAPON_H

#include "game/cWeapon.h"
#include "game/cAdvancedWeaponStateCallback.h"
#include "game/cAdvancedWeaponBase.h"
#include "game/cEffectHandle.h"

class cAdvancedWeaponBase;
class cAttackSustainReleaseEnvelope;
class cPhase;

class cAdvancedWeapon;
class cAdvancedWeaponPowerBar;
class cTequilaEffect;
class cSoundBase;

// callees in cAdvancedWeapon / cRifleWeapon (their other users are the derived weapons)
extern "C" {
cAdvancedWeaponBase* advancedWeaponGetType(cAdvancedWeapon*);
cTequilaEffect* advancedWeaponTypeGetOverheatEffect(cAdvancedWeaponBase*);     // mOverheatEffect
cSoundBase* advancedWeaponTypeGetOverheatSound(cAdvancedWeaponBase*);         // mpOverheatSound
int advancedWeaponIsTriggerHeld(cAdvancedWeapon*);
}

class cAdvancedWeapon : public cWeapon, public cAdvancedWeaponStateCallback {
public:
    cAdvancedWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cAdvancedWeapon();
    virtual void update(int);                                     // the update; calls cWeapon::update and onState
    virtual void* getLaunchSound();                                       // one of three sounds by the power bar
    virtual void* getDistantLaunchSound();                                       // the same with the second set of three
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void stopFiringEffects();
    virtual bool isAdvancedWeapon();                                        // returns 1
    virtual bool wantsToFire(sWeaponPlayer*);                          // starts or stops (the player's input), returns mbFireReady
    virtual void interruptFiring();                                        // stops the weapon (mbShotSpent)
    virtual void startCharge();                                        // from the idle state (3) to state 0
    virtual bool usesPowerBar();                                        // returns 0
    virtual void onState(int, f32, f32) = 0;                    // also the callback of cAdvancedWeaponStateCallback

  cAdvancedWeaponBase* mpAdvancedType;            // the constructor's type again (0 when none); the base holds it as sWeaponBase
  cEffectHandle mPermanentEffect;
  f32 mTime;                                      // 0 at the constructor; adds the frame time
  s32 mState;                                     // 3 at the constructor
  f32 mPhaseLevel;
  bool mbFireReady;                                   // returned by wantsToFire as it is
    u8 mbShotSpent;
    u8 mbTriggerHeld;
    u8 pad_1CF;
  cAdvancedWeaponPowerBar* mpPowerBar;                       // made in the constructor when there is a type
  u8 mOverheated;                                 // sets it when the bar reaches its limit, with the type's overheat effect and sound
  u8 pad_1D5[3];
  f32 mDamageScale;                                    // 1.0 at the constructor
  f32 mChargeScale;                                    // 1.0 at the constructor
};

extern "C" {
f32 advancedWeaponGetPowerPercent(cAdvancedWeapon* self);
f32 advancedWeaponGetPowerValue(cAdvancedWeapon* self);
cAttackSustainReleaseEnvelope* advancedWeaponTypeGetAttackSustainReleaseEnvelope(cAdvancedWeaponBase* type);
cPhase* advancedWeaponGetCurrentPhase(cAdvancedWeapon* self);
cPhase* advancedWeaponGetPhase(cAdvancedWeapon* self, u32 state);
cTequilaEffect* advancedWeaponTypeGetPermanentEffect(cAdvancedWeaponBase* type);  // mPermanentEffect (+0x144)
f32 advancedWeaponGetDamageScale(cAdvancedWeapon* self);
f32 advancedWeaponGetPowerLimit(cAdvancedWeapon* self);
f32 advancedWeaponGetChargeScale(cAdvancedWeapon* self);
int stateIncrement(s32* value, int);
void advancedWeaponSetTriggerHeld(cAdvancedWeapon* self, bool on);
void advancedWeaponUpdatePowerBar(cAdvancedWeapon* self, f32 frameTime);
}

#endif
