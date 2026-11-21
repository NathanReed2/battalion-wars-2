// An advanced weapon: while its
// power bar fills, the launch vector and the range grow with the bar's value.
#ifndef GAME_CBAZOOKAWEAPON_H
#define GAME_CBAZOOKAWEAPON_H

#include "game/cAdvancedWeapon.h"

class cBazookaWeapon : public cAdvancedWeapon {
public:
    cBazookaWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cBazookaWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void startCharge();
    virtual bool usesPowerBar();                                        // returns 1
    virtual void onState(int, f32, f32);
};

#endif
