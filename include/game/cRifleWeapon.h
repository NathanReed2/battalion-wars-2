// An advanced weapon like cBazookaWeapon; it overrides the forward fire (fireShot), the idle-state test (startCharge)
// and the state callback.
#ifndef GAME_CRIFLEWEAPON_H
#define GAME_CRIFLEWEAPON_H

#include "game/cAdvancedWeapon.h"

class cRifleWeapon : public cAdvancedWeapon {
public:
    cRifleWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cRifleWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void startCharge();
    virtual void onState(int, f32, f32);
};

#endif
