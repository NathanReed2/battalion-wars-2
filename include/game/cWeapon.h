// A weapon instance (no base class). The derived weapons are the "advanced" ones.
#ifndef GAME_CWEAPON_H
#define GAME_CWEAPON_H

#include "game/sWeaponBase.h"
#include "game/sVector4.h"
#include "game/cEffectHandle.h"
#include "game/cObjectId.h"
#include "game/cObjectIdRef.h"
#include "game/sVector3.h"
#include "game/cMatrix4x4.h"
#include "game/sPointLight.h"

class cProjectile;
class cSurfaceVehicle;
class sProjectileBase;
struct sSegment;
struct sVector2;

class sWeaponBase;

class cWorldObject;

class cAnimatedModel;
class cClassDescriptor;
struct cObjectId;

struct sMatrix;
struct sVector4;

struct sQuaternion;

class cReflect;
class cCharacter;
class cUnit;
class cWeapon;
struct sTreeNode;
struct cModelNode;

// The player of the weapon's owner: only what the weapons read
struct sWeaponPlayer {
  u8 pad_0000[0xF76];
  u8 mFireItemState;                        // bit 0 is tested
  u8 pad_0F77[0x172F - 0xF77];
  u8 mbFireItemDisabled;
  u8 pad_1730[0x17B8 - 0x1730];
  sVector4 mAimPosition;                 // cPlayerController has it at the same place
  u8 pad_17C8[0x188C - 0x17C8];
  void* mpUnit;                      // the unit the player commands
};

// Plays the sounds of a weapon (its set, a cWeaponSoundBase) and keeps the voice handles
class cWeaponSoundBase;
struct sWeaponSoundPlayer {
    sWeaponSoundPlayer(cWeaponSoundBase* set);
    ~sWeaponSoundPlayer();
    void release();                                                                 // releases the voices
    void startReloadTimer();
    void playReload(const sVector4* position, int flag);
    void playEndFire(const sVector4* position, int flag);
    void fire(cWeapon* weapon, const sVector4* position, int flag);
    void checkLoop();
    void startDraw(const sVector4* position, int flag);                             // starts the draw sound
    void stopDraw();
    void startBarrel(const sVector4* position, int flag);
    void stopBarrel();
    void raiseBarrelVolume();
    void update(const sVector4* position, int flag);

  cWeaponSoundBase* mpSet;
  u32 mHandle[2];                      // the voices of the shots
  u32 mDrawHandle;
  u32 mBarrelHandle;
  u32 mIndex;                          // which voice the next shot of fire type 1 uses
  f32 mReloadTime;                     // the game time the reload sound plays
  f32 mNextDistantCheck;
  u32 mFlags;                          // 1 reload pending, 2 shot sounding, 4 stop pending, 8 distant
  f32 mPitch;
  f32 mBarrelVolume;
};

// The reload / draw ramp of the weapon: raises it while the weapon is used and lowers it after
struct sWeaponRamp {
    sWeaponRamp() : mValue(0.0f), mPrevious(0.0f), mStamp(0) {}
  f32 mValue;                           // kept within 0 .. 1
  f32 mPrevious;                        // mValue before the update
  u32 mStamp;                           // the game time (gGameFrame) of the last raise
};

extern "C" sWeaponPlayer* unitGetPlayer(cUnit* unit);    // cUnit::mpPlayer

class cWeapon {
public:
  sWeaponBase* mpType;                // constructor argument 1
  u8 mbAiming;                          // 0 after construction
  u8 mbMuzzleShotClear;
  u8 mbShotClear;
  u8 pad_007;
  f32 mMuzzleShotClearUntil;
  f32 mShotClearUntil;
  u32 mpMuzzleShotTarget;
  u32 mpShotClearTarget;
  s8 mMuzzleIndex;                          // -1 after construction
  u8 pad_019[3];
  f32 mLastShotTime;
  f32 mStampFadeTime;                         // kWeaponStampFadeTime
  f32 mLastStamp;
  u32 mbHighLob;                         // the high lob setting
  cUnit* mpOwner;                     // constructor argument 2
  cModelNode* mpTurretNode;           // the turret node, when the type's Flags has 8; weaponTurnTowardPoint turns it by TurretSlewRate (turnYawToward)
  cModelNode* mpTurretParent;         // its parent: the direction to the target is put in its rows
  cModelNode* mpBarrelNode;           // the barrel node; weaponTurnTowardPoint turns it by BarrelSlewRate (turnPitchToward)
  cModelNode* mpBarrelParent;
  cModelNode* mpNode;                 // weaponSelectFirstChildNode / weaponSelectNextSiblingNode walk it over the barrel's children (muzzles)
  cModelNode* mpMuzzleNode;                 // its position places the weapon's effect (weaponMoveMuzzleEffect)
  cMatrix4x4 mMatrix;                 // the identity after construction; the shots start at it
  cCharacter* mpStampCharacter;                // the character weaponUpdateCharacterStampFade last measured
  s16 mAmmoLeft;                         // the type's ammo at construction
  s16 mClipSize;                         // the type's clip size
  s16 mAmmoInClip;                         // the type's clip size at construction
  u8 pad_092[2];
  f32 mShotCooldown;
  f32 mReloadTimer;
  f32 mReloadDelay;                         // at least 1, from the shots left and the time between bullets
  f32 mScatterTime;
  u32 mLastShotId;                         // gNoObject[0] at the constructor
  u32 mFlags;                         // 0x1000 = no shot made, 0x2000/0x4000 = aim kept
  u8 pad_0AC[4];
  sVector4 mIdleAimPoint;                    // gOrigin after construction
  f32 mIdleAimTime;
  u8 mbFiringBlocked;
  u8 pad_0C5[3];
  sWeaponRamp mRamp;
  cEffectHandle mEffectHandle;        // the weapon's effect
  u8 pad_0DC[4];
  sPointLight mLight;                 // the muzzle light: the type's mEffectLightRadius and mEffectLightColour
  u32 mLightFramesLeft;
  sVector3 mRecoilOffset;                   // zero
  f32 mRecoilTime;
  f32 mRecoilAngle;
  f32 mRecoilSpeed;
  f32 mBarrelAimAngle;
  f32 mTurretAimAngle;
  sWeaponSoundPlayer* mpSoundPlayer;
  sVector4 mLaunchVec;                // the type's LaunchVec
  f32 mMaxRange;                      // the type's MaxRange
  f32 mScatterScale;                  // 1.0 after construction; scales the scatter
  f32 mScatterAngle;                  // the type's ScatterAngle
  f32 mIdleBarrelAngle;
  f32 mIdleTurretAngle;
  f32 mTimeToMaxScatterAngle;         // the type's TimeToMaxScatterAngle
  u32 mKeptTargetId;                        // gNoObject after construction
  f32 mKeptAimTime;
  sVector4 mKeptAim;                   // the aim kept while mFlags has 0x2000 and 0x4000
  u8 mSeatIndex;
  u8 pad_1A9[3];

    sVector4* getPosition() { return (sVector4*)mMatrix.m[3]; }   // the matrix's translation row

    cWeapon(sWeaponBase*, cReflect*, sTreeNode*, sTreeNode*);   // (type, owner, node, parent)
    virtual ~cWeapon();
    virtual void update(int);
    virtual void* getLaunchSound();                                       // the set's first sound
    virtual void* getDistantLaunchSound();                                       // the set's second sound
    virtual cObjectIdRef fireShot(cObjectIdRef, const sVector3*);   // returns an object id, gNoObject when nothing was made
    virtual void fireAtTarget(cObjectId target);
    virtual void stopFiringEffects();
    virtual bool isAdvancedWeapon();                                        // returns 0
    virtual bool wantsToFire(sWeaponPlayer*);                          // (the player, or 0)
    virtual bool isReloading();                                        // mFlags bit 0x40
    virtual void interruptFiring();
    virtual bool hasCharge();                                        // returns 0
};

extern "C" {
void weaponGetTurretAndBarrelRotations(cWeapon* self, sQuaternion* turret, sQuaternion* barrel);
void weaponSetTurretAndBarrelRotations(cWeapon* self, const sQuaternion* turret, const sQuaternion* barrel);
bool weaponTurnTowardPoint(cWeapon* self, const sVector4* direction);
f32 gameGetFrameTime();  // gFrameTime
sMatrix* objectGetMatrix(void* object);  // the object's matrix
sVector4 vec4ScaleInto(const sVector4& v, f32 scale);
void matrixInverseTransformDirection(const sVector4* v, const sMatrix* matrix, sVector4* out);
void matrixRotateX(sMatrix* matrix, f32 angle);
void matrixRotateY(sMatrix* matrix, f32 angle);
void vec4CopyByFloats(sVector4* out, const sVector4* in);
f32 vec3Length(const sVector4* v);
sVector4 vec4Make(f32 x, f32 y, f32 z, f32 w);
cReflect* objectFindById(const cObjectId* id);
const cClassDescriptor* characterGetClassDescriptor();  // &cCharacter::sClass
const cClassDescriptor* surfaceVehicleGetClassDescriptor();  // &cSurfaceVehicle::sClass
f32 mathAtan2Float(f32 y, f32 x);
f32 mathClamp(f32 x, f32 low, f32 high);
f32 mathCosFloat(f32 angle);
f32 mathMin(f32 a, f32 b);
f32 mathSinFloat(f32 angle);
sVector4* modelGetBoundingSphere(cAnimatedModel* model);
void vec4ScaleInPlace(sVector4* v, f32 scale);
bool weaponCanReachTarget(cWeapon* self, cWorldObject* target);
bool weaponIsBulletBallistic(cWeapon* self);
bool weaponIsSecondResultFresh(cWeapon* self, cWorldObject* target);
cWeapon* weaponCreateFromType(sWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent);
f32 weaponUpdateCharacterStampFade(cWeapon* self, cCharacter* character);
int weaponCanHitTarget(cWeapon* self, cWorldObject* target, const sMatrix* muzzle, int useMuzzle);  // cWeapon
int weaponGetEffectivenessAgainstKind(cWeapon* self, u8 kind);
void weaponMoveMuzzleEffect(cWeapon* self);  // cWeapon
void weaponResetToTypeDefaults(cWeapon* self, sTreeNode* node, sTreeNode* parent);
void weaponStoreSecondResult(cWeapon* self, int flag, cWorldObject* target);
void matrixTransformDirection(const sVector4* v, const sMatrix* matrix, sVector4* out);
cProjectile* weaponCreateProjectile(cWeapon* self, sProjectileBase* bullet, cObjectId* target, f32 scatterX, f32 scatterY);
bool weaponCalcLobAngle(cWeapon* self, const sVector4* from, const sVector4* to, f32* speed, f32* angle, f32 range, u32 high);
bool weaponTurnTurretAndBarrelToAngles(cWeapon* self, f32 barrelAngle, f32 turretAngle);
const cClassDescriptor* airVehicleGetClassDescriptor();
f32 vector2Length(const sVector2* v);
f32 weaponCalcRangeBonusFactor(cWeapon* self, f32 range);  // cWeapon
int modelGetFlags(cAnimatedModel* model);
int weaponIsLobPathClear(cWeapon* self, cWorldObject* target, sSegment* origin, int high, f32* angle);
int weaponSetOwnerControllerInput(cWeapon* self, u8 flag, f32 value);
sVector4* playerGetAimPoint(sWeaponPlayer* player);  // player +0x17B8
sVector4* vectorRotateX(sVector4* v, f32 angle);
sVector4* vectorRotateY(sVector4* v, f32 angle);
sWeaponBase* weaponGetType(cWeapon* self);
u32 characterIsModelPlaced(cCharacter* character);  // mCharacterFlags bit 31
u32 weaponIsHighLob(cWeapon* self);
void projectileSetTargetPoint(cProjectile* shot, const sVector4* value);  // shot +0x138 = value
void projectileSetVelocity(cProjectile* shot, const sVector4* velocity);
void surfaceVehicleSetBarrelAimAngle(cSurfaceVehicle* vehicle, f32 value);  // mBarrelAimAngle = value
void vector2Set(sVector2* out, f32 x, f32 y);  // out = (x, y)
void weaponAdvanceMuzzleNode(cWeapon* self);
void weaponCalcLaunchVecForRange(sVector4* out, f32 range);
void weaponFindTurretAndBarrelNodes(cWeapon* self, sTreeNode* node, sTreeNode* parent);
void weaponPickRandomBarrelTurretAngles(cWeapon* self);
void weaponReleaseSoundPlayer(cWeapon* self);
void weaponReloadClip(cWeapon* self);
void weaponSelectFirstChildNode(cWeapon* self);
void weaponSelectNextSiblingNode(cWeapon* self);
f32 weaponRampUpdate(sWeaponRamp* ramp, bool raise, f32 rise, f32 fall, u32 hold);
bool weaponIsSegmentUnobstructed(cWeapon* self, cWorldObject* ignore, const sSegment* __restrict segment);
cProjectile* weaponCreateScatteredShot(cWeapon* self, cObjectId* __restrict target);  // makes a scattered shot
int weaponIsShotPathClear(cWeapon* self, cWorldObject* target, sSegment* segment);
}

#endif
