// A live projectile made from an sProjectileBase: projectileCreate takes it from the pool gProjectilePoolList
// (the subclass cFlameProjectile from gFlameProjectilePoolList). It is a pool item, a world object,
// a damage source and a velocity interface.
#ifndef GAME_CPROJECTILE_H
#define GAME_CPROJECTILE_H

#include "game/cClassDescriptor.h"
#include "game/cTypeList.h"
#include "game/cIncidental.h"
#include "game/cVelocityInterface.h"
#include "game/sDamageSource.h"
#include "game/cObjectId.h"
#include "game/net/cEffectEmitter.h"
#include "game/sVector4.h"
#include "game/cProjectileSounds.h"
#include "game/cShotPower.h"
#include "game/cGroundProbe.h"
#include "game/sSegment.h"
#include "game/sWaterHit.h"

class cGroundProbe;
struct cObjectId;
class cWorldObject;
struct sProjectileScanResult;

struct sVector4;

class cMatrix4x4;
class cTequilaEffect;
class cWeapon;
class sProjectileBase;

class cProjectile : public cPoolItem, public sIncidentalPoolWord, public cWorldObject, public sDamageSource, public cVelocityInterface {
public:
    static cReflect* create(const cObjectCreateArgs* args);      // factory
    static cTypeList sBaseTypes;
    static cClassDescriptor sClass;

    // called by projectileCreate: the shot of `bullet`, placed by `matrix`, fired by `weapon`
    cProjectile(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId target, cObjectId owner, u32 flags, cWeapon* weapon);

    virtual ~cProjectile();
    virtual void acceptVisitor(cPoolVisitor* visitor);                   // hands the visitor the world object
    virtual bool isKindOf(const cClassDescriptor* descriptor) const;
    virtual void getPosition(sVector4* out);
    virtual f32 getDamageFactor(int unused, const u32* damageTypes, const f32* damageFactors, int count, f32 defaultFactor);   // mpBullet's factor (bulletDamageFactor), times mUnderwaterDamageFactor when mUnderwater, clamped
    virtual u32 hasDamageType(int what);                         // bulletHasDamageType on mpBullet
    virtual int onUpdate();
    virtual void draw();
    virtual f32 getRangeFraction();                                       // the range
    virtual void scanObjects(void* state);                           // a record with a pointer to two vectors
    virtual void detonate(int what, f32 value);
    virtual void detonateFull(int what);                              // detonate(what, 1.0f)
    virtual const sVector4* getVelocity();                       // mVelocity
    virtual u8 getLifeState();                                         // mFlags14C
    virtual sDamageSource* getDamageSource();                             // cObject::getDamageSource
    virtual void* getVelocityInterface();                                      // cObject::getVelocityInterface
    virtual void onTerrainHit(int water, cGroundProbe probe, sWaterHit hit, sSegment segment);  // the shot met the ground or the water (water: the water first)

  sProjectileBase* mpBullet;                        // the constructor's first argument
  u8 pad_9C[0x4];
    sVector4 mVelocity;                               // gOrigin at first
    f32 mSpinX;
    f32 mSpinY;
    f32 mSpinZ;
    u8 pad_BC[0x4];
    f32 mDragFactor;                                       // 1.0; mpBullet->mDrag when that is below 1, then gFallingBombDrag for a bomb dropped by an air vehicle or a player; 1 - mWaterDrag * gFrameTime for an underwater shot
    cTequilaEffect* mpTrailEffect;                           // the bullet's mTequilaEffect (SMOKETRAIL) or mTequilaWaterEffect (underwater)
    u8 mUnderwater;                                   // 1 when BULLETFLAG_UNDERWATER is set and the world object is under water; scales by mUnderwaterDamageFactor
    u8 pad_C9[0x7];
    sVector4 mStartPosition;                                  // the world object's position at construction
    sVector4 mPrevPosition;                                  // the same
    f32 mRangeLeft;                                       // the range left (getRangeFraction)
    f32 mThrustDelayLeft;                                       // the bullet's mThrustDelay
    cObjectId mTarget;                                // the constructor's target argument (projectileCreate's `target`)
    cWeapon* mpWeapon;                           // the constructor's last argument
  f32 mTurnTime;
  f32 mTurnRamp;                                     // mTurnTime over the bullet's mTimeToMaxTurnSpeed (1 after it): the turn rate's ramp
  f32 mLoseLockHeight;                                     // 0, or the target controller's value when the shot is aimed at an air vehicle
  u8 pad_10C[0x4];
  sVector4 mSHMOffset;                                // gOrigin
  sVector4 mSHMVelocity;                                // gOrigin, or random per axis for BULLETFLAG_DOSHM
  u8 mbHasTargetPoint;                                      // 1 unless BULLETFLAG_GUIDED is set
  u8 pad_131[0x7];
  sVector4 mTargetPoint;
  u32 mSpawnFrame;                                     // gGameFrame
  u8 mFlags14C;                                    // getLifeState returns it
  u8 pad_14D[0x3];
  f32 mLifeTimeLeft;                                     // the bullet's mMaxLifeTime
  u8 mbHitFriendlyCharacter;
  u8 pad_155[0x3];
  cEffectEmitter mEmitter;
  cProjectileSounds mSounds;                            // set from mpBullet's sound base
  u8 mbIncomingSent;
  u8 mbDodgeChanceRolled;
  u8 mbWarningShown;
  u8 mFlag18B;
  cShotPower mPower;                              // projectileSetPowerFromWeapon sets it from a weapon, projectileGetPower returns it
};

// cProjectile's free functions
extern "C" {
cProjectile* projectileCreate(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId* target, const cObjectId* owner, u32 flags, cWeapon* weapon);   // pool allocation plus the constructor
void projectileSetPowerFromWeapon(cProjectile* shot, cWeapon* weapon);          // sets mPower from the weapon
cShotPower* projectileGetPower(cProjectile* shot);                       // &shot->mPower
sVector4 vec3Divide(const sVector4& v, f32 divisor);
f32 projectileGetWarningFraction(cProjectile* self, f32 distance);
f32 projectileGetWarningInterval(cProjectile* self, f32 distance);
bool bulletFallsAtEndOfLife(sProjectileBase* bullet);
bool objectIdsDiffer(const cObjectId* a, const cObjectId* b);
int bulletHasDamageType(sProjectileBase* bullet, int type);
int projectileGetNoDamage(cProjectile* self);
int projectileIsTorpedo(cProjectile* self);
sProjectileBase* projectileGetBullet(cProjectile* self);
sVector4 vec3Lerp(const sVector4& from, const sVector4& to, f32 t);
sVector4* vec2Rotate(sVector4* v, f32 angle);
u32 objectIdGetValue(const cObjectId* id);
void projectileFollowRunningDepth(cProjectile* self);
void projectilePlayNoDamageRicochet(cProjectile* self);
void projectilePlayRicochet(cProjectile* self, bool cover);
void projectileSendDodge(cProjectile* self);
void projectileSendIncoming(cProjectile* self, cWorldObject* object);
void projectileSendRollDodge(cProjectile* self);
void projectileUpdateTrail(cProjectile* self);
s8 projectileMeetObject(cProjectile* self, sProjectileScanResult* scan, u8 kind);
s8 projectileMeetProbeHit(cProjectile* self, cGroundProbe* probe, int water);
}

#endif
