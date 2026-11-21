// An advanced weapon like cBazookaWeapon; its power bar counts whole charges, and the
// weapon fires only while one is held.
#ifndef GAME_CMISSILEWEAPON_H
#define GAME_CMISSILEWEAPON_H

#include "game/cAdvancedWeapon.h"

class cMissileWeapon : public cAdvancedWeapon {
public:
    cMissileWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cMissileWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual bool hasCharge();                                        // the bar holds some power
    virtual void startCharge();
    virtual bool usesPowerBar();                                        // returns 1
    virtual void onState(int, f32, f32);

  u8 mCharges;                                     // whole charges of the bar (value + 0.1, at least 1)
  u8 mbFirePending;
  u8 mbVolleyFiring;
  u8 pad_1E3[5];
};

#endif
