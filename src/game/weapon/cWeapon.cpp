// sWeaponBase, the reflected type of a weapon, and cWeapon, the weapon instance made from it (firing, ammo,
// muzzle light, sound player).
#include "game/sWeaponBase.h"
#include "game/cWeapon.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cPropertyGroup.h"
#include "game/cMemTag.h"
#include "game/cMatrix4x4.h"
#include "game/cGroundProbe.h"
#include "game/cProjectile.h"
#include "game/sProjectileBase.h"
#include "game/cWaterVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cWorld.h"
#include "game/cUnit.h"
#include "game/cVelocityInterface.h"
#include "game/sPointLight.h"
#include "game/cAnimatedModel.h"
#include "game/physics_calls.h"
#include "game/net/cGame.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/sTreeNode.h"
#include "game/net/sProbe.h"
#include "game/cCharacter.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAdvancedWeapon.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cUnitNetSender.h"
#include "game/cUnitMovementCommand.h"
#include "game/cEffectManager.h"
#include "game/cSceneRenderer.h"
#include "game/frame_time.h"
#include "game/aim_math.h"
#include "game/sQuaternion.h"
#include "game/sVector2.h"
#include "game/atan2_call.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/findObject.h"
#include "game/cCheatCodeReader.h"
#include "game/cJoint.h"
#include "game/cImpactTableBase.h"
#include "game/sExplodeBase.h"
#include "game/cReflectionManager.h"
#include "game/cTimedUnitList.h"
#include "game/cWorldObject.h"
#include "game/cWaterVehicle.h"
#include "game/net/cOrder.h"
#include "game/net/cPlayerController.h"
#include "game/net/cOrderUnit.h"
#include <stdio.h>
#include "game/cCapturePoint.h"
#include "game/msl_math_calls.h"
#include "game/sSegment.h"
#include "game/cVelocityInterface.h"
#include "game/cWeaponSoundBase.h"
#include "game/cAdvancedWeaponBase.h"
#include "game/cBazookaWeapon.h"
#include "game/cChaingunWeapon.h"
#include "game/cFlamethrowerWeapon.h"
#include "game/cMissileWeapon.h"
#include "game/cMortarWeapon.h"
#include "game/cRifleWeapon.h"
#include "game/cShotgunWeapon.h"
#include "game/ground_height_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "game/cFWAnimJoint.h"
#include "game/fxMath.h"
#include "game/cWorldQuadtree.h"
#include "game/cCutsceneSkip.h"
#include "game/cCubicCurve.h"

extern "C" {

// defined by the later parts of this unit
void weaponAimMatrixAtTarget(cWeapon* self, const sVector4* direction, cObjectId* target);
bool weaponLeadTargetAimPoint(cWeapon* self, cWorldObject* target, sVector4* aimPoint, int flag);
bool controllerIsFiring(sWeaponPlayer* player);                    // of another unit: returns it
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*), out of line
void objectGetId(cObjectId* out, const cUnit* owner);

// of other units
f32 gameGetTime();
int unitActionHasFlags(cOrderUnit* unit, int flag);
int unitIsWithinPersonalSpace(cOrderUnit* unit, cUnit* other);
cPlayerController* unitFindLocalPlayer(cOrderUnit* unit);
int unitIsInHighCover(cOrderUnit* unit);
void* unitGetMovement(cOrderUnit* unit);
u32 unitGetAllegianceKinds(cOrderUnit* unit, int flag);
int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);
int worldQueryKeepNearestByEntryDistance(void* entry, void* query, f32 distance);    // the query callback of cWorldObject
double atan(double x);
}

extern sPlayerManager* gPlayerControllers;
extern const sVector3 kVec3Zero;
extern sVector4 gZeroVector4;
extern u8 kColourByteYellow[4];                                  // the default muzzle light colour (engineConstants)
extern cMemTag gLevelTag;
extern u32 gGameFrame;                                    // the game time counter
extern f32 gFrameRate;                                    // 60: ticks per second
static inline f32 ticksPerSecond() { return gFrameRate; }
extern const sQuaternion kQuaternionIdentity;
extern f32 gGameTime;                                    // the game time (seconds)
extern f32 gGravity;                                    // the gravity constant of the lob formulas

extern const f32 kLowestScore = -3.402823466e+38f;
extern const f32 kHighestScore = 3.402823466e+38f;
extern const f32 kBallisticGravityScale = 1.0f;

f32 kWeaponStampFadeTime = 2.0f;                                    // +0x20 of a new weapon
u32 kStampFadeLossDivisor = 6;                                       // the fade time lost per new stamp is kWeaponStampFadeTime / this
f32 kStampFadeRecoverySeconds = 15.0f;                                   // the fade's rise per second is kWeaponStampFadeTime / this
f32 kMuzzleShotClearDelay = 0.25f;
f32 kLockedShotAimLowering = -2.0f;                                   // lowers the kept aim of a locked-on shot
f32 kLockedShotOwnerVelocityShare = 2.25f;                                   // the share of the owner's velocity a locked-on shot gets
f32 kOwnerLeadVelocityShare = 0.175f;
f32 kFallingShotRiseReach = 0.1f;

f32 kStampFadeTimeMin;                                           // the least fade time
f32 kStampFadeTimeLossPerStamp = kWeaponStampFadeTime / kStampFadeLossDivisor;             // the fade time lost per new stamp

const int sEffectivenessBaseScore[5] = {1, 20, 50, 70, 100};

REFLECT_SUPER_RESOLVE(sWeaponBase)

REFLECT_REGISTER_PROPERTY(sWeaponBase)

REFLECT_SUPER_PROPERTIES(sWeaponBase)

REFLECT_SAVE(sWeaponBase)

REFLECT_CREATE(sWeaponBase)

REFLECT_ISKINDOF(sWeaponBase, cBase)

// sWeaponBase:
REFLECT_RESOLVE(sWeaponBase, cBase)

REFLECT_GET_CLASS(sWeaponBase)

REFLECT_PROPERTIES(sWeaponBase, cBase)

static inline f32 minDifference(f32 x, f32 hi) {
    return (hi - x) >= 0.0f ? x : hi;
}

static inline f32 maxDifference(f32 x, f32 lo) {
    return (x - lo) >= 0.0f ? x : lo;
}

// the ramp's value
static inline f32 valueOf(const sWeaponRamp* ramp) {
    return ramp->mValue;
}

f32 weaponRampUpdate(sWeaponRamp* ramp, bool raise, f32 rise, f32 fall, u32 hold) {
    if (raise) {
        ramp->mValue += rise;
        ramp->mStamp = gGameFrame;
    } else {
        if (!ramp->mValue) {
            return valueOf(ramp);
        }
        if (gGameFrame - ramp->mStamp < hold) {
            return valueOf(ramp);
        }
        ramp->mValue -= fall;
    }
    ramp->mValue = clampByOd(ramp->mValue, 0.0f, 1.0f);
    return ramp->mValue;
}

// the ramp's last value kept, then the ramp stepped
static inline void weaponRampStep(sWeaponRamp* ramp, bool raise, f32 rise, f32 fall, u32 hold) {
    ramp->mPrevious = ramp->mValue;
    weaponRampUpdate(ramp, raise, rise, fall, hold);
}

void sWeaponBase::onPropertyChanged(const cFxString&, int) {
}

static inline f32 clampByOdInPlace(f32 x, f32 lo, f32 hi) { f32 d = hi - x; if (d < 0.0f) { x = hi; } d = x - lo; if (d < 0.0f) { x = lo; } return x; }
// fixes up the loaded values: times to rates, angle limits, flags from the bullet
void sWeaponBase::onLevelLoaded() {
    PreferredTargetType &= 0x3C0;
    Flags |= 0x40;
    if (mAttack) {
        mAttack = 1.0f / (mAttack * ticksPerSecond());
    } else {
        mAttack = 1.0f;
    }
    if (mDecay) {
        mDecay = 1.0f / (mDecay * ticksPerSecond());
    } else {
        mDecay = 1.0f;
    }
    mSustain = (u32)((f32)mSustain * ticksPerSecond() / 60.0f);
    if (BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
        weaponCalcLaunchVecForRange(&LaunchVec, MaxRange);
    }
    if ((Flags & 1) && BulletType->mModel == 0) {
        Flags &= ~1;
    }
    if (bulletHasDamageType(BulletType, 8)) {
        Flags |= 0x400;
    } else {
        Flags &= ~0x400;
    }
    if (bulletHasDamageType(BulletType, 9)) {
        Flags |= 0x800;
    } else {
        Flags &= ~0x800;
    }
    if ((BulletType->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) && (Flags & 0x80)) {
        Flags &= ~0x80;
    }
    f32 slewRate = BarrelSlewRate;
    f32 minAngle;
    f32 over;
    f32 maxAngle;
    f32 under;
    over = 6.2831855f - slewRate;
    if (over < 0.0f) { slewRate = 6.2831855f; }
    under = slewRate - 0.7853982f;
    if (under < 0.0f) { slewRate = 0.7853982f; }
    BarrelSlewRate = slewRate;
    minAngle = MinBarrelAngle;
    f32 aboveFloor = minAngle - -1.553343f;
    minAngle = aboveFloor >= 0.0f ? minAngle : -1.553343f;
    MinBarrelAngle = minAngle;
    maxAngle = MaxBarrelAngle;
    f32 headroom = 1.553343f - maxAngle;
    maxAngle = headroom >= 0.0f ? maxAngle : 1.553343f;
    MaxBarrelAngle = maxAngle;
    if (mEffectLightDuration != 0 && mEffectLightRadius > 0.0f && mEffectLightRadius == 20.0f) {
        mEffectLightDuration = 5;
        mEffectLightRadius = 2.75f;
    }
    if (BulletType && (BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY)
        && MinBarrelAngle > -0.7853982f) {
        MinBarrelAngle = -0.7853982f;
    }
    if (!(Flags & 8) && MaxRange < 100.0f) {
        if (MinFireAngle <= 0.3174754f) {
            MinFireAngle = 0.3174754f;
        } else {
            MinFireAngle *= 1.5f;
        }
    }
}

enum { kAgainstCount = 28 };            // AgainstStratofortress .. AgainstTroopInCapturePoint (0x80 .. 0xEC)
sWeaponBase::sWeaponBase() {
    LaunchVec = gOrigin;
    TimeBetweenBullets = 0.25f;
    ReloadTime = 1.0f;
    ScatterAngle = 0.0f;
    TimeToMaxScatterAngle = 1.0f;
    MinFireAngle = 1.0f;
    MinTurretAngle = -180.0f;
    MaxTurretAngle = 180.0f;
    MinBarrelAngle = -45.0f;
    MaxBarrelAngle = 85.0f;
    TurretSlewRate = 90.0f;
    BarrelSlewRate = 30.0f;
    MinRange = 0.0f;
    MaxRange = 500.0f;
    OptimumRange = 100.0f;
    OptimumRangeSpread = 5.0f;
    OptimumRangeBonus = 0.0f;
    mMinReticuleRangeHint = -1.0f;
    mMaxReticuleRangeHint = -1.0f;
    mRumbleMin = 75;
    mRumbleMax = 50;
    mRumbleTime = 0.1f;
    PreferredTargetType = 0;
    TargettingRangePenalty = 0.0f;
    mTotalAmmo = 10000;
    MaxAmmoInClip = 10;
    Flags = 0x40;
    mEffectLightRadius = 2.75f;
    mEffectLightColour.r = kColourByteYellow[0];
    mEffectLightColour.g = kColourByteYellow[1];
    mEffectLightColour.b = kColourByteYellow[2];
    mEffectLightColour.a = kColourByteYellow[3];
    mEffectLightDuration = 5;
    BulletType = 0;
    mTequilaEffect = 0;
    mAttack = 0.0f;
    mDecay = 0.0f;
    mSustain = 0;
    mPreferentialBias = 0.0f;
    mpSoundBase = 0;
    mFreeAttackFlags = 0xFF;
    mUsesAlternatePowerBar = 0;
    // every Against* effectiveness starts as 2: one loop over the 28 values
    for (int i = 0; i < kAgainstCount; i++) {
        (&AgainstStratofortress)[i] = 2;
    }
}

void vec4CopyByFloats(sVector4* out, const sVector4* in) {
    *out = *in;
}

sWeaponBase::~sWeaponBase() {
}

int sWeaponBase::getPool() {
    return 0;
}

void sWeaponBase::endCreate() {
}

int sWeaponBase::getAdvancedWeaponType() {
    return 0;
}

// returns 0 with mFlags 0x1000 set when no shot is made
extern "C" cProjectile* weaponFireBullet(cWeapon* self, sProjectileBase* bullet, cObjectId* target) {
    if (self->mAmmoInClip > 0) {
        const sVector4* position = self->getPosition();
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, position);
        probe.trace(0);
        f32 hitY = probe.mHit.mPosition.y;
        sWaterHit ground;
        psCopyVec4Pairs(ground.mPosition, position);
        getGroundHeight(&ground);
        f32 groundY = ground.mPosition.y;
        if (position->y > hitY || hitY <= gWorldInstance->mSeabedHeight) {
            bool blocked;
            if (self->mpOwner->isKindOf(&cWaterVehicle::sClass) && ((cWaterVehicle*)self->mpOwner)->mSubmerged > 0.9f) {
                blocked = true;
            } else {
                blocked = position->y < groundY;
            }
            if (blocked && !(bullet->mObjFlags & sProjectileBase::BULLETFLAG_UNDERWATER)) {
                self->mFlags |= 0x1000;
                return 0;
            }
            if (hitY == -1.0f && position->y < 0.0f) {
                self->mFlags |= 0x1000;
                return 0;
            }
        } else {
            self->mFlags |= 0x1000;
            return 0;
        }

        f32 scatterX;
        f32 scatterY;
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)self->mpOwner) && (self->mpType->Flags & 0x20000)) {
            scatterX = 0.0f;
            scatterY = 0.0f;
        } else {
            f32 scale = 1.0f;
            if (self->mTimeToMaxScatterAngle) {
                scale = self->mScatterTime / self->mTimeToMaxScatterAngle;
            }
            scatterX = randomFloatBelow(scale) - 0.5f * scale;
            scatterY = randomFloatBelow(scale) - 0.5f * scale;
        }
        cObjectId targetCopy = *target;
        cProjectile* shot = weaponCreateProjectile(self, bullet, &targetCopy, scatterX, scatterY);
        if (shot) {
            if (self->mpType->ReloadTime > 0.0f) {
                self->mAmmoInClip--;
            }
            if (!(self->mpType->Flags & 0x40)) {
                self->mAmmoLeft--;
            }
            f32 left = 3.0f * ((f32)self->mAmmoInClip * self->mpType->TimeBetweenBullets);
            f32 d = left - 1.0f;
            self->mReloadDelay = d >= 0.0f ? left : 1.0f;
            if (!(self->mpType->Flags & 0x2000) && gGame.mIsNetworkGame && !self->mpOwner->mRemote) {
                cReflect* found = findObject(*target);
                cUnit* unit = 0;
                if (found && found->isKindOf(&cUnit::sClass)) {
                    unit = static_cast<cUnit*>(found);
                }
                cNetProjectileShotMessage message;
                message.mObjectId = self->mpOwner->mObjectId;
                message.mTargetObjectId = unit ? unit->mObjectId : 0xFF;
                psCopyVec4(&message.mVelocityX, shot->getVelocity());
                message.mMuzzle = self->mpNode->mMuzzleIndex;
                message.mSeat = self->mSeatIndex;
                message.mbHasLaunchPosition = bulletFallsAtEndOfLife(self->mpType->BulletType);
                psCopyVec4(&message.mLaunchPosition, &shot->mPosition);
                const cShotPower* speed = projectileGetPower(shot);
                message.mDamageFactor = speed->mDamageFactor;
                message.mChargeScale = speed->mChargeScale;
                message.mPowerLimit = speed->mPowerLimit;
                if (self->mpOwner->mpNetSender) {
                    netQueueMessageIfNetworkGame(self->mpOwner->mpNetSender, &message);
                }
            }
        }
        if (!shot) {
            self->mFlags |= 0x1000;
        }
        return shot;
    }
    self->mFlags |= 0x1000;
    return 0;
}

// out = v scaled by s
static inline void scaleInto(sVector4* out, const sVector4* v, f32 s) {
    sVector4 scaled = vec4ScaleInto(*v, s);
    vec4Copy(out, &scaled);
}

// 50 units ahead of the matrix's position along its forward row
static inline void pointAhead(sVector4* out, const sMatrix* matrix) {
    sVector4 ahead = vec4ScaleInto(matrix->mRow[2], 50.0f);
    sVector4 ahead50 = vec3Add(matrix->mRow[3], ahead);
    vec4Copy(out, &ahead50);
}

// a ballistic bullet is lobbed by weaponCalcLobAngle
cProjectile* weaponCreateProjectile(cWeapon* self, sProjectileBase* bullet, cObjectId* target, f32 scatterX, f32 scatterY) {
    bool lockOn;
    f32 angleX;
    f32 angle;
    f32 speed;
    cObjectId targetCopy;
    cObjectId ownerId;
    objectGetId(&ownerId, self->mpOwner);
    cProjectile* shot = projectileCreate(bullet, &self->mMatrix, __ct__12cObjectIdRefFPCl(&targetCopy, (const s32*)target), &ownerId, 0, self);
    if (shot) {
        bool hasPlayer = unitGetPlayer(self->mpOwner) != 0;
        sVector4 dir;
        __ct__8sVector4Fv(&dir);
        bool airShot = lockOn = false;
        if (self->mpOwner->isKindOf(airVehicleGetClassDescriptor()) && bulletFallsAtEndOfLife(self->mpType->BulletType)) {
            airShot = true;
        }
        if (airShot && hasPlayer) {
            lockOn = true;
        }
        if ((self->mFlags & 0x2000) && !(self->mFlags & 0x4000)) {
            vec4Copy(&dir, &self->mKeptAim);
        } else {
            cReflect* targetObject = objectFindById(target);
            if (weaponGetType(self)->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
                angle = 0.7853982f;
                speed = vec3Length(&self->mLaunchVec);
                sVector4 aimPoint;
                __ct__8sVector4Fv(&aimPoint);
                sMatrix* matrix = objectGetMatrix(shot->getBody());
                if (targetObject) {
                    weaponLeadTargetAimPoint(self, static_cast<cWorldObject*>(targetObject), &aimPoint, 1);
                } else if (hasPlayer) {
                    vec4Copy(&aimPoint, playerGetAimPoint(unitGetPlayer(self->mpOwner)));
                } else {
                    pointAhead(&aimPoint, matrix);
                }
                sVector4 toAim = vec3Sub(aimPoint, matrix->mRow[3]);
                toAim.y = 0.0f;
                vec3Normalize(&toAim);
                sVector4 facing;
                vec4CopyByFloats(&facing, &matrix->mRow[2]);
                facing.y = 0.0f;
                vec3Normalize(&facing);
                if (vec3Dot(&facing, &toAim) > 0.99f) {
                    matrixBuildRightUpForward(&matrix->mRow[0], &toAim);
                } else {
                    matrixBuildRightUpForward(&matrix->mRow[0], &facing);
                }
                u32 arg = weaponIsHighLob(self);
                sWeaponBase* type = weaponGetType(self);
                weaponCalcLobAngle(self, &objectGetMatrix(shot->getBody())->mRow[3], &aimPoint, &speed, &angle, type->MaxRange, arg);
                angle = -angle;
                sWeaponBase* maxType = weaponGetType(self);
                angle = -(f32)(f64)mathClamp(angle, weaponGetType(self)->MinBarrelAngle, maxType->MaxBarrelAngle);
                f32 forward = speed * mathCosFloat(angle);
                f32 up = speed * mathSinFloat(angle);
                sVector4 local = vec4Make(0.0f, up, forward, 1.0f);
                matrixTransformDirection(&local, matrix, &dir);
            } else {
                vec4Copy(&dir, &self->mLaunchVec);
                matrixTransformDirection(&dir, objectGetMatrix(shot->getBody()), &dir);
                if (lockOn) {
                    dir.y += kLockedShotAimLowering;
                    dir.y = mathMin(dir.y, 0.0f);
                }
            }
        }
        if ((self->mFlags & 0x2000) && (self->mFlags & 0x4000)) {
            vec4Copy(&self->mKeptAim, &dir);
            self->mFlags &= ~0x4000;
        }
        if (self->isAdvancedWeapon()) {
            projectileSetPowerFromWeapon(shot, self);
        }
        projectileSetVelocity(shot, &dir);
        projectileSetTargetPoint(shot, &gZeroVector4);
        if (scatterX || scatterY) {
            f32 scatter = self->mScatterAngle;
            if (scatter) {
                vec4Copy(&dir, shot->getVelocity());
                angleX = scatter * scatterX;
                matrixRotateX(objectGetMatrix(shot->getBody()), angleX);
                vectorRotateX(&dir, angleX);
                f32 angleY = scatter * scatterY;
                matrixRotateY(objectGetMatrix(shot->getBody()), angleY);
                vectorRotateY(&dir, angleY);
                projectileSetVelocity(shot, &dir);
            }
        }
        if (self->mpOwner && self->mpOwner->getVelocityInterface()) {
            if (!(weaponGetType(self)->Flags & 0x20) || lockOn) {
                sVector4 ownerVelocity;
                vec4CopyByFloats(&ownerVelocity, static_cast<cVelocityInterface*>(self->mpOwner->getVelocityInterface())->getVelocity());
                if (lockOn) {
                    vec4ScaleInPlace(&ownerVelocity, kLockedShotOwnerVelocityShare);
                }
                f32 ownerSpeed = vec3Length(&ownerVelocity);
                const sVector4* shotVelocity = shot->getVelocity();
                f32 shotSpeed = vec3Length(shotVelocity);
                sVector4 result;
                vec4CopyByFloats(&result, shotVelocity);
                if (shotSpeed > 0.0f && ownerSpeed > 0.0f) {
                    f32 along = vec3Dot(&ownerVelocity, shotVelocity);
                    scaleInto(&result, shotVelocity, (ownerSpeed * (along / (shotSpeed * ownerSpeed)) + shotSpeed) / shotSpeed);
                }
                projectileSetVelocity(shot, &result);
                vec4Copy(&dir, &result);
            }
        }
    }
    return shot;
}

cWeapon::cWeapon(sWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent)
    : mpType(type), mbAiming(0), mbMuzzleShotClear(0), mbShotClear(0), mMuzzleShotClearUntil(0.0f), mShotClearUntil(0.0f), mpMuzzleShotTarget(0), mpShotClearTarget(0), mMuzzleIndex(-1),
      mLastShotTime(-1.0f), mStampFadeTime(kWeaponStampFadeTime), mLastStamp(0.0f), mbHighLob(0), mpOwner((cUnit*)owner), mpTurretNode(0),
      mpTurretParent(0), mpBarrelNode(0), mpBarrelParent(0), mpNode(0), mpMuzzleNode(0), mMatrix(gIdentityMatrix), mpStampCharacter(0), mAmmoLeft(0),
      mClipSize(0), mAmmoInClip(0), mShotCooldown(0.0f), mReloadTimer(0.0f), mReloadDelay(0.0f), mScatterTime(0.0f), mLastShotId(gNoObject[0]), mFlags(0),
      mIdleAimPoint(gOrigin), mIdleAimTime(0.0f), mbFiringBlocked(0),
      mLight(getPosition(), &type->mEffectLightColour.r, type->mEffectLightRadius, 0.0f), mLightFramesLeft(0), mRecoilOffset(kVec3Zero),
      mRecoilTime(0.0f), mRecoilAngle(0.0f), mRecoilSpeed(0.0f), mBarrelAimAngle(0.0f), mTurretAimAngle(0.0f), mpSoundPlayer(0), mMaxRange(500.0f),
      mScatterScale(1.0f), mScatterAngle(1.0f), mIdleBarrelAngle(0.0f), mIdleTurretAngle(0.0f), mTimeToMaxScatterAngle(1.0f),
      mKeptTargetId(gNoObject[0]), mSeatIndex(0xFF) {
    mAmmoLeft = mpType->mTotalAmmo;
    mAmmoInClip = mpType->MaxAmmoInClip;
    mClipSize = mpType->MaxAmmoInClip;
    psCopyVec4(&mLaunchVec, &mpType->LaunchVec);
    mMaxRange = mpType->MaxRange;
    mTimeToMaxScatterAngle = mpType->TimeToMaxScatterAngle;
    mScatterAngle = mpType->ScatterAngle;
    if (mpType->mpSoundBase) {
        mpSoundPlayer = new (gLevelTag, 0) sWeaponSoundPlayer(mpType->mpSoundBase);
    }
    weaponFindTurretAndBarrelNodes(this, node, parent);
}

extern "C" void weaponResetToTypeDefaults(cWeapon* self, sTreeNode* node, sTreeNode* parent) {
    self->mpNode = 0;
    psCopyMtx44(&self->mMatrix, &gIdentityMatrix);
    self->mShotCooldown = 0.0f;

    self->mReloadTimer = 0.0f;
    self->mReloadDelay = 0.0f;
    self->mScatterTime = 0.0f;
    self->mRecoilOffset = kVec3Zero;
    self->mRecoilTime = 0.0f;
    self->mRecoilAngle = 0.0f;
    self->mRecoilSpeed = 0.0f;
    self->mLightFramesLeft = 0;
    self->mBarrelAimAngle = 0.0f;
    self->mTurretAimAngle = 0.0f;
    self->mbFiringBlocked = 0;
    self->mbAiming = 0;
    self->mAmmoLeft = self->mpType->mTotalAmmo;
    self->mAmmoInClip = self->mpType->MaxAmmoInClip;
    self->mClipSize = self->mpType->MaxAmmoInClip;
    psCopyVec4(&self->mLaunchVec, &self->mpType->LaunchVec);
    self->mMaxRange = self->mpType->MaxRange;
    self->mTimeToMaxScatterAngle = self->mpType->TimeToMaxScatterAngle;
    self->mScatterAngle = self->mpType->ScatterAngle;
    weaponFindTurretAndBarrelNodes(self, node, parent);
    weaponPickRandomBarrelTurretAngles(self);
}

cWeapon::~cWeapon() {
    if (mpSoundPlayer) {
        delete mpSoundPlayer;
        mpSoundPlayer = 0;
    }
}

extern "C" void weaponReleaseSoundPlayer(cWeapon* self) {
    if (self->mpSoundPlayer) {
        self->mpSoundPlayer->release();
    }
}

void cWeapon::stopFiringEffects() {
    mRamp.mPrevious = mRamp.mValue;
    weaponRampUpdate(&mRamp, false, 1.0f, 1.0f, 0);
    mEffectHandle.stop(0);
    weaponReleaseSoundPlayer(this);
}

// the weapon of kind 1 the unit holds
static inline cWeapon* currentWeapon(cUnit* unit) {
    return (cWeapon*)unitSelectWeapon((cPhysicsObject*)unit, 1);
}

static inline cUnit* ownerOf(const cWeapon* weapon) {
    return weapon->mpOwner;
}

static inline bool ownerIsKind(cWeapon* weapon, const cClassDescriptor* kind) {
    return weapon->mpOwner->isKindOf(kind);
}

// moves the weapon's effect to its muzzle (the effect at +0xD4) and sets its intensity from the ramp
static inline void moveEffect(cWeapon* self) {
    if (self->mFlags & 0x100) {
        effectHandleSetPositionXyz(&self->mEffectHandle, self->getPosition());
    } else if (self->mpMuzzleNode) {
        sVector4 position = self->mpMuzzleNode->mPosition;
        effectHandleSetPositionXyz(&self->mEffectHandle, &position);
    }
    effectHandleSetOrientation(&self->mEffectHandle, (const sVector4*)&self->mMatrix);
    self->mEffectHandle.setIntensity(0, self->mRamp.mPrevious);
}

// the weapon type's flags under a mask
static inline u32 weaponTypeFlags(const cWeapon* self, u32 mask) {
    return self->mpType->Flags & mask;
}

// whether the weapon type has its Tequila effect
static inline bool weaponTypeHasEffect(const cWeapon* self) {
    return self->mpType->mTequilaEffect != 0;
}

// node 0 = the owner's model; barrel owner id 0x15 (0x16 on a character), turret 0x14 when the type's Flags has 8
extern "C" void weaponFindTurretAndBarrelNodes(cWeapon* self, sTreeNode* node, sTreeNode* parent) {
    sNodeCollect found;
    const u8 skipIds[10] = {10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
    if (!node) {
        node = reinterpret_cast<sTreeNode*>(self->mpOwner->mpModel->mpNode);
        parent = 0;
    }
    self->mpBarrelNode = 0;
    self->mpTurretNode = 0;
    self->mpNode = 0;
    self->mpMuzzleNode = 0;
    found.mOwnerId = 0x15;
    found.mMax = 1;
    found.mCount = 0;
    found.mpNodes = reinterpret_cast<sTreeNode**>(&self->mpBarrelNode);
    found.mpParents = reinterpret_cast<sTreeNode**>(&self->mpBarrelParent);
    collectNodes(node, parent, &found, skipIds, 10);
    if (self->mpOwner->isKindOf(&cCharacter::sClass)) {
        found.mOwnerId = 0x16;
        found.mMax = 1;
        found.mCount = 0;
        found.mpNodes = reinterpret_cast<sTreeNode**>(&self->mpBarrelNode);
        found.mpParents = reinterpret_cast<sTreeNode**>(&self->mpBarrelParent);
        collectNodes(node, parent, &found, skipIds, 10);
    }
    if (self->mpBarrelNode && weaponTypeFlags(self, 3) && self->mpBarrelNode->mpChild == 0) {
        self->mpType->Flags &= ~3;
    }
    if (self->mpType->Flags & 8) {
        found.mOwnerId = 0x14;
        found.mMax = 1;
        found.mCount = 0;
        found.mpNodes = reinterpret_cast<sTreeNode**>(&self->mpTurretNode);
        found.mpParents = reinterpret_cast<sTreeNode**>(&self->mpTurretParent);
        collectNodes(node, parent, &found, skipIds, 10);
        if (!self->mpTurretNode) {
            self->mpType->Flags &= ~8;
        }
    }
    if (self->mpBarrelNode) {
        weaponSelectFirstChildNode(self);
        u8 index = 0;
        while (self->mpNode) {
            self->mpNode->mMuzzleIndex = index;
            index++;
            weaponSelectNextSiblingNode(self);
        }
        weaponSelectFirstChildNode(self);
        weaponReloadClip(self);
    }
    if (self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
        psCopyVec4(&self->mLaunchVec, &self->mpType->LaunchVec);
        weaponCalcLaunchVecForRange(&self->mLaunchVec, self->mMaxRange);
    }
}

extern "C" f32 weaponUpdateCharacterStampFade(cWeapon* self, cCharacter* character) {
    if (self->mpStampCharacter != character) {
        self->mStampFadeTime = kWeaponStampFadeTime;
        self->mLastStamp = 0.0f;
        self->mpStampCharacter = character;
    }
    f32 stamp = character->mLastAimTime;
    if (stamp > 0.0f && gameGetTime() < stamp + self->mStampFadeTime) {
        if (stamp > self->mLastStamp) {
            if (self->mLastStamp > 0.0f) {
                self->mStampFadeTime -= kStampFadeTimeLossPerStamp;
                self->mStampFadeTime = maxByDifference(self->mStampFadeTime, kStampFadeTimeMin);
            }
            self->mLastStamp = stamp;
        }
        f32 fade = (stamp + self->mStampFadeTime - gameGetTime()) / self->mStampFadeTime;
        return clampByOdInPlace(fade, 0.0f, 1.0f);
    }
    return 0.0f;
}

static inline f32 frameStep() { return gFrameTime; }
static inline f32 gameSeconds() { return gGameTime; }

// the weapon's per-frame update; 'moving' is the owner's order to aim (it turns the turret and barrel to rest otherwise)
void cWeapon::update(int moving) {
    if (ownerOf(this)->mpNetSender) {
        ownerOf(this)->mpNetSender->mbFiredThisFrame = 0;
    }
    mFlags &= ~0x800;
    bool soundCheck = false;
    if (!mpNode) {
        weaponSelectFirstChildNode(this);
    }
    bool lit = false;
    if (mLight.mOn && mLight.mRange != 0.0f) {
        lit = true;
    }
    if (lit) {
        if (mLightFramesLeft) {
            u32 left = mLightFramesLeft;
            mLight.mRange = mpType->mEffectLightRadius * (f32)left / (f32)mpType->mEffectLightDuration;
            mLightFramesLeft = left - 1;
        } else {
            mLight.mOn = 0;
        }
    }
    if (mStampFadeTime < kWeaponStampFadeTime) {
        mStampFadeTime = mStampFadeTime + kWeaponStampFadeTime / kStampFadeRecoverySeconds * frameStep();
        mStampFadeTime = minByDifference(mStampFadeTime, kWeaponStampFadeTime);
    }
    if (mpBarrelNode) {
        if (mShotCooldown > 0.0f) {
            mShotCooldown = mShotCooldown - frameStep();
        } else {
            mShotCooldown = 0.0f;
        }
        mFlags &= ~0x400;
        mFlags &= ~0x1000;
        if (mFlags & 0x2000) {
            cObjectIdRef aimed;
            aimed.mValue = mKeptTargetId;
            cObjectIdRef made = fireShot(aimed, (const sVector3*)&gZeroVector4);
            if ((s32)made.mValue != gNoObject[0] && ownerOf(this)->isKindOf(&cSurfaceVehicle::sClass)) {
                static_cast<cSurfaceVehicle*>(ownerOf(this))->getPhysicsController()->setFlag64();
            }
            if (mAmmoInClip <= 0) {
                mFlags &= ~0x2000;
            }
        }
        if ((mAmmoInClip == 0 && mAmmoLeft > 0) || !(mFlags & 1)) {
            soundCheck = true;
        }
        if (mFlags & 1) {
            f32 step = frameStep();
            mFlags &= ~1;
            mScatterTime = minByDifference(mScatterTime + step, mTimeToMaxScatterAngle);
        } else {
            mScatterTime = 0.0f;
            soundCheck = true;
        }
        if (weaponTypeHasEffect(this)) {
            weaponRampStep(&mRamp, (mFlags >> 4) & 1, mpType->mAttack, mpType->mDecay, mpType->mSustain);
            mFlags &= ~0x10;
            if (mRamp.mValue) {
                f32 prev = mRamp.mPrevious;
                if (prev == 0.0f) {
                    if (isSphereInFrustum(0, getPosition(), 0, 0.33f)) {
                        gEffectManager->start((const cEffectDef*)mpType->mTequilaEffect, &mEffectHandle, 0, 0, 0);
                    }
                }
                moveEffect(this);
            } else {
                f32 last = mRamp.mPrevious;
                if (last && mRamp.mValue == 0.0f) {
                    if (!(mFlags & 0x200)) {
                        mEffectHandle.stop(0);
                    } else {
                        mFlags &= ~0x200;
                    }
                }
            }
        }
        if (mFlags & 0x40) {
            mFlags &= ~0x80;
            if (mReloadTimer > 0.0f) {
                mReloadTimer = mReloadTimer - frameStep();
            } else if (mAmmoLeft > 0) {
                weaponReloadClip(this);
                mFlags &= ~0x40;
            }
        } else if (mAmmoInClip < mClipSize) {
            if (!isAdvancedWeapon() || advancedWeaponGetPowerValue(static_cast<cAdvancedWeapon*>(this)) <= 0.01f) {
                if (mpType->ReloadTime <= 0.0f && (mpType->Flags & 0x40)) {
                    mAmmoInClip = mClipSize;
                    mFlags &= ~0x40;
                } else {
                    mReloadDelay = mReloadDelay - frameStep();
                    if (mReloadDelay <= 0.0f || mAmmoInClip <= 0) {
                        if (mpSoundPlayer) {
                            mpSoundPlayer->startReloadTimer();
                        }
                        mFlags |= 0xC0;
                        if (ownerOf(this)->isKindOf(&cAirVehicle::sClass) && bulletFallsAtEndOfLife(mpType->BulletType)) {
                            airVehicleClearFireAnimTimer(static_cast<cAirVehicle*>(ownerOf(this)));
                            mAmmoInClip = 0;
                        }
                    }
                }
            }
        }
        bool ownWeapon = false;
        if (mpOwner->mpPlayer && this == currentWeapon(mpOwner)) {
            ownWeapon = true;
        }
        if (ownerOf(this)->isKindOf(&cCharacter::sClass) || !(mpType->Flags & 0x18) || !moving) {
            if (mFlags & 2) {
                mFlags &= ~2;
            } else {
                mbHighLob = 0;
            }
        } else {
            if (mFlags & 2) {
                mFlags &= ~0xA;
                if (ownWeapon) {
                    mbHighLob = 0;
                } else {
                    mIdleAimTime = 5.0f + gameSeconds();
                    if (mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
                        mIdleBarrelAngle = mpType->MaxBarrelAngle;
                    } else {
                        mIdleBarrelAngle = 0.5f * (mpType->MinBarrelAngle + mpType->MaxBarrelAngle);
                    }
                    mIdleTurretAngle = 0.5f * (mpType->MinTurretAngle + mpType->MaxTurretAngle);
                }
            } else if (!(mFlags & 8) || !ownWeapon) {
                if (gameSeconds() > mIdleAimTime) {
                    if (weaponTurnTurretAndBarrelToAngles(this, mIdleBarrelAngle, mIdleTurretAngle)) {
                        weaponSetOwnerControllerInput(this, 1, mIdleBarrelAngle);
                        if (ownWeapon) {
                            mFlags |= 8;
                        } else {
                            weaponPickRandomBarrelTurretAngles(this);
                        }
                    }
                }
            }
        }
        mLastShotId = gNoObject[0];
    } else {
        soundCheck = true;
    }
    if (mpSoundPlayer) {
        bool distant = true;
        cWeapon* current = currentWeapon(ownerOf(this));
        if (mpOwner && mpOwner->mpPlayer && current == this) {
            distant = false;
        }
        if (soundCheck) {
            mpSoundPlayer->checkLoop();
        }
        if (mFlags & 0x800) {
            if (mpSoundPlayer->mBarrelHandle == 0) {
                mpSoundPlayer->startBarrel((const sVector4*)ownerOf(this)->getBody()->mTransform[3], distant);
            }
            mpSoundPlayer->raiseBarrelVolume();
        } else if (mpSoundPlayer->mBarrelHandle != 0) {
            mpSoundPlayer->stopBarrel();
        }
        mpSoundPlayer->update((const sVector4*)ownerOf(this)->getBody()->mTransform[3], distant);
    }
}

extern "C" void weaponMoveMuzzleEffect(cWeapon* self) {
    if (self->mpBarrelNode && self->mpType->mTequilaEffect && !(self->mpType->Flags & 4)) {
        moveEffect(self);
    }
}

// flag 0 = the vehicle physics' +0x98, else a byte of the controller
extern "C" int weaponSetOwnerControllerInput(cWeapon* self, u8 flag, f32 value) {
    if (ownerOf(self)->isKindOf(&cSurfaceVehicle::sClass)) {
        cSurfaceVehiclePhysics* physics = static_cast<cSurfaceVehicle*>(ownerOf(self))->getPhysicsController();
        if (physics->mFlag1C && self == currentWeapon(ownerOf(self))) {
            if (flag == 0) {
                physics->setBarrelTarget(value);
            } else {
                static_cast<cSurfaceVehicle*>(ownerOf(self))->getSurfaceController()->mbTurretAimPending = flag;
            }
        }
    }
    return 1;
}

extern "C" void weaponGetTurretAndBarrelRotations(cWeapon* self, sQuaternion* turret, sQuaternion* barrel) {
    if (self->mpTurretNode) {
        *turret = self->mpTurretNode->mRotation;
    } else {
        *turret = kQuaternionIdentity;
    }
    if (self->mpBarrelNode) {
        *barrel = self->mpBarrelNode->mRotation;
    } else {
        *barrel = kQuaternionIdentity;
    }
}

extern "C" void weaponSetTurretAndBarrelRotations(cWeapon* self, const sQuaternion* turret, const sQuaternion* barrel) {
    if (self->mpTurretNode) {
        self->mpTurretNode->mRotation = *turret;
    }
    if (self->mpBarrelNode) {
        self->mpBarrelNode->mRotation = *barrel;
    }
}

static inline void vec3SubInto(sVector4* out, const sVector4* a, const sVector4* b) {
    sVector4 difference = vec3Sub(*a, *b);
    vec4Copy(out, &difference);
}

extern "C" bool weaponTurnTowardPoint(cWeapon* self, const sVector4* direction) {
    f32 angle;
    f32 speed;
    if (self->mpBarrelNode) {
        f32 remaining = 0.0f;
        angle = 0.0f;
        self->mFlags |= 2;
        sWeaponBase* type = weaponGetType(self);
        cObjectId none;
        weaponAimMatrixAtTarget(self, &gZeroVector4, __ct__12cObjectIdRefFPCl(&none, (const s32*)gNoObject));
        sVector4 toTarget = vec3Sub(*direction, *self->getPosition());
        sVector4 toTurret;
        vec4CopyByFloats(&toTurret, &toTarget);
        if (self->mpTurretNode) {
            vec3SubInto(&toTurret, direction, &self->mpTurretNode->mPosition);
        }
        vec3Normalize(&toTarget);
        vec3Normalize(&toTurret);
        if ((type->Flags & 0x18) || ownerIsKind(self, characterGetClassDescriptor())) {
            if (weaponGetType(self)->Flags & 8) {
                sVector4 local;
                vec4CopyByFloats(&local, &gOrigin);
                if (self->mpTurretParent) {
                    matrixInverseTransformDirection(&toTurret, (const sMatrix*)&self->mpTurretParent->mRight, &local);
                } else {
                    matrixInverseTransformDirection(&toTurret, objectGetMatrix(self->mpOwner->getBody()), &local);
                }
                if (self->mpTurretNode) {
                    f32 target = mathClamp((f32)(f64)(angle = mathAtan2Float(local.x, local.z)), type->MinTurretAngle, type->MaxTurretAngle);
                    f32 facing = mathAtan2Float(objectGetMatrix(self->mpOwner->getBody())->mRow[2].x, objectGetMatrix(self->mpOwner->getBody())->mRow[2].z);
                    if (ownerIsKind(self, surfaceVehicleGetClassDescriptor()) && self == currentWeapon(self->mpOwner)) {
                        self->mTurretAimAngle = target + facing;
                    }
                    f32 turned = turnYawToward(&self->mpTurretNode->mRotation, target, type->MinTurretAngle, type->MaxTurretAngle,
                                               type->TurretSlewRate * gameGetFrameTime());
                    f32 error = floatAbs(wrapAngleSigned(turned - angle));
                    if (error) {
                        remaining += error;
                        self->mpOwner->mFlags |= 0x20000;
                    }
                }
            } else {
                sVector4 forward;
                vec4CopyByFloats(&forward, &objectGetMatrix(self->mpOwner)->mRow[2]);
                forward.y = 0.0f;
                sVector4 flat;
                vec4CopyByFloats(&flat, &toTurret);
                flat.y = 0.0f;
                vec3Normalize(&forward);
                vec3Normalize(&flat);
                remaining += mathAcosClamped(vec3Dot(&forward, &flat));
            }
            if ((type->Flags & 0x10) || ownerIsKind(self, characterGetClassDescriptor())) {
                sVector4 local;
                vec4CopyByFloats(&local, &gOrigin);
                if (self->mpTurretParent) {
                    matrixInverseTransformDirection(&toTarget, (const sMatrix*)&self->mpTurretParent->mRight, &local);
                } else {
                    matrixInverseTransformDirection(&toTarget, objectGetMatrix(self->mpOwner->getBody()), &local);
                }
                f32 target;
                if (type->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
                    speed = vec3Length(&self->mLaunchVec);
                    weaponCalcLobAngle(self, &self->mpBarrelNode->mPosition, direction, &speed, &angle, type->MaxRange, weaponIsHighLob(self));
                    if (ownerIsKind(self, surfaceVehicleGetClassDescriptor())) {
                        angle = -angle;
                    }
                } else {
                    sVector2 flat;
                    vector2Set(&flat, local.x, local.z);
                    angle = mathAtan2Float(-local.y, vector2Length(&flat));
                }
                target = mathClamp(angle, type->MinBarrelAngle, type->MaxBarrelAngle);
                if (ownerIsKind(self, surfaceVehicleGetClassDescriptor()) && self == currentWeapon(self->mpOwner)) {
                    self->mBarrelAimAngle = target;
                }
                if (ownerIsKind(self, characterGetClassDescriptor())) {
                    cCharacter* character = (cCharacter*)self->mpOwner;
                    if (unitIsInHighCover((cOrderUnit*)character)) {
                        character->getAnimationStateMachine()->changeOverlay(10);
                    } else {
                        character->getAnimationStateMachine()->changeOverlay(1);
                    }
                    unitFacePosition((cUnitMovementCommand*)unitGetMovement((cOrderUnit*)character), direction, 0.0f);
                    character->getAnimationStateMachine()->setTwistTarget(-target, (const sMatrix*)&self->mpNode->mRight);
                    bool animating = (modelGetFlags(character->getModel()) & 0x3C) != 0;
                    if (!animating && !characterIsModelPlaced(character)) {
                        vec3SubInto(&toTarget, direction, modelGetBoundingSphere(character->getModel()));
                    }
                    matrixBuildRightUpForward((sVector4*)&self->mMatrix, &toTarget);
                } else {
                    target = turnPitchToward(&self->mpBarrelNode->mRotation, target, type->BarrelSlewRate * gameGetFrameTime());
                    self->mFlags |= 0x800;
                }
                f32 error = floatAbs(wrapAngleSigned(target - angle));
                if (error) {
                    remaining += error;
                    self->mpOwner->mFlags |= 0x20000;
                }
            }
        }
        if (ownerIsKind(self, surfaceVehicleGetClassDescriptor()) && self == currentWeapon(self->mpOwner)) {
            steerRequestTurretAim(static_cast<cSurfaceVehicle*>(self->mpOwner)->getSurfaceController(), self->mTurretAimAngle, self->mBarrelAimAngle);
            surfaceVehicleSetBarrelAimAngle(static_cast<cSurfaceVehicle*>(self->mpOwner), self->mBarrelAimAngle);
            if (!(weaponGetType(self)->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY)) {
                remaining = mathAcosClamped(vec3Dot(&toTarget, &self->mpBarrelNode->mForward));
            }
        }
        if (remaining <= type->MinFireAngle) {
            return true;
        }
    }
    return false;
}

static inline void turnAboutY(void* m, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    psMatrixRotateYRow0FirstSinCos(m, sine, cosine);
}
static inline sVector4 scaledBy(const sVector4& v, f32 s) {
    return psScale4Pairs(v, s);
}

// the length of the xyz part of a vector
static inline f32 length3(const sVector4* v) {
    return psSqrtNewton(vecLengthSq(v));
}

// scales xyz to length 1 (to 0 when shorter than 1e-6); w is kept
static inline void normalize3(sVector4& v) {
    f32 length = length3(&v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// normalize3 through vecLength
static inline void normalize3Assigned(sVector4& v) {
    f32 length = vecLength(&v);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    } else {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

extern "C" bool weaponLeadTargetAimPoint(cWeapon* self, cWorldObject* target, sVector4* aimPoint, int flag) {
    if (target->getAimPoint(aimPoint, (cAttachedWeapon*)self, flag)) {
        bool leadsOwner;
        sWeaponBase* type = self->mpType;
        f32 speed = vecLength(&self->mLaunchVec);
        sVector4 toTarget = psSub3(*aimPoint, self->mpBarrelNode->mPosition);
        f32 distance = fastSqrtAssigned(psLengthSq3(&toTarget));
        leadsOwner = false;
        if (!(type->Flags & 0x20)) {
            if (ownerOf(self)->getVelocityInterface() && distance) {
                leadsOwner = true;
            }
        }
        bool targetMoves = false;
        if (leadsOwner) {
            sVector4 direction;
            if (distance > 1e-6f) {
                f32 scale = 1.0f / distance;
                direction.x = toTarget.x * scale;
                direction.y = toTarget.y * scale;
                direction.z = toTarget.z * scale;
            } else {
                direction.z = 0.0f;
                direction.y = 0.0f;
                direction.x = 0.0f;
            }
            direction.w = toTarget.w;
            speed += psDot3(static_cast<cVelocityInterface*>(ownerOf(self)->getVelocityInterface())->getVelocity(), &direction);
        }
        if ((type->Flags & 0x80) && target->getVelocityInterface() && distance) {
            if (target->isKindOf(&cUnit::sClass)) {
                targetMoves = !(static_cast<cUnit*>(target)->mUnitFlags & 0x20);
            } else {
                targetMoves = true;
            }
        }
        if (speed && (leadsOwner || targetMoves)) {
            if (self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
                cModelNode* barrel = self->mpBarrelNode;
                sVector2 forward;
                forward.x = barrel->mForward.x;
                forward.y = barrel->mForward.z;
                sVector2 toTargetFlat;
                toTargetFlat.x = toTarget.x;
                toTargetFlat.y = toTarget.z;
                f32 flatDistance = psSqrtNewtonHalfFirst(toTargetFlat.x * toTargetFlat.x + toTargetFlat.y * toTargetFlat.y);
                f32 flatForward = fastSqrtAssigned(forward.x * forward.x + forward.y * forward.y);
                speed = flatDistance / (speed * flatForward);
            } else {
                speed = distance / speed;
            }
            if (targetMoves) {
                sVector4 velocity = *static_cast<cVelocityInterface*>(target->getVelocityInterface())->getVelocity();
                if (flag && target->isKindOf(&cCharacter::sClass)) {
                    f32 remaining = 1.0f - weaponUpdateCharacterStampFade(self, static_cast<cCharacter*>(target));
                    psScaleVec4(&velocity, &velocity, remaining);
                }
                sVector4 offset = psScale4XyFirst(velocity, speed);
                psAddVec3(aimPoint, aimPoint, &offset);
            }
            if (leadsOwner) {
                sVector4 ownerShift = psScale4XyFirst(psScale4XyFirst(*static_cast<cVelocityInterface*>(ownerOf(self)->getVelocityInterface())->getVelocity(), speed), kOwnerLeadVelocityShare);
                psPairSumSq(psSubVec3KeepXy(aimPoint, aimPoint, &ownerShift));
            }
        }
        return true;
    }
    return false;
}

extern "C" bool weaponTurnTowardTarget(cWeapon* self, cReflect* target) {
    sVector4 aimPoint;
    if (weaponLeadTargetAimPoint(self, static_cast<cWorldObject*>(target), &aimPoint, 1)) {
        return weaponTurnTowardPoint(self, &aimPoint);
    }
    return false;
}

extern "C" bool weaponTurnTowardObjectId(cWeapon* self, const cObjectId& id) {
    cObjectHeader* found = cReflectionManager::get().findObject(id);
    cReflect* object;
    if (found) {
        object = static_cast<cReflect*>(found);
    } else {
        object = 0;
    }
    if (object && object->isKindOf(&cWorldObject::sClass)) {
        return weaponTurnTowardTarget(self, object);
    }
    return false;
}

// brings the owner's model up to date after the aim moved its nodes
static inline void refreshOwnerModel(cWeapon* self) {
    if (ownerOf(self)->mFlags & 0x20000) {
        ownerOf(self)->mpModel->placeJoints();
        ownerOf(self)->mFlags &= ~0x20000;
    }
}

// after a shot is made: flags and the weapon's effect
static inline void startShotEffect(cWeapon* self) {
    self->mFlags |= 0x410;
    if (weaponTypeHasEffect(self)) {
        weaponRampStep(&self->mRamp, (self->mFlags >> 4) & 1, self->mpType->mAttack, self->mpType->mDecay, self->mpType->mSustain);
        self->mFlags &= ~0x10;
        if (self->mRamp.mValue) {
            f32 prev = self->mRamp.mPrevious;
            if (prev == 0.0f) {
                if (isSphereInFrustum(0, self->getPosition(), 0, 0.33f)) {
                    gEffectManager->start((const cEffectDef*)self->mpType->mTequilaEffect, &self->mEffectHandle, 0, 0, 0);
                }
            }
            effectHandleSetPositionXyz(&self->mEffectHandle, self->getPosition());
            effectHandleSetOrientation(&self->mEffectHandle, (const sVector4*)&self->mMatrix);
            self->mEffectHandle.setIntensity(0, self->mRamp.mValue);
        }
    }
}

// the muzzle light, put into the world; the caller owns the query sphere
static inline void putMuzzleLightIn(cWeapon* self, sVector4& sphere) {
    sWeaponBase* lightType = self->mpType;
    self->mLight.mRange = lightType->mEffectLightRadius;
    self->mLight.mOn = 1;
    self->mLightFramesLeft = lightType->mEffectLightDuration;
    psCopyVec4(&self->mLight.mPosition, self->mMatrix.m[3]);
    psCopyVec4Pairs(sphere, self->mMatrix.m[3]);
    sphere.w = self->mLight.mRange;
    worldQuerySphere(gWorld, &sphere, -1, (bool (*)(sVector4*, void*))modelAddLightCallback, &self->mLight, 3);
}

static inline void putMuzzleLight(cWeapon* self) {
    sVector4 sphere;
    putMuzzleLightIn(self, sphere);
}

// after a shot is made: rumble for the local player's current weapon, and the shot's sound
static inline void startShotFeedback(cWeapon* self) {
    bool distant = true;
    cWeapon* current = currentWeapon(ownerOf(self));
    if (self->mpOwner && self->mpOwner->mpPlayer && current == self) {
        distant = false;
        playerStartRumble((sDriver*)self->mpOwner->mpPlayer, self->mpType->mRumbleMin, self->mpType->mRumbleMax, self->mpType->mRumbleTime);
    }
    if (self->mpSoundPlayer) {
        self->mpSoundPlayer->fire(self, (const sVector4*)ownerOf(self)->getBody()->mTransform[3], distant);
    }
}

// after a shot is made: flags, the weapon's effect, the muzzle light, rumble and sound
static inline void startShotEffects(cWeapon* self) {
    startShotEffect(self);
    putMuzzleLight(self);
    startShotFeedback(self);
}

// out = v * scale
static inline void assignScaled(sVector4& out, const sVector4& v, f32 scale) {
    sVector4 scaled = psScale4(v, scale);
    psCopyVec4(&out, &scaled);
}

static inline void setLaunch(cWeapon* self, const sVector4& launch, f32 length) {
    assignScaled(self->mLaunchVec, launch, length);
}

// 'aim' (when 'hasAim') becomes the weapon's position first; the 5th argument is not read
extern "C" void weaponFireFromMuzzle(cWeapon* self, const cObjectId* target, const sVector4* direction, u32 muzzle, const sVector3* unused, int hasAim, const sVector4* aim, f32 scatterX, f32 scatterY) {
    refreshOwnerModel(self);
    weaponSelectFirstChildNode(self);
    while (self->mpNode && muzzle != self->mpNode->mMuzzleIndex) {
        weaponSelectNextSiblingNode(self);
    }
    if (!self->mpNode) {
        weaponSelectFirstChildNode(self);
    }
    if (self->mpNode) {
        cObjectId id = *target;
        weaponAimMatrixAtTarget(self, direction, &id);
        self->mpMuzzleNode = self->mpNode;
        if (vecLength(direction) > 0.0f) {
            sVector4 launch = self->mpType->LaunchVec;
            normalize3(launch);
            setLaunch(self, launch, vecLength(direction));
        }
        if (hasAim) {
            psCopyVec4(&self->mMatrix.m[3], aim);
        }
        cProjectile* shot;
        if ((s32)target->mValue == gNoObject[0]) {
            cObjectId none = *target;
            shot = weaponCreateProjectile(self, self->mpType->BulletType, &none, 0.0f, 0.0f);
        } else {
            cObjectId copy = *target;
            shot = weaponCreateProjectile(self, self->mpType->BulletType, &copy, scatterX, scatterY);
        }
        if (shot) {
            startShotEffect(self);
            sVector4 sphere;
            putMuzzleLightIn(self, sphere);
            startShotFeedback(self);
            self->mLastShotId = shot->mId;
        }
    }
}

static inline cObjectIdRef noObjectRef() {
    cObjectIdRef none;
    none.mValue = gNoObject[0];
    return none;
}

// fires the weapon (the muzzles by the type's Flags: 2 = a muzzle each shot, 4 = all in sequence) at 'target' /
// 'position'; returns the id of the last shot made, gNoObject for none
cObjectIdRef cWeapon::fireShot(cObjectIdRef target, const sVector3* position) {
    cProjectile* shot = 0;
    if (cCheatCodeReader::sInstance->mField48 != 0 && (s32)target.mValue != gNoObject[0] && unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)mpOwner)) {
        cCheatCodeReader::sInstance->sendToUnit((const s32*)&target);
        return noObjectRef();
    }
    if ((mpType->Flags & 0x40000) && mAmmoInClip == mClipSize && !(mFlags & 0x2000)) {
        mKeptTargetId = target.mValue;
        mFlags |= 0x6000;
        return noObjectRef();
    }
    mFlags |= 1;
    mFlags &= ~0x100;
    if (mbFiringBlocked) {
        return noObjectRef();
    }
    if (ownerOf(this)->mpNetSender) {
        ownerOf(this)->mpNetSender->mbFiredThisFrame = 1;
    }
    if (ownerOf(this)->isKindOf(&cAirVehicle::sClass) && bulletFallsAtEndOfLife(mpType->BulletType)) {
        airVehicleStartFireAnimTimer(static_cast<cAirVehicle*>(ownerOf(this)));
    }
    if (mShotCooldown <= 0.0f) {
        mShotCooldown = mShotCooldown + mpType->TimeBetweenBullets / mScatterScale;
        refreshOwnerModel(this);
        if (!mpNode) {
            weaponSelectFirstChildNode(this);
            if (!mpNode) {
                return noObjectRef();
            }
        }
        if (mpType->Flags & 2) {
            if (mpType->Flags & 4) {
                for (weaponSelectFirstChildNode(this); mpNode; weaponSelectNextSiblingNode(this)) {
                    cObjectId aimed;
                    aimed.mValue = target.mValue;
                    weaponAimMatrixAtTarget(this, (const sVector4*)position, &aimed);
                    cObjectId made;
                    made.mValue = target.mValue;
                    shot = weaponFireBullet(this, mpType->BulletType, &made);
                    mpMuzzleNode = mpNode;
                }
            } else {
                cObjectId aimed;
                aimed.mValue = target.mValue;
                weaponAimMatrixAtTarget(this, (const sVector4*)position, &aimed);
                cObjectId made;
                made.mValue = target.mValue;
                shot = weaponFireBullet(this, mpType->BulletType, &made);
                mpMuzzleNode = mpNode;
            }
            weaponAdvanceMuzzleNode(this);
        }
        if (mpType->Flags & 1) {
            return noObjectRef();
        }
        if (!(mpType->Flags & 3)) {
            cObjectId aimed;
            aimed.mValue = target.mValue;
            weaponAimMatrixAtTarget(this, (const sVector4*)position, &aimed);
            cObjectId made;
            made.mValue = target.mValue;
            shot = weaponFireBullet(this, mpType->BulletType, &made);
            mpMuzzleNode = mpNode;
        }
        if (shot) {
            startShotEffects(this);
            mLastShotId = shot->mId;
        }
        cObjectIdRef result;
        result.mValue = mLastShotId;
        return result;
    }
    return noObjectRef();
}

// removes 'child' from the list that starts at 'head'
static inline void unlinkJoint(sContactNode*& head, sContactNode* child) {
    sContactNode* joint = head;
    if (head == child) {
        head = child->mpFirst;
        child->mpFirst = 0;
    } else {
        for (; joint; joint = joint->mpFirst) {
            if (joint->mpFirst == child) {
                joint->mpFirst = child->mpFirst;
                child->mpFirst = 0;
                break;
            }
        }
    }
}

// type Flags 1 (one joint per round): a new joint per round under each muzzle, the old ones deleted
extern "C" void weaponReloadClip(cWeapon* self) {
    if (self->mpType->Flags & 1) {
        if (self->mAmmoLeft >= self->mClipSize && self->mpBarrelNode) {
            sContactNode* joint = reinterpret_cast<sContactNode*>(self->mpBarrelNode)->mpSecond;
            sContactInfo* info = self->mpType->BulletType->mModel ? reinterpret_cast<sContactInfo*>(self->mpType->BulletType->mModel->mpTree) : 0;
            self->mAmmoInClip = 0;
            self->mClipSize = 0;
            s16 count;
            if (self->mpType->Flags & 0x40) {
                count = 10000;
            } else {
                count = self->mAmmoLeft;
            }
            for (; joint && count > 0; joint = joint->mpFirst) {
                sContactNode* old = joint->mpSecond;
                if (old) {
                    unlinkJoint(joint->mpSecond, old);
                    delete static_cast<cJoint*>(old);
                }
                cJoint* fresh = new cJoint(info);
                if (!joint->mpSecond) {
                    joint->mpSecond = fresh;
                } else {
                    sContactNode* last = joint->mpSecond;
                    while (last->mpFirst) {
                        last = last->mpFirst;
                    }
                    last->mpFirst = fresh;
                }
                fresh->mpFirst = 0;
                count--;
                self->mClipSize++;
                self->mAmmoInClip++;
            }
        }
    } else {
        self->mClipSize = self->mpType->MaxAmmoInClip;
        if (self->mAmmoLeft > self->mClipSize) {
            self->mAmmoInClip = self->mClipSize;
        } else {
            self->mAmmoInClip = self->mAmmoLeft;
        }
    }
    if (self->mpSoundPlayer) {
        self->mpSoundPlayer->checkLoop();
    }
    self->mReloadTimer = self->mpType->ReloadTime;
    self->mReloadDelay = 0.0f;
}

extern "C" bool weaponBulletWorksUnderwater(cWeapon* self) {
    cImpactBase* impact = self->mpType->BulletType->mImpactTable->getImpact(13);
    if (impact && impact->mExplosionType && impact->mExplosionType->mUnderwaterExplosionType) {
        return true;
    }
    u32 flags = self->mpType->BulletType->mObjFlags;
    if (flags & (sProjectileBase::BULLETFLAG_DEPTHTRIGGER | sProjectileBase::BULLETFLAG_UNDERWATER)) {
        return true;
    }
    return (flags & sProjectileBase::BULLETFLAG_WATERIMPACTBURST) == 0;
}

// 'distance' is squared; 'text' (when not 0) gets the terms
extern "C" f32 weaponScoreTarget(cWeapon* self, cUnit* unit, cUnit* target, char* text, f32 distance) {
    u32 kind = target->getTargetGroupType(unit);
    kind = kind < 27 ? kind : 27;
    kind = kind > 0 ? kind : 0;
    int effectiveness = (&self->mpType->AgainstStratofortress)[kind];
    if (effectiveness == 0) {
        f32 guardSquared = unit->getInfo()->mDefensiveRadius * unit->getInfo()->mDefensiveRadius;
        if (distance > guardSquared || (unitGetActionStack(unit)->mpCurrent && unitGetActionStack(unit)->mpCurrent->getOrderType() != 12)) {
            if (!unitActionHasFlags((cOrderUnit*)unit, 8) || !unitIsWithinPersonalSpace((cOrderUnit*)unit, target)) {
                return -3.4028235e38f;
            }
        }
    }
    if (self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_DEPTHTRIGGER) {
        if (target->getTargetGroupType(unit) == 8) {
            return 3.402823466e+38f;
        }
        return -3.4028235e38f;
    }
    if (target->isKindOf(&cWaterVehicle::sClass) && static_cast<cWaterVehicle*>(target)->mSubmerged > 0.9f) {
        if (!weaponBulletWorksUnderwater(self)) {
            return -3.4028235e38f;
        }
    }
    int base = sEffectivenessBaseScore[effectiveness];
    int ballisticTerm = 0;
    int healthTerm = 0;
    int knownTerm = 0;
    int fullTerm = 0;
    int aimedTerm = 0;
    int captureTerm = 0;
    if ((self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) && target->mSpeed < 1.0f) {
        ballisticTerm = 30;                     // a ballistic shot at a slow target (speed below 1.0)
    }
    if (timedUnitTableHasUnit(&unit->mAttackers, target)) {
        knownTerm = 50;
    }
    u32 health = target->getHealthPercent();
    if (health < 25) {
        healthTerm = 10;
    } else if (health < 60) {
        healthTerm = 5;
    }
    f32 range = psSqrtNewton(distance);
    sWeaponBase* type = self->mpType;
    f32 rangeFactor;
    if (range <= type->MinRange) {
        rangeFactor = 1.0f;
    } else if (range <= type->OptimumRange) {
        f32 ratio = (range - type->MinRange) / (type->OptimumRange - type->MinRange);
        rangeFactor = lerpf(1.0f, 0.9f, ratio);
    } else if (range <= type->MaxRange) {
        f32 beyondOptimum = (range - type->OptimumRange) / (type->MaxRange - type->OptimumRange);
        rangeFactor = beyondOptimum * ((1.0f - type->TargettingRangePenalty) - 0.9f) + 0.9f;
    } else {
        rangeFactor = 0.0f;
    }
    if ((u16)target->mAttackers.mCount >= target->getInfo()->mMaxAttackers) {
        fullTerm = -5;                          // the target's known-units count
    }
    if (unitActionHasFlags((cOrderUnit*)unit, 0x2000)) {
        cPlayerController* controller = unitFindLocalPlayer((cOrderUnit*)unit);
        if (controller && controller->mpPicked == (cOrderUnit*)target) {
            aimedTerm = 50;
        }
    }
    cObjectId containerId;
    containerId.mValue = target->mContainerId;
    cObjectHeader* found = cReflectionManager::get().findObject(containerId);
    cReflect* container;
    if (found) {
        container = static_cast<cReflect*>(found);
    } else {
        container = 0;
    }
    if (container && container->isKindOf(&cCapturePoint::sClass)) {
        captureTerm = 50;
    }
    int total = healthTerm + ballisticTerm + knownTerm + aimedTerm + captureTerm;
    f32 score = rangeFactor * (f32)(base + total);
    if (text) {
        sprintf(text, "BT2BT:%d\nadj:%s%d [%d,%d,%d,%d,%d,%d,%d]\nrngPen:%3.3f\n  = %3.3f", base, total > 0 ? "+" : "", total, 0, ballisticTerm, healthTerm, knownTerm, fullTerm, aimedTerm, captureTerm, rangeFactor, score);
    }
    return score;
}

// the rotation of a matrix transposed into three rows (w 0): the inverse of its rotation
static inline void transposeRows(sVector4* t, const sMatrix& m) {
    t[0].x = m.mRow[0].x;
    t[0].y = m.mRow[1].x;
    t[0].z = m.mRow[2].x;
    t[0].w = 0.0f;
    t[1].x = m.mRow[0].y;
    t[1].y = m.mRow[1].y;
    t[1].z = m.mRow[2].y;
    t[1].w = 0.0f;
    t[2].x = m.mRow[0].z;
    t[2].y = m.mRow[1].z;
    t[2].z = m.mRow[2].z;
    t[2].w = 0.0f;
}

// v seen from the frame of a matrix: the inverse's translation row is built too (dead), then v turned by the transposed rows.
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sVector4 inverse[4];
    invertRigid(inverse, frame.mRow);
    turnDirection(out, &v, inverse);
}

// rotation of x and z about the y axis
static inline void rotateAboutY(sVector4* v, f32 angle) {
    f32 x, z;
    f32 s = sin(angle);
    f32 c = cos(angle);
    x = v->x;
    z = v->z;
    v->z = c * z - s * x;
    v->x = s * z + c * x;
}

extern "C" bool weaponCanTurnToTarget(cWeapon* self, cWorldObject* target) {
    if (!target || !self->mpNode) {
        return false;
    }
    if (self->mpType->MinFireAngle >= 3.1415927f) {
        return true;
    }
    sVector4 aimPoint = target->mPosition;
    target->getAimPoint(&aimPoint, (cAttachedWeapon*)self, 1);
    sVector4 toTarget = psSub3Pairs(aimPoint, self->mpNode->mPosition);
    sVector4 local = gOrigin;
    if (!(self->mpType->Flags & 0x18)) {
        normalize3Assigned(toTarget);
        if (bulletFallsAtEndOfLife(self->mpType->BulletType)) {
            sVector4 down;
            psNeg3(&down, gAxisY);
            if (mathAcosClamped(psDot3(&toTarget, &down)) > self->mpType->MinFireAngle) {
                return false;
            }
        } else {
            if (mathAcosClamped(psDot3(&toTarget, &self->mpBarrelNode->mForward)) > self->mScatterAngle + self->mpType->MinFireAngle) {
                return false;
            }
        }
    } else {
        if (self->mpTurretParent && (self->mpType->Flags & 8)) {
            toFrameOf(&local, toTarget, *reinterpret_cast<const sMatrix*>(&self->mpTurretParent->mRight));
            f32 x = local.x;
            f32 z = local.z;
            f32 yaw = atan2(x, z);
            if (yaw < self->mpType->MinTurretAngle || yaw > self->mpType->MaxTurretAngle) {
                return false;
            }
        }
        if (self->mpType->BulletType->mObjFlags & (sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY | sProjectileBase::BULLETFLAG_GUIDED)) {
            return true;
        }
        if (self->mpType->Flags & 0x10) {
            if (self->mpTurretNode) {
                toFrameOf(&local, toTarget, *reinterpret_cast<const sMatrix*>(&self->mpTurretNode->mRight));
            } else {
                f32 facingZ = ownerOf(self)->getBody()->mTransform[2][2];
                f32 facingX = ownerOf(self)->getBody()->mTransform[2][0];
                f32 heading = atan2(facingX, facingZ);
                psCopyVec4(&local, &toTarget);
                f32 s = sin(-heading);
                f32 c = cos(-heading);
                turnXZ(local, s, c);
            }
            sVector2 flat;
            flat.x = local.x;
            flat.y = local.z;
            f32 rise = atan2(local.y, sqrtOf(flat.x * flat.x + flat.y * flat.y));
            f32 pitch = -rise;
            if (pitch < self->mpType->MinBarrelAngle || pitch > self->mpType->MaxBarrelAngle) {
                return false;
            }
        }
    }
    return true;
}

extern "C" bool weaponCopyNodeMatrix(cWeapon* self, cMatrix4x4* out) {
    if (self->mpBarrelNode) {
        psCopyMtx44(out, &self->mpNode->mRight);
        return true;
    }
    return false;
}

extern "C" void weaponPickRandomBarrelTurretAngles(cWeapon* self) {
    f32 pick;
    if (self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
        pick = randomFloatBelow(0.25f);
    } else {
        pick = 0.5f + randomFloatBelow(0.25f) - 0.125f;
    }
    self->mIdleBarrelAngle = pick * self->mpType->MinBarrelAngle + (1.0f - pick) * self->mpType->MaxBarrelAngle;
    pick = 0.5f + randomFloatBelow(0.25f) - 0.125f;
    self->mIdleTurretAngle = pick * self->mpType->MinTurretAngle + (1.0f - pick) * self->mpType->MaxTurretAngle;
    f32 time = gGameTime;
    self->mIdleAimTime = 5.0f + time + randomFloatBelow(5.0f);
}

// true when both are within a degree, else the owner's mFlags 0x20000 is set
extern "C" bool weaponTurnTurretAndBarrelToAngles(cWeapon* self, f32 barrelAngle, f32 turretAngle) {
    f32 remaining = 0.0f;
    if ((self->mpType->Flags & 8) && self->mpTurretNode) {
        if (ownerOf(self)->isKindOf(&cSurfaceVehicle::sClass) && self == currentWeapon(ownerOf(self))) {
            f32 facingZ = ownerOf(self)->getBody()->mTransform[2][2];
            f32 facingX = ownerOf(self)->getBody()->mTransform[2][0];
            f32 facing = atan2(facingX, facingZ);
            self->mTurretAimAngle = facing + turretAngle;
            steerRequestTurretAim(static_cast<cSurfaceVehicle*>(ownerOf(self))->getSurfaceController(), self->mTurretAimAngle, barrelAngle);
        }
        f32 dt = gFrameTime;
        f32 slew = 0.5f * self->mpType->TurretSlewRate;
        f32 rate = clampByOdInPlace(slew, -1.0471976f, 1.0471976f);
        f32 step = rate * dt;
        f32 turned = turnYawToward(&self->mpTurretNode->mRotation, turretAngle, self->mpType->MinTurretAngle, self->mpType->MaxTurretAngle, step);
        remaining += __fabsf(wrapAngleSigned(turned - turretAngle));
    }
    if ((self->mpType->Flags & 0x10) && self->mpBarrelNode) {
        f32 dt = gFrameTime;
        f32 slew = 0.5f * self->mpType->BarrelSlewRate;
        f32 rate = clampByOdInPlace(slew, -0.2617994f, 0.2617994f);
        f32 step = rate * dt;
        f32 turned = turnPitchToward(&self->mpBarrelNode->mRotation, barrelAngle, step);
        self->mFlags |= 0x800;
        remaining += __fabsf(wrapAngleSigned(turned - barrelAngle));
    }
    if (remaining < 0.017453292f) {
        return true;
    }
    ownerOf(self)->mFlags |= 0x20000;
    return false;
}

extern "C" bool weaponCalcLobAngleToPoint(cWeapon* self, const sVector4* to, f32* angle) {
    f32 speed = vecLength(&self->mLaunchVec);
    return weaponCalcLobAngle(self, &self->mpBarrelNode->mPosition, to, &speed, angle, self->mMaxRange, self->mbHighLob);
}

static inline f32 lobDiscriminant(f32 reachSquared, f32 gravity, f32 gravitySquared, f32 speedSquared, const sVector4& delta) {
    return reachSquared - gravitySquared * (reachSquared * reachSquared) / (speedSquared * speedSquared) +
           2.0f * gravity * reachSquared * (f32)delta.y / speedSquared;
}

// pi/4 when there is no solution; true when the barrel can take it; 'range' is not read
extern "C" bool weaponCalcLobAngle(cWeapon* self, const sVector4* from, const sVector4* to, f32* speed, f32* angle, f32 range, u32 high) {
    f32 gravitySquared;
    f32 gravity;
    *angle = 0.7853982f;
    if (*speed) {
        f32 speedSquared = *speed * *speed;
        sVector4 flat;
        sVector4 delta;
        psSubVec3(&delta, to, from);
        delta.w = to->w;
        flat.x = delta.x;
        flat.y = 0.0f;
        flat.z = delta.z;
        flat.w = delta.w;
        f32 reachSquared = psLengthSq3(&flat);
        gravity = gGravity;
        gravitySquared = gravity * gravity;
        f32 discriminant = lobDiscriminant(reachSquared, gravity, gravitySquared, speedSquared, delta);
        if (discriminant > 0.0f) {
            if (high == 0) {
                *angle = atan(speedSquared * ((-psSqrtNewton(reachSquared) + psSqrtNewton(discriminant)) / (gravity * reachSquared)));
            } else {
                *angle = atan(speedSquared * ((-psSqrtNewton(reachSquared) - psSqrtNewton(discriminant)) / (gravity * reachSquared)));
            }
            f32 pitch = -*angle;
            if (pitch >= self->mpType->MinBarrelAngle && pitch <= self->mpType->MaxBarrelAngle) {
                return true;
            }
        }
    }
    return false;
}

// the first aim test's result (mbAdvanceFrame) is still current for 'target'
extern "C" bool weaponIsFirstResultFresh(cWeapon* self, cWorldObject* target) {
    if (gameGetTimeSeconds() < self->mMuzzleShotClearUntil && self->mpMuzzleShotTarget == (u32)target) {
        return true;
    }
    return false;
}

// keeps the first aim test's result 'flag' for 'target' for a quarter second
extern "C" void weaponStoreFirstResult(cWeapon* self, int flag, cWorldObject* target) {
    f32 time = gameGetTimeSeconds();
    f32 expiry = time + kMuzzleShotClearDelay;
    self->mbMuzzleShotClear = flag;
    self->mpMuzzleShotTarget = (u32)target;
    self->mMuzzleShotClearUntil = expiry;
}

// the same for the second aim test (mbShotClear, mpShotClearTarget, mShotClearUntil)
extern "C" bool weaponIsSecondResultFresh(cWeapon* self, cWorldObject* target) {
    if (gameGetTimeSeconds() < self->mShotClearUntil && self->mpShotClearTarget == (u32)target) {
        return true;
    }
    return false;
}

extern "C" void weaponStoreSecondResult(cWeapon* self, int flag, cWorldObject* target) {
    f32 time = gameGetTimeSeconds();
    f32 expiry = time + kMuzzleShotClearDelay;
    self->mbShotClear = flag;
    self->mpShotClearTarget = (u32)target;
    self->mShotClearUntil = expiry;
}

// the high lob only when the flat one is blocked and pi/4 - the flat elevation > 2 degrees (mbHighLob = 1)
extern "C" int weaponIsShotPathClear(cWeapon* self, cWorldObject* target, sSegment* segment) {
    if (target) {
        if (!(self->mpType->Flags & 0x200)) {
            sProjectileBase* bullet = self->mpType->BulletType;
            if (bullet && (bullet->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY)) {
                f32 angle = 0.0f;
                int clear = weaponIsLobPathClear(self, target, segment, 0, &angle);
                if (clear) {
                    self->mbHighLob = 0;
                } else if (0.7853982f - angle > 0.034906585f) {
                    clear = weaponIsLobPathClear(self, target, segment, 1, &angle);
                    self->mbHighLob = 1;
                }
                return clear;
            } else {
                return weaponIsSegmentUnobstructed(self, target, segment);
            }
        } else {
            return 1;
        }
    } else {
        return 0;
    }
}

// The query block that the world's object query hands its callback (cWorldObject's, file-local there too)
struct sObstructionQuery {
    sObstructionQuery() {
        u32* p = (u32*)this;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *(f32*)p++ = 1000000.0f;
        *p++ = 0;
        *p++ = 0;
        f32* d = &mHitPoint.x;
        *d++ = gOrigin.x;
        const f32* s = &gOrigin.y;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        mFlag = 0;
    }

  cWorldObject* mpHit;
  cWorldObject* mpIgnoreA;
  cWorldObject* mpIgnoreB;
  u32 mpIgnoreC;
  f32 mBestDistance;
  const sSegment* mpSegment;
  void* mpContact;
  u32 mHitEntry;
  sVector4 mHitPoint;
  bool mFlag;
};

extern "C" bool weaponIsSegmentUnobstructed(cWeapon* self, cWorldObject* ignore, const sSegment* __restrict segment) {
    cGroundProbe probe;
    if (worldIntersectSegment(gWorld, segment, &probe.mHit)) {
        return false;
    } else {
        sObstructionQuery query;
        u8 scratch[0x40];
        cWorldObject** slot = &query.mpHit;
        *slot++ = ignore;
        *slot++ = (cWorldObject*)self->mpOwner;
        *slot++ = (cWorldObject*)self->mpOwner;
        *(u32*)slot++ = 0;
        const sVector4* end = &segment->mEnd;
        sVector4 diff = psSub3Pairs(end[-1], *end);
        *(f32*)slot++ = psLengthSq3(&diff);
        *(const sSegment**)slot++ = segment;
        *(void**)slot++ = scratch;
        psCopyVec4HiSplit(&query.mHitPoint, end);
        query.mFlag = true;
        u32 mask;
        if (self->mpType->BulletType) {
            mask = self->mpType->BulletType->mCollideWith;
        } else {
            mask = 0x400008;
        }
        mask |= unitGetAllegianceKinds((cOrderUnit*)self->mpOwner, 1);
        worldQueryTreesSegment(gWorld, &segment->mStart, mask, (int (*)(void*, void*))worldQueryKeepNearestByEntryDistance, &query, 3);
        if (query.mpHit && query.mpHit != ignore) {
            return false;
        }
        return true;
    }
}

// first half to the midpoint of origin and the aim point (raised by the lob's rise), second half on to the aim point
extern "C" int weaponIsLobPathClear(cWeapon* self, cWorldObject* target, sSegment* origin, int high, f32* angle) {
    sVector4 aim;
    weaponLeadTargetAimPoint(self, target, &aim, 0);
    *angle = 0.0f;
    f32 speed = vecLength(&self->mLaunchVec);
    if (!weaponCalcLobAngle(self, &self->mpBarrelNode->mPosition, &aim, &speed, angle, self->mMaxRange, high)) {
        return 0;
    }
    f32 gravity = gGravity;
    f32 horizontalSpeed = speed * mathSine(*angle);
    f32 rise = 0.5f * -(horizontalSpeed * horizontalSpeed) / gravity;
    sVector4 middle = scaledBy(psAdd3(origin->mStart, aim), 0.5f);
    middle.y = origin->mStart.y + rise;
    sSegment half;
    psCopyVec4Pairs(half.mStart, &origin->mStart);
    psCopyVec4(&half.mEnd, &middle);
    bool clear = true;
    clear &= weaponIsSegmentUnobstructed(self, target, &half);
    if (!clear) {
        return 0;
    }
    psCopyVec4Pairs(half.mStart, &middle);
    psCopyVec4(&half.mEnd, &aim);
    half.mEnd.y += 1.0f;
    clear &= weaponIsSegmentUnobstructed(self, target, &half);
    return clear;
}

// with a muzzle matrix, along its direction as far as the target; without, from the node to the target's aim point
extern "C" int weaponCanHitTarget(cWeapon* self, cWorldObject* target, const sMatrix* muzzle, int useMuzzle) {
    if (target && self->mpNode) {
        gameGetTimeSeconds();
        if (self->mpType->Flags & 0x200) {
            return 1;
        }
        sSegment segment;
        int clear;
        if (muzzle) {
            if (weaponIsFirstResultFresh(self, target)) {
                return self->mbMuzzleShotClear;
            }
            if (useMuzzle) {
                psCopyVec4(&segment.mStart, &muzzle->mRow[3]);
            } else if (self->mpNode->mpChild) {
                psCopyVec4(&segment.mStart, &self->mpNode->mpChild->mPosition);
            } else {
                psCopyVec4(&segment.mStart, &self->mpNode->mPosition);
            }
            sVector4 delta = psSub3(*reinterpret_cast<const sVector4*>(target->getBody()->mTransform[3]), muzzle->mRow[3]);
            f32 distance = vecLength(&delta);
            psCopyVec4HiSplit(&segment.mEnd, &segment.mStart);
            sVector4 along = psScale4(muzzle->mRow[2], distance);
            psAddVec3(&segment.mEnd, &segment.mEnd, &along);
            clear = weaponIsShotPathClear(self, target, &segment);
            weaponStoreFirstResult(self, clear, target);
        } else {
            if (weaponIsSecondResultFresh(self, target)) {
                return self->mbShotClear;
            }
            psCopyVec4(&segment.mStart, &self->mpNode->mPosition);
            int known;
            if (bulletFallsAtEndOfLife(self->mpType->BulletType) || weaponIsBulletBallistic(self)) {
                known = target->getAimPoint(&segment.mEnd, (cAttachedWeapon*)self, 0);
            } else {
                known = weaponLeadTargetAimPoint(self, target, &segment.mEnd, 0);
            }
            if (!known) {
                psCopyVec4(&segment.mEnd, target->getRenderable()->getModel()->mWorldEntry);
            }
            clear = weaponIsShotPathClear(self, target, &segment);
            weaponStoreSecondResult(self, clear, target);
        }
        return clear;
    }
    return 0;
}

extern "C" f32 weaponCalcRangeBonusFactor(cWeapon* self, f32 range) {
    sWeaponBase* type = self->mpType;
    f32 low = type->OptimumRange - type->OptimumRangeSpread;
    f32 high = type->OptimumRange + type->OptimumRangeSpread;
    if (range > low && range < high) {
        f32 closeness;
        if (range > type->OptimumRange) {
            closeness = (high - range) / type->OptimumRangeSpread;
        } else {
            closeness = (range - low) / type->OptimumRangeSpread;
        }
        f32 percent = closeness * type->OptimumRangeBonus;
        f32 bonus = 0.01f * percent;
        bonus += 1.0f;
        return bonus;
    }
    return 1.0f;
}

// the advanced kinds pick the class, the others the plain weapon
extern "C" cWeapon* weaponCreateFromType(sWeaponBase* type, cReflect* owner, sTreeNode* node, sTreeNode* parent) {
    cWeapon* weapon = 0;
    if (type) {
        switch (type->getAdvancedWeaponType()) {
        case 1:
            weapon = new (gLevelTag, 0) cBazookaWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 2:
            weapon = new (gLevelTag, 0) cFlamethrowerWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 3:
            weapon = new (gLevelTag, 0) cMortarWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 4:
            weapon = new (gLevelTag, 0) cMissileWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 5:
            weapon = new (gLevelTag, 0) cShotgunWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 6:
            weapon = new (gLevelTag, 0) cChaingunWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        case 7:
            weapon = new (gLevelTag, 0) cRifleWeapon((cAdvancedWeaponBase*)type, owner, node, parent);
            break;
        default:
            weapon = new (gLevelTag, 0) cWeapon(type, owner, node, parent);
            break;
        }
    }
    return weapon;
}

bool cWeapon::isAdvancedWeapon() {
    return false;
}

// along z, the speed whose lob under the gravity constant reaches 'range'
extern "C" void weaponCalcLaunchVecForRange(sVector4* out, f32 range) {
    out->x = 0.0f;
    out->y = 0.0f;
    f32 gravity = gGravity;
    out->z = psSqrtNewton(__fabsf(range * gravity));
}

extern "C" u8 weaponIsAiming(cWeapon* self) {
    return self->mbAiming;
}

extern "C" void weaponSetAiming(cWeapon* self, u8 value) {
    self->mbAiming = value;
}

// the player's input (a player controls the weapon) or 0
bool cWeapon::wantsToFire(sWeaponPlayer* player) {
    if (player) {
        return controllerIsFiring(player);
    }
    return false;
}

extern "C" bool weaponIsBulletBallistic(cWeapon* self) {
    return (self->mpType->BulletType->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) != 0;
}

// the type's eWeaponEffectiveness against target class 'kind'
static inline int effectivenessAgainst(cWeapon* self, u8 kind) {
    return (&self->mpType->AgainstStratofortress)[kind];
}

extern "C" int weaponGetEffectivenessAgainstKind(cWeapon* self, u8 kind) {
    return effectivenessAgainst(self, kind);
}

extern "C" int weaponGetEffectivenessAgainstTarget(cWeapon* self, cUnit* target) {
    if (target) {
        return effectivenessAgainst(self, target->getTargetGroupType((cWorldObject*)self->mpOwner));
    }
    return 0;
}

extern "C" int weaponIsEffectiveAgainstTarget(cWeapon* self, cUnit* target) {
    if (target) {
        if (effectivenessAgainst(self, target->getTargetGroupType((cWorldObject*)self->mpOwner)) > 0) {
            return 1;
        }
    }
    return 0;
}

// the id of the object at a node (+0x10, sNodeOwner +0x150): 0x1F marks a node without a muzzle
static inline u16 nodeOwnerId(const cModelNode* node) {
    return static_cast<const sNodeOwner*>(node->mpPolynode)->mId;
}

extern "C" void weaponSelectFirstChildNode(cWeapon* self) {
    self->mpNode = 0;
    cModelNode* node = self->mpBarrelNode->mpChild;
    while (node && nodeOwnerId(node) == 0x1F) {
        node = node->mpNext;
    }
    if (node && nodeOwnerId(node) != 0x1F) {
        self->mpNode = node;
    }
    if (!self->mpNode) {
        self->mpNode = self->mpBarrelNode;
    }
}

extern "C" void weaponSelectNextSiblingNode(cWeapon* self) {
    cModelNode* node = self->mpNode;
    if (!node) {
        return;
    }
    do {
        node = node->mpNext;
    } while (node && (!node->mpPolynode || static_cast<const sNodeOwner*>(node->mpPolynode)->mId == 0x1F));
    self->mpNode = node;

}

extern "C" void weaponAdvanceMuzzleNode(cWeapon* self) {
    cModelNode* node = self->mpNode;
    if (node) {
        do {
            node = node->mpNext;
        } while (node && nodeOwnerId(node) == 0x1F);
    }
    if (!node) {
        weaponSelectFirstChildNode(self);
    } else {
        self->mpNode = node;
    }
}

static inline bool isZero3(const sVector4& v) {
    if (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f) {
        return true;
    }
    return false;
}

// toward 'direction' when there is no target, or an aircraft's bullet is guided
extern "C" void weaponAimMatrixAtTarget(cWeapon* self, const sVector4* direction, cObjectId* target) {
    if (ownerOf(self)->isKindOf(&cCharacter::sClass)) {
        cAnimatedModel* model = ownerOf(self)->getModel();
        u32 animating = model->mFlags & 0x3C;
        u32 topBit = static_cast<cCharacter*>(ownerOf(self))->mCharacterFlags >> 31;
        if (animating && topBit) {
            psCopyMtx44(&self->mMatrix, &self->mpNode->mRight);
        } else {
            model = ownerOf(self)->getModel();
            psCopyMtx44(&self->mMatrix, model->mMatrix);
            psCopyVec4(self->mMatrix.m[3], model->mWorldEntry);
            self->mMatrix.m[3][1] += 0.5f * model->mBoundingRadius;
            self->mMatrix.m[3][3] = 1.0f;
        }
    } else {
        psCopyMtx44(&self->mMatrix, &self->mpNode->mRight);
    }
    if ((s32)target->mValue != gNoObject[0] &&
        !(ownerOf(self)->isKindOf(&cAirVehicle::sClass) && bulletFallsAtEndOfLife(self->mpType->BulletType))) {
        cObjectHeader* found = cReflectionManager::get().findObject(*target);
        cWorldObject* object;
        if (found) {
            object = static_cast<cWorldObject*>(found);
        } else {
            object = 0;
        }
        sVector4 aimPoint;
        weaponLeadTargetAimPoint(self, object, &aimPoint, 1);
        sVector4 toAim = psSub3(aimPoint, *self->getPosition());
        if (!isZero3(toAim)) {
            matrixBuildRightUpForward(reinterpret_cast<sVector4*>(&self->mMatrix), &toAim);
        }
    } else {
        if (!isZero3(*direction)) {
            matrixBuildRightUpForward(reinterpret_cast<sVector4*>(&self->mMatrix), direction);
        }
    }
}

// the distance (to the target's model hit, when nearer) against the reticule limits, else the reach (speed x life; a lob when ballistic)
extern "C" bool weaponCanReachTarget(cWeapon* self, cWorldObject* target) {
    sProjectileBase* bullet = self->mpType->BulletType;
    f32* entry = 0;
    sSegment ray;
    psCopyVec4(&ray.mStart, &self->mpBarrelNode->mPosition);
    psCopyVec4(&ray.mEnd, &target->mPosition);
    cAnimatedModel* model = target->getModel();
    if (model) {
        entry = model->mWorldEntry;
    }
    sVector4 hit = gOrigin;
    bool touched = target->getHitTestInterface()->hitsSegment(&ray, entry, true, &hit);
    f32 hitDistance = length3(&psSub3Pairs(self->mpBarrelNode->mPosition, hit));
    f32 targetDistance = length3(&psSub3(self->mpBarrelNode->mPosition, target->mPosition));
    f32 distance;
    if (touched && hitDistance < targetDistance) {
        distance = hitDistance;
    } else {
        distance = targetDistance;
    }
    distance = maxDifference(distance, 0.0f);
    f32 distanceSquared = distance * distance;
    if (bullet->mObjFlags & sProjectileBase::BULLETFLAG_DEPTHTRIGGER) {
        f32 low = self->mpType->mMinReticuleRangeHint >= 0.0f ? self->mpType->mMinReticuleRangeHint : self->mpType->MinRange;
        f32 high = self->mpType->mMaxReticuleRangeHint >= 0.0f ? self->mpType->mMaxReticuleRangeHint : self->mpType->MaxRange;
        f32 lowSquared = low * low;
        f32 highSquared = high * high;
        if (distanceSquared > lowSquared && distanceSquared < highSquared) {
            return true;
        }
        return false;
    }
    if (self->mpType->mMinReticuleRangeHint >= 0.0f && distanceSquared < self->mpType->mMinReticuleRangeHint * self->mpType->mMinReticuleRangeHint) {
        return false;
    }
    if (self->mpType->mMaxReticuleRangeHint >= 0.0f) {
        return !(distanceSquared > self->mpType->mMaxReticuleRangeHint * self->mpType->mMaxReticuleRangeHint);
    }
    if (bullet->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
        f32 angle;
        return weaponCalcLobAngleToPoint(self, &target->mPosition, &angle);
    }
    sVector4 offset = psSub3Pairs(self->mpBarrelNode->mPosition, target->mPosition);
    f32 range = psSqrtNewton(distanceSquared);
    if (range) {
        f32 launchSpeed = vecLength(&self->mLaunchVec);
        f32 reach = launchSpeed * bullet->mMaxLifeTime;
        if (bullet->mAccel > 0.0f) {
            reach += bullet->mThrustDistance;
        }
        if (reach >= range) {
            return true;
        }
        if (bullet->mObjFlags & sProjectileBase::BULLETFLAG_FALLATENDOFLIFE) {
            if (range > 1e-6f) {
                f32 inverse = 1.0f / range;
                offset.x *= inverse;
                offset.y *= inverse;
                offset.z *= inverse;
            } else {
                offset.z = 0.0f;
                offset.y = 0.0f;
                offset.x = 0.0f;
            }
            sVector4 along = psScale4XyFirst(offset, reach);
            f32 rise = along.y - target->mPosition.y;
            if (rise > 0.0f) {
                f32 lift = rise * (kFallingShotRiseReach * launchSpeed);
                if (reach + lift >= range) {
                    return true;
                }
            }
        }
        return false;
    }
    return true;
}

// rotation of y and z about the x axis
static inline void rotateAboutX(sVector4* v, f32 angle) {
    f32 y, z;
    f32 s = sin(angle);
    f32 c = cos(angle);
    y = v->y;
    z = v->z;
    v->y = c * y - s * z;
    v->z = s * y + c * z;
}

// the y and z rows of a matrix turned about the x axis (w 0); matrixRotateX is its out-of-line copy
static inline void rotateRowsAboutX(sVector4* rows, f32 angle) {
    f32 s = sin(angle);
    f32 c = cos(angle);
    f32 yx = rows[1].x, yy = rows[1].y, yz = rows[1].z;
    f32 zx = rows[2].x, zy = rows[2].y, zz = rows[2].z;
    // row 1 = z * s fused onto the rounded y * c; row 2 = rounded z * c minus rounded y * s
    rows[1].x = zx * s + yx * c;
    rows[1].y = zy * s + yy * c;
    rows[1].z = zz * s + yz * c;
    rows[1].w = 0.0f;
    f32 zcx = zx * c;
    f32 zcy = zy * c;
    f32 zcz = zz * c;
    f32 ysx = yx * s;
    f32 ysy = yy * s;
    f32 ysz = yz * s;
    rows[2].x = zcx - ysx;
    rows[2].y = zcy - ysy;
    rows[2].z = zcz - ysz;
    rows[2].w = 0.0f;
}

// makes the shot of a fire order (no ammunition used, no aim of its own): the next one may come TimeBetweenBullets
// after the last (mLastShotTime); each muzzle (all of them with Flags 4) gets its shot, the effects follow the last, the muzzle moves on
void cWeapon::fireAtTarget(cObjectId target) {
    f32 now = gameGetTimeSeconds();
    if (now > mLastShotTime + mpType->TimeBetweenBullets) {
        mLastShotTime = now;
        cProjectile* shot = 0;
        if (mpType->Flags & 4) {
            for (weaponSelectFirstChildNode(this); mpNode; weaponSelectNextSiblingNode(this)) {
                cObjectId aimed = target;
                weaponAimMatrixAtTarget(this, &gZeroVector4, &aimed);
                cObjectId made = target;
                shot = weaponCreateScatteredShot(this, &made);
            }
        } else {
            if (!mpNode) {
                weaponSelectFirstChildNode(this);
            }
            cObjectId aimed = target;
            weaponAimMatrixAtTarget(this, &gZeroVector4, &aimed);
            cObjectId made = target;
            shot = weaponCreateScatteredShot(this, &made);
        }
        if (shot) {
            startShotEffect(this);
            putMuzzleLight(this);
            if (mpSoundPlayer) {
                bool distant = true;
                cWeapon* current = currentWeapon(ownerOf(this));
                if (mpOwner && mpOwner->mpPlayer && current == this && ((sWeaponPlayer*)mpOwner->mpPlayer)->mpUnit) {
                    distant = false;
                }
                mpSoundPlayer->fire(this, (const sVector4*)mpOwner->getBody()->mTransform[3], distant);
            }
            mLastShotId = shot->mId;
        }
        weaponAdvanceMuzzleNode(this);
    }
}

static inline void vectorTurnX(sVector4* v, f32 angle) {
    rotateAboutX(v, angle);
}
static inline void vectorTurnY(sVector4* v, f32 angle) {
    rotateAboutY(v, angle);
}

// weaponCreateProjectile without the aim. The scatter turns the shot's matrix and its velocity about x, then y
extern "C" cProjectile* weaponCreateScatteredShot(cWeapon* self, cObjectId* __restrict target) {
    f32 angleY;
    cObjectId targetCopy;
    cObjectId ownerId;
    ownerId.mValue = self->mpOwner->mId;
    targetCopy.mValue = target->mValue;
    cProjectile* shot = projectileCreate(self->mpType->BulletType, &self->mMatrix, &targetCopy, &ownerId, 0, self);
    if (shot) {
        if (self->isAdvancedWeapon()) {
            projectileSetPowerFromWeapon(shot, self);
        }
        shot->mFlag18B = 1;
        projectileGetPower(shot)->mDamageFactor = 0.0f;
        sVector4 direction = self->mLaunchVec;
        turnDirection(&direction, &direction, shot->getBody()->mTransform);
        psCopyVec4HiFirst(&shot->mVelocity, &direction);
        psCopyVec4HiFirst(&shot->mTargetPoint, &gZeroVector4);
        f32 scatter = self->mpType->ScatterAngle;
        if (scatter) {
            psCopyVec4(&direction, shot->getVelocity());
            f32 angleX = randomFloatBelow(scatter) - 0.5f * scatter;
            psMatrixRotateX(shot->getBody()->mTransform, angleX);
            vectorTurnX(&direction, angleX);
            angleY = randomFloatBelow(scatter) - 0.5f * scatter;
            turnAboutY(shot->getBody()->mTransform, angleY);
            vectorTurnY(&direction, angleY);
            psCopyVec4HiFirst(&shot->mVelocity, &direction);
        }
    }
    return shot;
}

// the sound set's launch sound (+0x14)
void* cWeapon::getLaunchSound() {
    return mpSoundPlayer->mpSet->mLaunchSoundBase;
}

// its distant launch sound (+0x50)
void* cWeapon::getDistantLaunchSound() {
    return mpSoundPlayer->mpSet->mDistantLaunchSoundBase;
}

// cObjectIdRef's converting constructor, as the C callers here use it
extern "C" cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id) {
    out->mValue = *id;
    return out;
}

extern "C" f32 mathClamp(f32 x, f32 low, f32 high) {
    return clampBySelects(x, low, high);
}

extern "C" f32 mathMin(f32 a, f32 b) {
    return minDifference(a, b);
}

extern "C" sVector4 vec4Make(f32 x, f32 y, f32 z, f32 w) {
    return sVector4(x, y, z, w);
}

extern "C" f32 vec3Length(const sVector4* v) {
    return psSqrtNewton(psLengthSq3(v));
}

extern "C" sVector4 vec4ScaleInto(const sVector4& v, f32 scale) {
    sVector4 result;
    sVector4 scaled;
    psScaleVec4(&scaled, &v, scale);
    result = scaled;
    return result;
}

extern "C" sVector4* vectorRotateX(sVector4* v, f32 angle) {
    rotateAboutX(v, angle);
    return v;
}

extern "C" sVector4* vectorRotateY(sVector4* v, f32 angle) {
    rotateAboutY(v, angle);
    return v;
}

extern "C" void vec4ScaleInPlace(sVector4* v, f32 scale) {
    psScaleVec4(v, v, scale);
}

extern "C" sWeaponBase* weaponGetType(cWeapon* self) {
    return self->mpType;
}

extern "C" u32 weaponIsHighLob(cWeapon* self) {
    return self->mbHighLob;
}

bool cWeapon::hasCharge() {
    return false;
}

void cWeapon::interruptFiring() {
}

bool cWeapon::isReloading() {
    return (mFlags & 0x40) != 0;
}

extern "C" cReflect* objectFindById(const cObjectId* id) {
    cObjectHeader* found = cReflectionManager::get().findObject(*id);
    if (found) {
        return static_cast<cReflect*>(found);
    }
    return 0;
}

extern "C" void objectGetId(cObjectId* out, const cUnit* owner) {
    out->mValue = owner->mId;
}

// cProjectile's velocity (also through its inner interface)
const sVector4* cProjectile::getVelocity() {
    return &mVelocity;
}

extern "C" void projectileSetVelocity(cProjectile* shot, const sVector4* velocity) {
    psCopyVec4(&shot->mVelocity, velocity);
}

extern "C" void projectileSetTargetPoint(cProjectile* shot, const sVector4* value) {
    psCopyVec4(&shot->mTargetPoint, value);
}

// callers in several units pass bodies and units alike, so no member
extern "C" sMatrix* objectGetMatrix(void* object) {
    return reinterpret_cast<sMatrix*>(reinterpret_cast<u8*>(object) + 0x30);
}

extern "C" sWeaponPlayer* unitGetPlayer(cUnit* owner) {
    return (sWeaponPlayer*)owner->mpPlayer;
}

extern "C" const cClassDescriptor* airVehicleGetClassDescriptor() {
    return &cAirVehicle::sClass;
}

extern "C" sVector4* playerGetAimPoint(sWeaponPlayer* player) {
    return &player->mAimPosition;
}

extern "C" f32 mathSinFloat(f32 angle) {
    return sin(angle);
}

extern "C" f32 mathCosFloat(f32 angle) {
    return cos(angle);
}

extern "C" f32 mathAtan2Float(f32 y, f32 x) {
    return atan2(y, x);
}

// rows 0 and 2 of m turned about y: row 2 = row 2 * c + row 0 * s, row 0 = row 0 * c - row 2 * s, w 0
extern "C" void matrixTransformDirection(const sVector4* v, const sMatrix* matrix, sVector4* out) {
    psXformDir(out, v, matrix);
}

// psMatrixRotateX's body as a function of its own
extern "C" void matrixRotateX(register sMatrix* matrix, f32 angle) {
    register f32 sine, cosine, axy, azw, bxy, bzw;
    sine = sin(angle);
    cosine = cos(angle);
    register f32* ax = (f32*)matrix + 4;
    register f32* az = (f32*)matrix + 6;
    register f32* bx = (f32*)matrix + 8;
    register f32* bz = (f32*)matrix + 10;
    PS_LOAD_PAIR_INTO(axy, ax);
    PS_LOAD_PAIR_INTO(azw, az);
    PS_LOAD_PAIR_INTO(bxy, bx);
    PS_LOAD_PAIR_INTO(bzw, bz);
    psTurnRowsX(matrix, sine, cosine, axy, azw, bxy, bzw);
}

extern "C" void matrixRotateY(sMatrix* matrix, f32 angle) {
    psMatrixRotateY(matrix, angle);
}

// toFrameOf written out flat
extern "C" void matrixInverseTransformDirection(const sVector4* v, const sMatrix* matrix, sVector4* out) {
    sVector4 inverse[4];
    transposeRows(inverse, *matrix);
    psXformDirWAfter(&inverse[3], &matrix->mRow[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
    psXformDirWAfterHigh(out, v, inverse);
}

extern "C" const cClassDescriptor* characterGetClassDescriptor() {
    return &cCharacter::sClass;
}

extern "C" u32 characterIsModelPlaced(cCharacter* character) {
    return character->mCharacterFlags >> 31;
}

extern "C" f32 gameGetFrameTime() {
    return gFrameTime;
}

extern "C" const cClassDescriptor* surfaceVehicleGetClassDescriptor() {
    return &cSurfaceVehicle::sClass;
}

extern "C" void surfaceVehicleSetBarrelAimAngle(cSurfaceVehicle* vehicle, f32 value) {
    vehicle->mBarrelAimAngle = value;
}

extern "C" void vector2Set(sVector2* out, f32 x, f32 y) {
    out->x = x;
    out->y = y;
}

extern "C" f32 vector2Length(const sVector2* v) {
    f32 lengthSq = v->x * v->x + v->y * v->y;
    return psSqrtNewton(lengthSq);
}

extern "C" int modelGetFlags(cAnimatedModel* model) {
    return model->mFlags;
}

extern "C" sVector4* modelGetBoundingSphere(cAnimatedModel* model) {
    return reinterpret_cast<sVector4*>(model->mWorldEntry);
}

// ---- static initialiser: the flags and enum types, sWeaponBase's name, descriptor, groups and properties ----

inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define WEAPON_FLAG(flag) cFlagValue(#flag, flag)
#define WEAPON_EFFECTIVENESS(value) cEnumValue(#value, value)

static cFlagsDescriptor sWeaponBaseFlag("eWeaponBaseFlag",
    WEAPON_FLAG(sWeaponBase::WEPFLAG_FIREBARRELGRANDCHILDREN) | WEAPON_FLAG(sWeaponBase::WEPFLAG_FIREFROMBARRELCHILDREN)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_MULTIBARRELFIRE) | WEAPON_FLAG(sWeaponBase::WEPFLAG_YROTATETURRET)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_XROTATEBARREL) | WEAPON_FLAG(sWeaponBase::WEPFLAG_NOPARENTVEL)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_INFINITEAMMO) | WEAPON_FLAG(sWeaponBase::WEPFLAG_SHOTLEAD)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_HUMAN_WEAPON) | WEAPON_FLAG(sWeaponBase::WEPFLAG_IGNORE_LOS)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_NEVER_ATTACK_IF_INEFFECTIVE) | WEAPON_FLAG(sWeaponBase::WEPFLAG_INSTANT)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_CAN_DRIVE_ATTACK_ACTIONS) | WEAPON_FLAG(sWeaponBase::WEPFLAG_USE_AIM_ASSIST)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_BALLISTIC_HIGH_LOW) | WEAPON_FLAG(sWeaponBase::WEPFLAG_AI_SCATTER_ONLY)
    | WEAPON_FLAG(sWeaponBase::WEPFLAG_FIRE_ALL_IN_SEQUENCE));

static cEnumDescriptor sWeaponEffectiveness("eWeaponEffectiveness",
    WEAPON_EFFECTIVENESS(WE_INEFFECTIVE) | WEAPON_EFFECTIVENESS(WE_POOR) | WEAPON_EFFECTIVENESS(WE_AVERAGE)
    | WEAPON_EFFECTIVENESS(WE_GOOD) | WEAPON_EFFECTIVENESS(WE_PERFECT));

// the base type list names sProjectileBase
REFLECT_STATICS(sWeaponBase, cBase, sWeaponBase::create, cTypeLink("sProjectileBase"))

#define WEAPON_PROPERTY(DefClass, TypeName, Member) REFLECT_PROPERTY(DefClass, sWeaponBase, TypeName, Member, 1, 4)

REFLECT_REGISTRAR(cWeaponBaseRegistrar, sWeaponBaseRegistrar)

inline cWeaponBaseRegistrar::cWeaponBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, sWeaponBase, "sProjectileBase", BulletType, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sWeaponBase, "sUInt32", Flags, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, sWeaponBase, "sVector4", LaunchVec, 1, 16);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mPreferentialBias, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eBoolean", mUsesAlternatePowerBar, 1, 4);
    static cPropertyGroup sTargetting(cFxString("Targetting"), cFxStringBuf("Targetting"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sWeaponBase, "sUInt32", PreferredTargetType, 1, 4);
    static cPropertyGroupEnd sTargettingEnd;
    static cPropertyGroup sEffectiveness(cFxString("WeaponEffectiveness"), cFxStringBuf("Weapon Effectiveness"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstStratofortress, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstBomber, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstTransport, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstGunship, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstFighter, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstBattleStation, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstAnitAir, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstArtilliery, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstHeavyTank, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstLightTank, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstHeavyTransport, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstLightTransport, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstRecon, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetShotGun, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetAntiAir, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetGrenade, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetFlamer, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetAntiArmour, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstVetHMG, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstGrunt, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstBuilding, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstBattleship, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstFrigate, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstSubmarine, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstGunboat, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstDreadnaught, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstTroopInCover, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, sWeaponBase, "eWeaponEffectiveness", AgainstTroopInCapturePoint, 1, 4);
    static cPropertyGroupEnd sEffectivenessEnd;
    static cPropertyGroup sRateOfFire(cFxString("RateofFire"), cFxStringBuf("Rate of fire"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", TimeBetweenBullets, 1, 4);
    REFLECT_PROPERTY(cSUInt16PropertyDef, sWeaponBase, "sUInt16", MaxAmmoInClip, 1, 2);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", ReloadTime, 1, 4);
    static cPropertyGroupEnd sRateOfFireEnd;
    static cPropertyGroup sScatter(cFxString("Scatter"), cFxStringBuf("Scatter"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", ScatterAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", TimeToMaxScatterAngle, 1, 4);
    static cPropertyGroupEnd sScatterEnd;
    static cPropertyGroup sArcOfFire(cFxString("ArcOfFire"), cFxStringBuf("Arc Of Fire"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MinTurretAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MaxTurretAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MinBarrelAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MaxBarrelAngle, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", TurretSlewRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", BarrelSlewRate, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MinFireAngle, 1, 4);
    static cPropertyGroupEnd sArcOfFireEnd;
    static cPropertyGroup sRange(cFxString("Range"), cFxStringBuf("Range"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MinRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mMinReticuleRangeHint, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", MaxRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mMaxReticuleRangeHint, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", OptimumRange, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", OptimumRangeSpread, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", OptimumRangeBonus, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", TargettingRangePenalty, 1, 4);
    static cPropertyGroupEnd sRangeEnd;
    static cPropertyGroup sEffectLight(cFxString("effectLight"), cFxStringBuf("Effect light"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mEffectLightRadius, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, sWeaponBase, "sU8Color", mEffectLightColour, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sWeaponBase, "sUInt32", mEffectLightDuration, 1, 4);
    static cPropertyGroupEnd sEffectLightEnd;
    static cPropertyGroup sEffects(cFxString("Effects"), cFxStringBuf("Special effects"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cTequilaEffectResource, sWeaponBase, "cTequilaEffect", mTequilaEffect, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mAttack, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sWeaponBase, "sUInt32", mSustain, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mDecay, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;
    static cPropertyGroup sSound(cFxString("Sound"), cFxStringBuf("Sound"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, sWeaponBase, "cWeaponSoundBase", mpSoundBase, 1, 4);
    static cPropertyGroupEnd sSoundEnd;
    static cPropertyGroup sRumble(cFxString("Rumble"), cFxStringBuf("Rumble Settings"), &sWeaponBase::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sWeaponBase, "sUInt8", mRumbleMin, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sWeaponBase, "sUInt8", mRumbleMax, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sWeaponBase, "sFloat", mRumbleTime, 1, 4);
    static cPropertyGroupEnd sRumbleEnd;
    REFLECT_PROPERTY(cSUInt8PropertyDef, sWeaponBase, "sUInt8", mFreeAttackFlags, 1, 1);
}
