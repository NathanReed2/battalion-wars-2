// An advanced weapon: while its
// power bar fills, the scatter angle grows; at the bar's limit it overheats.
#ifndef GAME_CCHAINGUNWEAPON_H
#define GAME_CCHAINGUNWEAPON_H

#include "game/cAdvancedWeapon.h"

class cChaingunWeapon : public cAdvancedWeapon {
public:
    cChaingunWeapon(cAdvancedWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);
    virtual ~cChaingunWeapon();
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);
    virtual void onState(int, f32, f32);

  u8 pad_1E0[8];                                  // nothing in this class touches them
};

#endif
