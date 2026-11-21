// The power bar of the advanced weapons (made by cAdvancedWeapon's constructor): a value between 0 and the
// weapon type's limit that fills and drains at the type's rates.
#ifndef GAME_CADVANCEDWEAPONPOWERBAR_H
#define GAME_CADVANCEDWEAPONPOWERBAR_H

#include "game/cEntity.h"

class cAdvancedWeaponBase;

// callees in cAdvancedWeapon: the weapon type's registered floats
extern "C" {
f32 advancedWeaponTypeGetPowerUpTime(cAdvancedWeaponBase*);      // the rate at which a unit of input fills the bar
f32 advancedWeaponTypeGetPowerDownTime(cAdvancedWeaponBase*);      // the rate at which a unit of input drains it
f32 advancedWeaponTypeGetPowerBarMax(cAdvancedWeaponBase*);      // the limit
}

class cAdvancedWeaponPowerBar : public cEntity {
public:
    cAdvancedWeaponPowerBar(cAdvancedWeaponBase* type);
    virtual ~cAdvancedWeaponPowerBar();
    f32 getLimit();                             // the type's limit
    f32 getValue();
    void fill(f32 amount);                      // adds amount scaled by the limit / fill rate, clamped to 0..limit
    void drain(f32 amount);                     // subtracts amount scaled by the limit / drain rate (0 when it cannot drain), clamped

  f32 mValue;
  cAdvancedWeaponBase* mpType;
};

#endif
