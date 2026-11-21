// An advanced weapon, derived from cAdvancedWeapon like
// cBazookaWeapon; it overrides the target forward (fireShot) and the state callback.
#ifndef GAME_CFLAMETHROWERWEAPON_H
#define GAME_CFLAMETHROWERWEAPON_H

#include "game/cAdvancedWeapon.h"

class cFlamethrowerWeapon : public cAdvancedWeapon {
public:
    cFlamethrowerWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cFlamethrowerWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void onState(int, f32, f32);
};

#endif
