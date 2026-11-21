// The damage interface that an attacker's
// cObject::getDamageSource returns; it is asked how much damage the attacker does to a target. A base of
// cExplosion and cProjectile.
#ifndef GAME_SDAMAGESOURCE_H
#define GAME_SDAMAGESOURCE_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/cObjectId.h"

extern s32 gNoObject[2];

class sDamageSource {
public:
    sDamageSource() {                               // the vptr, then gNoObject
        mSourceId.mValue = gNoObject[0];
    }
    // empty. cExplosion's serves this virtual and cObject::getDamageSource.
    virtual sDamageSource* getDamageSource() {
        return this;
    }
    virtual u32 hasDamageType(int what) = 0;        // cExplosion's: 1 when `what` is one of the definition's 4 damage types with a nonzero amount
    // damage per factor table: the target's damage types and factors (10 each) and its default factor
    virtual f32 getDamageFactor(int unused, const u32* damageTypes, const f32* damageFactors, int count, f32 defaultFactor) = 0;
    virtual void getPosition(sVector4* out) = 0;    // cExplosion's: copies mPosition to *out

  cObjectId mSourceId;                      // the constructors' id argument
};

#endif
