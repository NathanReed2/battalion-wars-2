// The second base of cAdvancedWeapon: one virtual, the callback
// that cAdvancedWeapon's update makes with its state, time and a float from cPhase::getLevel.
#ifndef GAME_CADVANCEDWEAPONSTATECALLBACK_H
#define GAME_CADVANCEDWEAPONSTATECALLBACK_H

#include "game/gtypes.h"

class cAdvancedWeaponStateCallback {
public:
    virtual void onState(int, f32, f32) = 0;
};

#endif
