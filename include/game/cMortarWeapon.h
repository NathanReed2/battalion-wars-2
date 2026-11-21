// An advanced weapon like cBazookaWeapon; it overrides the forward fire (fireShot), the idle-state test (startCharge),
// usesPowerBar and the state callback.
#ifndef GAME_CMORTARWEAPON_H
#define GAME_CMORTARWEAPON_H

#include "game/cAdvancedWeapon.h"

class cMortarWeapon : public cAdvancedWeapon {
public:
    cMortarWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cMortarWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void startCharge();
    virtual bool usesPowerBar();                                        // returns 1
    virtual void onState(int, f32, f32);
};

#endif
