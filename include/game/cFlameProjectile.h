// The projectile of a flamethrower bullet: projectileCreate builds it instead of a cProjectile exactly when the
// bullet's flags have BULLETFLAG_FLAMETHROWER, from the pool gFlameProjectilePoolList. The constructor
// runs cProjectile's with the ids it was given, then sets up the members below.
#ifndef GAME_CFLAMEPROJECTILE_H
#define GAME_CFLAMEPROJECTILE_H

#include "game/cProjectile.h"

class cFlameProjectile : public cProjectile {
public:
    cFlameProjectile(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId target, cObjectId owner, u32 flags, cWeapon* weapon);

    virtual ~cFlameProjectile();
    virtual void acceptVisitor(cPoolVisitor* visitor);          // (cFixedPoolLists)
    virtual int onUpdate();                               // a tail call of cProjectile's
    virtual f32 getRangeFraction();                              // returns the constant 0.5
    virtual void scanObjects(void* state);                  // mProbePosition = position with w from mJetStartScale..mJetEndScale by the life fraction, then worldQuerySphere with flameQueryCallback
    virtual void onTerrainHit(int water, cGroundProbe probe, sWaterHit hit, sSegment segment);

  sVector4 mQuerySphere;                       // the world object's position, w overwritten (passed to worldQuerySphere)
  cObjectId mHitObjects[8];                   // all gNoObject
  u32 mHitObjectCount;
  u8 pad_1CC[0x4];
};

#endif
