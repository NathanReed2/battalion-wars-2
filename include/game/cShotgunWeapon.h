// An advanced weapon like cBazookaWeapon; the byte says the power bar has just run out (or filled)
// and the forward fire restarts the weapon.
#ifndef GAME_CSHOTGUNWEAPON_H
#define GAME_CSHOTGUNWEAPON_H

#include "game/cAdvancedWeapon.h"

class cShotgunWeapon : public cAdvancedWeapon {
public:
    cShotgunWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cShotgunWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void startCharge();
    virtual void onState(int, f32, f32);

  u8 pad_1E0;
  u8 mbFirePending;
  u8 pad_1E2[6];
};

#endif
