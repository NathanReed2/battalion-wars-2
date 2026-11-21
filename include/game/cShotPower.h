// Three floats that start as 1.0.
#ifndef GAME_CSHOTPOWER_H
#define GAME_CSHOTPOWER_H

#include "game/gtypes.h"

class cShotPower {
public:
    cShotPower();         // all three floats = 1.0

  f32 mChargeScale;    // set from the weapon by projectileSetPowerFromWeapon
  f32 mDamageFactor;    // projectileSetPowerFromWeapon: advancedWeaponGetDamageScale
  f32 mPowerLimit;    // projectileSetPowerFromWeapon: advancedWeaponGetPowerLimit
};

#endif
