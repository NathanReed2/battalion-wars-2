// The projectiles: sProjectileBase's reflection functions and helpers, cProjectile and cFlameProjectile,
// their message handlers and the thunks of their inner bases.
#include "game/sProjectileBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/vec_ops.h"
#include "game/cProjectile.h"
#include "game/cFlameProjectile.h"
#include "game/frame_time.h"
#include "game/kuju_ps.h"
#include "game/cAirVehicle.h"
#include "game/sAirVehicleBase.h"
#include "game/cUnit.h"
#include "game/cWeapon.h"
#include "game/cAdvancedWeapon.h"
#include "game/cAnimatedModel.h"
#include "game/findObject.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cNetObject.h"
#include "game/physics_calls.h"
#include "game/fastSqrt.h"
#include "game/cExplosion.h"
#include "game/cFixedPoolLists.h"
#include "game/net/placement_new.h"
#include "game/cPhysicsObject.h"
#include "game/cGroundProbe.h"
#include "game/sProjectileScanResult.h"
#include "game/cCharacter.h"
#include "game/net/sProbe.h"
#include "game/zoneProjection.h"
#include "game/cEffectManager.h"
#include "game/cHandleBase.h"
#include "game/cAttachPoint.h"
#include "game/cSceneRenderer.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cSoundBase.h"
#include "game/sSegment.h"
#include "game/sWeaponBase.h"
#include "game/msl_math_calls.h"
#include "game/cWorld.h"
#include "game/sSphere.h"
#include "game/cTimedUnitList.h"
#include "game/cHUD.h"
#include "game/net/cPlayerController.h"
#include "game/cViewer.h"
#include "game/net/cIncomingProjectileMessage.h"
#include "game/net/cProjectileDodgeMessage.h"
#include "game/net/cPlayerControllers.h"
#include "game/cMovingUnit.h"
#include "game/scalar_ops.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"
#include "game/cImpactTableBase.h"
#include "game/cModelInstance.h"

// a shot from one of the projectile pools: the constructor runs only on a node (one null test; the pool's alloc, then
// placement new, tests twice; S2-225: projectileCreate 98.33 -> 100)
inline void* operator new(unsigned long size, cFixedPoolListBase& pool) {
    return pool.alloc(size);
}

// normalizeXyz for projectileMeetObject
static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, psSqrtNewton(psLengthSq3(&v)));
}

REFLECT_REGISTER_PROPERTY(sProjectileBase)

REFLECT_SAVE(sProjectileBase)

REFLECT_CREATE(sProjectileBase)

REFLECT_ISKINDOF(sProjectileBase, cBase)

REFLECT_RESOLVE(sProjectileBase, cBase)

REFLECT_GET_CLASS(sProjectileBase)

REFLECT_PROPERTIES(sProjectileBase, cBase)

bool cProjectile::isKindOf(const cClassDescriptor* descriptor) const {
    if (&cProjectile::sClass == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

// the per-second values become per-frame ones; mThrustDistance the distance the thrust adds over the life
void sProjectileBase::onLevelLoaded() {
    f32 frame = gFrameTime;
    mDrag = 1.0f - mDrag * frame;
    f32 dt = gFrameTime;
    mAccel *= dt;
    dt = gFrameTime;
    mTurnSpeed *= dt;
    if (mTequilaEffect) {
        mObjFlags |= BULLETFLAG_SMOKETRAIL;
    }
    if (mTequilaWaterEffect) {
        mObjFlags |= BULLETFLAG_UNDERWATERTRAIL;
    }
    if (mAccel > 0.0f) {
        f32 drag;
        f32 t;
        f32 speed = 0.0f;
        if (mThrustDelay < mMaxLifeTime) {
            for (t = mThrustDelay; t < mMaxLifeTime; t += gFrameTime) {
                drag = mDrag;
                speed += mAccel;
                speed *= drag;
                mThrustDistance += speed;
            }
        }
    }
    mRicochetChance *= 0.01f;
}

int sProjectileBase::getPool() {
    return 0;
}

void sProjectileBase::endCreate() {
}

extern "C" bool bulletFallsAtEndOfLife(sProjectileBase* bullet) {
    if ((bullet->mObjFlags & sProjectileBase::BULLETFLAG_FALLATENDOFLIFE) && bullet->mMaxLifeTime < 0.01f) {
        return true;
    }
    return false;
}

// the damage of the four types, each scaled by its factor in the table (defaultFactor when the table has
// none); types 8 and 9 count negative (8 only when reversed, 9 only when not)
extern "C" f32 bulletDamageFactor(sProjectileBase* bullet, int reversed, const s32* types, const f32* factors, int count,
                                  f32 defaultFactor) {
    const s32* type2;
    const f32* factor;
    s32 type;
    f32 total = 0.0f;
    for (u32 i = 0; i < 4; i++) {
        type = bullet->mDamageType[i];
        if (type) {
            bool found = false;
            f32 amount = bullet->mDamageAmount[i];
            if (0.0f != amount) {
                if (type == 8) {
                    amount = reversed ? -amount : 0.0f;
                }
                if (type == 9) {
                    amount = reversed ? 0.0f : -amount;
                }
                if (count && types && factors) {
                    type2 = types;
                    factor = factors;
                    for (u32 j = 0; j < (u32)count; j++) {
                        if (*type2 == type) {
                            found = true;
                            total += amount * *factor;
                        }
                        type2++;
                        factor++;
                    }
                }
                if (!found) {
                    total += amount * defaultFactor;
                }
            }
        }
    }
    return total;
}

extern "C" int bulletHasDamageType(sProjectileBase* bullet, int type) {
    for (u32 i = 0; i < 4; i++) {
        if (type == bullet->mDamageType[i] && bullet->mDamageAmount[i] != 0) {
            return 1;
        }
    }
    return 0;
}

extern "C" {
f32 objectQueryGroundHeight(cWorldObject* object);                         // (cWorldObject)

void matrixBuildUpForwardRight(sMatrix* matrix, const sVector4* direction); // fxMath

f32 segmentComputePointDistanceSegmentFirst(const sSegment* segment, const sVector4* point, f32* t);   // fxMath

int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);
u8 waterIntersectSegmentFromAbove(cWorld* world, const sSegment* segment, sWaterHit* hit);

int rollStartedRecently(sFlightPhysicsView* input);                                        // cAirVehiclePhysics
int unitIsInvulnerable(cMovingUnit* unit);                                     // cUnit
u32 randomU32Below(u32 limit);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*), void* data);
s32 gIncomingProjectileMessageTypeId;                                                        // the type id of cIncomingProjectileMessage (event_ids.h)
s8 gIncomingProjectileMessageTypeIdGuard;                                                         // its guard
s32 gProjectileDodgeMessageTypeId;                                                        // the type id of cProjectileDodgeMessage
s8 gProjectileDodgeMessageTypeIdGuard;                                                         // its guard
extern u8 gMaterialColour[4];                                              // the colour the draw uses
extern cViewer* gCurrentView;                                      // the current view (its mId is the view's number)
struct sFlameQueryHit;
bool flameQueryCallback(sFlameQueryHit* hit, void* user);
int worldQueryTrees(cWorld* world, void* query, int mask, bool (*callback)(void* hit, void* user), void* user, int flags);

int worldQueryKeepNearestHitPoint(void* entry, sProjectileScanResult* query, f32 distance);   // cWorldObject
// helpers called out of line
void sphereConstruct(sSphere* sphere);                                      // the sphere's empty constructor (cCutsceneSkip)
void vec4DefaultConstruct(sWaterHit* hit);                                       // the water hit's empty constructor (cCamera)

void objectGetId(cObjectId* out, const cUnit* owner);
bool unitIsRemote(cUnit* unit);

const cClassDescriptor* unitGetClassDescriptor();                       // cProjectile
int unitIsHostileTo(cOrderUnit* a, cOrderUnit* b);
int unitCanDetectInvisOf(cOrderUnit* unit, cOrderUnit* other);
f32 matrixTurnForwardToward(sMatrix* matrix, f32 maxAngle, const sVector4* direction);
f32 matrixTurnAboutYToward(sMatrix* matrix, f32 maxAngle, const sVector4* direction);
cHUD* playerGetHUD(cPlayerController* controller);
int gameIsNetworkGame(cGame* game);
void hudStartGuidedHitFlash(cHUD* hud, int torpedo);   // cHUD defines torpedo as u8; this file passes the int unmasked
int unitIsInvisible(cUnit* unit);
cTimedUnitList* unitGetTimedEntryTable(cUnit* unit);
f32 controllerGetInvulnerableTime(cPlayerController* self);
cWorld* getWorld();
void matrixCopyByFloats(cMatrix4x4* copy, const cMatrix4x4* source);
void modelSetUnderwaterVisibleFlag(cAnimatedModel* model, u8 on);                         // cProjectile
int unitIsActive(cUnit* unit);
f32 randomTableNext();                                                  // (cCubicCurve)

void matrixBuildRightUpForward(sVector4* matrix, const sVector4* direction);   // cSimpleTequilaTaggedEffectBase

}

extern cProjectilePoolList gProjectilePoolList;         // the projectiles' pool (0x198, cPoolListRegistry)
extern cFlameProjectilePoolList gFlameProjectilePoolList;         // the flame projectiles' pool (0x1D0)
extern f32 gGravityStep;                    // the gravity step of a frame
f32 gFallingBombDrag = 0.999f;                  // the drag of an air vehicle's falling bomb (others read it too)
extern u32 gGameFrame;                    // the frame counter

// The projectile's bullet data, read again
static inline sProjectileBase* bulletOf(const cProjectile* projectile) { return projectile->mpBullet; }

// the shot of `bullet`, placed by `matrix`, fired by `weapon` at `target` for `owner`
cProjectile::cProjectile(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId target, cObjectId owner, u32 flags,
                         cWeapon* weapon)
    : mDragFactor(1.0f), mpTrailEffect(0), mUnderwater(0), mTarget(reinterpret_cast<const cObjectId&>(gNoObject)), mLoseLockHeight(0.0f),
      mbHasTargetPoint(0), mFlags14C(0), mbIncomingSent(0), mbDodgeChanceRolled(0), mbWarningShown(0), mFlag18B(0) {
    mpBullet = bullet;
    if (bullet->mpSoundBase) {
        mSounds.setSoundBase(bullet->mpSoundBase);
    }
    mFlags |= flags;
    mFlags |= 0x100;
    mSourceId = owner;
    mpWeapon = weapon;
    psCopyMtx44(&mRight, matrix);
    psCopyVec4(&mVelocity, &gOrigin);
    mSpinX = 0.0f;
    mSpinY = 0.0f;
    mSpinZ = 0.0f;
    if (mpBullet->mDrag < 1.0f) {
        mDragFactor = mpBullet->mDrag;
        if (bulletFallsAtEndOfLife(mpBullet) && mpWeapon->mpOwner->isKindOf(&cAirVehicle::sClass) &&
            (mpWeapon->mpOwner->mpPlayer ||
             gGame.mpSession->mpPlayerUnits->isPlayerObject(static_cast<cNetObject*>(static_cast<cReflect*>(mpWeapon->mpOwner))))) {
            mDragFactor = gFallingBombDrag;
        }
    }
    bulletFallsAtEndOfLife(mpBullet);
    if (mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_SMOKETRAIL) {
        mpTrailEffect = mpBullet->mTequilaEffect;
    }
    if (mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_UNDERWATER) {
        if (mPosition.y <= objectQueryGroundHeight(&static_cast<cWorldObject&>(*this))) {
            mpTrailEffect = mpBullet->mTequilaWaterEffect;
            mUnderwater = 1;
            f32 dt = gFrameTime;
            mDragFactor = 1.0f - mpBullet->mWaterDrag * dt;
        }
    }
    psCopyVec4(&mPrevPosition, &mPosition);
    psCopyVec4(&mStartPosition, &mPosition);
    mbHitFriendlyCharacter = 0;
    mRangeLeft = getRangeFraction();
    mTarget = target;
    mTurnTime = 0.0f;
    mLifeTimeLeft = mpBullet->mMaxLifeTime;
    mThrustDelayLeft = mpBullet->mThrustDelay;
    if (mpBullet->mModel) {
        mpModel = static_cast<cAnimatedModel*>(new cModelInstance(mpBullet->mModel, this, 0));
    } else {
        mpModel = 0;
    }
    if (!mpModel) {
        mpModel = static_cast<cAnimatedModel*>(new cModelInstance(this));
    }
    if (mpModel) {
        modelSetShapeFlags(mpModel, 0);
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        mpModel->placeJoints();
    }
    if (mThrustDelayLeft <= 0.0f) {
        projectileUpdateTrail(this);
    }
    mSpawnFrame = gGameFrame;
    const sVector4* origin = &gOrigin;
    sVector4* shmOffset = &mSHMOffset;
    psCopyVec4Pairs(*shmOffset, origin);
    if (mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_DOSHM) {
        if (mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) {
            mbHasTargetPoint = 0;
        } else {
            mbHasTargetPoint = 1;
        }
        sProjectileBase* shm = mpBullet;
        mSHMVelocity.x = shm->mSHMVel.x / 2.0f + randomFloatBelow(shm->mSHMVel.x / 2.0f);
        if (randomFloatBelow(1.0f) > 0.5f) {
            mSHMVelocity.x = -mSHMVelocity.x;
        }
        shm = mpBullet;
        mSHMVelocity.y = shm->mSHMVel.y / 2.0f + randomFloatBelow(shm->mSHMVel.y / 2.0f);
        if (randomFloatBelow(1.0f) > 0.5f) {
            mSHMVelocity.y = -mSHMVelocity.y;
        }
        shm = mpBullet;
        mSHMVelocity.z = shm->mSHMVel.z / 2.0f + randomFloatBelow(shm->mSHMVel.z / 2.0f);
        if (randomFloatBelow(1.0f) > 0.5f) {
            mSHMVelocity.y = -mSHMVelocity.y;     // negates y again here, not z
        }
    } else {
        psCopyVec4Pairs(*shmOffset, origin);
        psCopyVec4(&mSHMVelocity, &gOrigin);
    }
    if (mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_DEPTHTRIGGER) {
        f32 ground = objectQueryGroundHeight(&static_cast<cWorldObject&>(*this));
        f32 groundDelta = ground - mpBullet->mExplodeDepth;
        if (mPosition.y <= groundDelta) {
            psCopyVec4(&mTargetPoint, &mPosition);
            mTargetPoint.y = ground - 1.0f;
            matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&mRight), &gAxisY);
            detonateFull(0xD);
        }
    }
    objectSetDefaultLightColour(&static_cast<cWorldObject&>(*this));
    if (randomByteBelow(100) < mpBullet->mHeightBasedEvadeChance && (s32)mTarget.mValue != gNoObject[0]) {
        cReflect* object = findObject(mTarget);
        if (object && object->isKindOf(&cAirVehicle::sClass)) {
            mLoseLockHeight = static_cast<cAirVehicle*>(object)->mBase->mMissileLoseLockHeight;
        }
    }
}

// the trail: the flight sound at the position, and the trail effect behind the model
extern "C" void projectileUpdateTrail(cProjectile* self) {
    self->mSounds.mFlags |= 4;
    self->mSounds.playAt(&self->mPosition);
    if (self->mpTrailEffect) {
        sVector4 offset;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        offset.w = 0.0f;
        if (self->mpModel) {
            offset.z -= self->mpModel->mLocalRadius;
        }
        self->mEmitter.init(reinterpret_cast<const cEffectDef*>(self->mpTrailEffect), &offset, 1, 0);
        self->mEmitter.setActiveInRange(static_cast<cWorldObject*>(self), &self->mPosition, 0.5f);
        self->mEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(&self->mRight));
    }
}

cFlameProjectile::cFlameProjectile(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId target, cObjectId owner,
                                   u32 flags, cWeapon* weapon)
    : cProjectile(bullet, matrix, target, owner, flags, weapon) {
    cObjectId* id = mHitObjects;
    do {
        id->mValue = gNoObject[0];
        id++;
    } while (id < mHitObjects + 8);
    mHitObjectCount = 0;
    mRangeLeft = getRangeFraction();
}

cFlameProjectile::~cFlameProjectile() {
}

cProjectile::~cProjectile() {
    mSounds.releaseVoice();
}

// the shot ends (what: the impact's surface kind, -1 none; value: its intensity): the trail stops, a guided shot
// that reached its target point snaps to it, the scatter shots of the bullet start, the impact plays
void cProjectile::detonate(int what, f32 value) {
    sVector4 direction;
    mEmitter.clear();
    if (!(mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) && mTargetPoint.w) {
        sVector4& pos = mPosition;
        if (psLengthSq3(&psSub3Pairs(pos, mTargetPoint)) < 1.5f) {
            psCopyVec4Pairs(pos, &mTargetPoint);
        }
    }
    if (mpBullet->mScatterNum && mpBullet->mScatterType) {
        for (int i = 0; i < bulletOf(this)->mScatterNum; i++) {
            sMatrix matrix = *reinterpret_cast<const sMatrix*>(&mRight);
            matrix.mRow[3].y = 0.01f * (f32)i + matrix.mRow[3].y;
            cFixedPoolListBase* pool = &gProjectilePoolList;
            void* memory = pool->alloc(0x198);
            cProjectile* shot = new (memory) cProjectile(mpBullet->mScatterType, reinterpret_cast<const cMatrix4x4*>(&matrix), mTarget,
                                                         mSourceId, 0, mpWeapon);
            if (shot) {
                direction = gOrigin;
                f32 speed = fastSqrtAssigned(psLengthSq3ZInC(&mVelocity));
                direction.x += randomFloatBelow(100.0f) - 50.0f;
                direction.y += randomFloatBelow(100.0f) - 50.0f;
                direction.z += randomFloatBelow(100.0f) - 50.0f;
                f32 length = psSqrtNewton(psLengthSq3(&direction));
                if (length > 1e-6f) {
                    f32 scale = 1.0f / length;
                    direction.x *= scale;
                    direction.y *= scale;
                    direction.z *= scale;
                } else {
                    direction.z = 0.0f;
                    direction.y = 0.0f;
                    direction.x = 0.0f;
                }
                psScaleVec4RzwFirst(&direction, &direction, 0.75f * speed);
                psAddVec3(&direction, &direction, &psScale4XyFirst(mVelocity, 0.25f));
                psCopyVec4(&shot->mVelocity, &direction);
                f32 frame = gFrameTime;
                f32 spin = randomFloatBelow(1.0f) - 0.5f;
                shot->mSpinX = spin * frame;
                frame = gFrameTime;
                spin = randomFloatBelow(1.0f) - 0.5f;
                shot->mSpinY = spin * frame;
                frame = gFrameTime;
                spin = randomFloatBelow(1.0f) - 0.5f;
                shot->mSpinZ = spin * frame;
            }
        }
    }
    if (bulletOf(this)->mImpactTable && what != -1) {
        if (mFlag18B) {
            mPower.mDamageFactor = 0.0f;
        }
        cWorldObject* impact = impactPlayAtMatrix(mpBullet->mImpactTable, (s8)what, reinterpret_cast<const sMatrix*>(&mRight),
                                                  reinterpret_cast<cOrderUnit*>(static_cast<cWorldObject*>(this)), mSourceId,
                                                  reinterpret_cast<int>(&mPower), value);
        if (impact) {
            cReflect* target = findObject(mTarget);
            if (target) {
                explosionSetTarget(reinterpret_cast<cExplosion*>(impact), reinterpret_cast<u32>(target));
            }
            reinterpret_cast<cExplosion*>(impact)->mpWeapon = reinterpret_cast<u32>(mpWeapon);
            sVector4 position;
            getPosition(&position);
            explosionSetDamagePosition(reinterpret_cast<cExplosion*>(impact), &position);
        }
    }
    mLifeTimeLeft = 0.0f;
    mFlags |= 0x280000;
}

// the shot meets the probe's hit (water: the water surface): a shot near its target point snaps to it, a
// bouncing bullet reflects off the hit's normal, any other turns up to the normal; returns the impact's surface kind
s8 projectileMeetProbeHit(cProjectile* self, cGroundProbe* probe, int water) {
    s8 surface = -1;
    if (!(self->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) && self->mTargetPoint.w) {
        sVector4& pos = self->mPosition;
        sVector4 delta = psSub3Pairs(pos, self->mTargetPoint);
        if (psLengthSq3(&delta) < 1.5f) {
            psCopyVec4Pairs(pos, &self->mTargetPoint);
        }
    }
    if (water) {
        surface = 4;
        if (self->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_WATERIMPACTBURST) {
            matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&self->mRight), &gAxisY);
            self->mFlags |= 0x80000;
        }
    } else if (probe->mHit.isHit()) {
        if (self->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_BOUNCE) {
            sVector4& velocity = self->mVelocity;
            f32 along = 2.0f * psDot3(&probe->mHit.mNormal, &self->mVelocity);
            psCopyVec4Pairs(self->mPosition, &probe->mHit.mPosition);
            sVector4 reflect = psScale4(probe->mHit.mNormal, along);
            psSubVec3FromZwPtr(&velocity, &reflect);
            if (water) {
                psScaleVec4PairsInPlace(velocity, 0.1f * self->mpBullet->mBounceFactor);
            } else {
                psScaleVec4PairsInPlace(velocity, self->mpBullet->mBounceFactor);
            }
        } else {
            matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&self->mRight), &probe->mHit.mNormal);
            if (probe->mHit.isHit() && !(probe->mHit.mFlags & 0x10) && (probe->mHit.mFlags & 0x4)) {
                if (self->mUnderwater) {
                    surface = 13;
                } else {
                    surface = probe->mHit.getSurface();
                }
            }
            self->mFlags |= 0x80000;
        }
    } else {
        self->mFlags |= 0x80000;
    }
    return surface;
}

// the shot meets the object the scan found: the impact's surface kind (a character's blocked-impact surface for
// kind 2, else its material's), the shot turns to face back along the line from the object's centre to the segment's end
// (no body: against its own forward) and moves to that end
s8 projectileMeetObject(cProjectile* self, sProjectileScanResult* scan, u8 kind) {
    s8 surface;
    cObject* object = scan->mpHitObject;
    surface = 0;
    if (!object) {
        return 0;
    }
    sProbeMaterial* material = object->getMaterial();
    if (material) {
        surface = -1;
        if (kind == 2 && object->isKindOf(&cCharacter::sClass)) {
            surface = static_cast<cCharacter*>(object)->getBlockedImpactSurfaceType();
        }
        if (surface == -1) {
            surface = material->getSurface();
        }
    }
    self->mFlags |= 0x80000;
    sVector4 direction;
    if (scan->mpHitObject->getBody()) {
        sMatrix matrix = *reinterpret_cast<const sMatrix*>(scan->mpHitObject->getBody()->mTransform);
        sVector4 delta = psSub3Pairs(scan->mpSegment->mEnd, matrix.mRow[3]);
        psCopyVec4(&direction, &delta);
        normalizeXyzNewton(direction);
    } else {
        psCopyVec4(&direction, &self->mForward);
        direction.x = -direction.x;
        direction.y = -direction.y;
        direction.z = -direction.z;
    }
    matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&self->mRight), &direction);
    psCopyVec4(&self->mPosition, &scan->mpSegment->mEnd);
    return surface;
}

// What the world's sphere query hands its callback: the object at +0x20
struct sFlameQueryHit {
  u8 pad_00[0x20];
  cWorldObject* mpObject;
};

// the flame's sphere query callback: an object not burnt yet (the eight burnt ids), not the
// owner, whose model the sphere touches takes the damage scaled by the range from the start point; the target reports
// the hit to the owning unit; burnt ids are kept, a fire or water damage result (2, 7) goes to the ricochet, and an object
// that spans the flame's height stops it. Always true (go on with the query)
extern "C" bool flameQueryCallback(sFlameQueryHit* hit, void* user) {
    cFlameProjectile* self = static_cast<cFlameProjectile*>(user);
    int result = 0;
    cWorldObject* object;
    if (hit) {
        object = hit->mpObject;
        for (u8 i = 0; i < self->mHitObjectCount; i++) {
            s32 hitId = (s32)self->mHitObjects[i].mValue;
            if (hitId == (s32)object->mId) {
                return true;
            }
        }
        if (object->isKindOf(&cUnit::sClass) && static_cast<cUnit*>(object)->isFriendlyProjectile(self)) {
            return true;
        }
        if (object->getHitTestInterface() && (s32)object->mId != (s32)self->mSourceId.mValue && object->getRenderable()->getModel()) {
            bool touched = false;
            if (!(object->getRenderable()->getModel()->mShapeFlags & 0x8) || (object->mFlags & 0x100000)) {
                bool test = true;
                if (object->isKindOf(&cUnit::sClass) && static_cast<cUnit*>(object)->isFriendlyProjectile(self)) {
                    test = false;
                }
                if (test) {
                    touched = reinterpret_cast<sSphereTest*>(object->getHitTestInterface())->touchesSphere(&self->mQuerySphere,
                                                                                      reinterpret_cast<const sVector4*>(hit));
                }
            }
            if (touched) {
                if (object->getMaterial()) {
                    sVector4 delta = psSub3Pairs(*reinterpret_cast<const sVector4*>(object->getBody()->mTransform[3]),
                                                 self->mStartPosition);
                    f32 factor = weaponCalcRangeBonusFactor(self->mpWeapon, psSqrtNewton(vecLengthSq(&delta)));
                    if (!self->mFlag18B) {
                        result = object->getMaterial()->takeDamage(factor, static_cast<cWorldObject*>(self), 0, 0, 0);
                    }
                    cReflect* target = findObjectIf(self->mTarget);
                    if (object == target) {
                        cReflect* owner = findObjectIf(self->mSourceId);
                        if (owner && owner->isKindOf(&cUnit::sClass)) {
                            static_cast<cUnit*>(owner)->incrementWeaponCounter(reinterpret_cast<int>(target),
                                                                reinterpret_cast<cAttachedWeapon*>(self->mpWeapon));
                        }
                    }
                }
                if ((u8)result != 1) {
                    if (self->mHitObjectCount < 8) {
                        self->mHitObjects[self->mHitObjectCount].mValue = object->mId;
                        self->mHitObjectCount++;
                    }
                    if ((u8)result == 2 || (u8)(u8)result == 7) {
                        projectilePlayRicochet(self, (u8)result == 7);
                    }
                    if (object->getRenderable()->getModel() && (object->getRenderable()->getModel()->mShapeFlags & 0x80000040)) {
                        cNodeHierarchy* high = object->getRenderable()->getModel()->mpResource;
                        f32 top = object->mPosition.y + high->mMax.y;
                        cNodeHierarchy* low = object->getRenderable()->getModel()->mpResource;
                        f32 bottom = object->mPosition.y + low->mMin.y;
                        if (top > self->mQuerySphere.w + self->mPosition.y && bottom < self->mPosition.y - self->mQuerySphere.w) {
                            self->mFlags |= 0x80000;
                        }
                    }
                }
            }
        }
    }
    return true;
}

int cFlameProjectile::onUpdate() {
    return cProjectile::onUpdate();
}

// a ricochet, at the bullet's ricochet chance: its effect at the shot (when in view) and its sound (cover: the
// cover ricochet's), unless that is a loop
extern "C" void projectilePlayRicochet(cProjectile* self, bool cover) {
    f32 chance = self->mpBullet->mRicochetChance;
    if (chance > 0.0f && randomTableNext() < chance) {
        cTequilaEffect* effect = self->mpBullet->mRicochetTequilaEffect;
        if (effect && isSphereInFrustum(0, &self->mPosition, 0, 0.0f)) {
            cEffectHandle handle;
            gEffectManager->start(reinterpret_cast<const cEffectDef*>(effect), &handle, 0, 0, 0);
            handle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&self->mRight));
        }
        cSoundBase* sound;
        if (cover) {
            sound = self->mpBullet->mCoverRicochetSoundBase;
        } else {
            sound = self->mpBullet->mRicochetSoundBase;
        }
        if (sound && !sound->mHasLoop) {
            soundPlay(sound, 'PRJ0', 0, &self->mPosition, 0, 0, 0, 0);
        }
    }
}

// the shot's sphere query callback: an object other than the owner whose model sphere is in the cone
// ahead of the shot (the weapon's MaxRange long, its scatter angle wide) takes the damage scaled by how deep in it is and by
// the range from the start point; the target reports the hit to the owning unit, then the incoming-shot message and the ricochet. Always true
extern "C" bool projectileConeQueryCallback(sFlameQueryHit* hit, void* user) {
    cProjectile* self = static_cast<cProjectile*>(user);
    int result = 0;
    cWorldObject* object;
    if (hit) {
        object = hit->mpObject;
        if (object->isKindOf(&cUnit::sClass) && static_cast<cUnit*>(object)->isFriendlyProjectile(self)) {
            return true;
        }
        if ((s32)object->mId != (s32)self->mSourceId.mValue && object->getRenderable()->getModel() &&
            (!(object->getRenderable()->getModel()->mShapeFlags & 0x8) || (object->mFlags & 0x100000))) {
            f32 t = 1.0f;
            f32 damage = 0.0f;
            const sVector4* sphere = reinterpret_cast<const sVector4*>(object->getRenderable()->getModel()->mWorldEntry);
            sSegment segment;
            psCopyVec4Pairs(segment.mStart, &self->mPosition);
            sVector4 end = psAdd3(self->mPosition, psScale4(self->mForward, self->mpWeapon->mpType->MaxRange));
            psCopyVec4(&segment.mEnd, &end);
            f32 distance = segmentComputePointDistanceSegmentFirst(&segment, sphere, &t);
            if (distance >= 0.0f) {
                f32 spread = t * (self->mpWeapon->mpType->MaxRange * (f32)sin(self->mpWeapon->mScatterAngle));
                f32 reach = sphere->w + spread;
                if (distance < reach) {
                    f32 depth = 1.0f - distance / reach;
                    depth = unitClamp(depth);
                    f32 rangeBonusFactor = weaponCalcRangeBonusFactor(self->mpWeapon, psSqrtNewton(psLengthSq3(&psSub3(*sphere, self->mStartPosition))));
                    damage = rangeBonusFactor * depth;
                }
            }
            if (damage > 0.0f) {
                if (object->getMaterial()) {
                    if (!self->mFlag18B) {
                        result = object->getMaterial()->takeDamage(damage, static_cast<cWorldObject*>(self), 0, 0, 0);
                    }
                    cReflect* target = findObjectIf(self->mTarget);
                    if (object == target) {
                        cReflect* owner = findObjectIf(self->mSourceId);
                        if (owner && owner->isKindOf(&cUnit::sClass)) {
                            static_cast<cUnit*>(owner)->incrementWeaponCounter(reinterpret_cast<int>(target),
                                                                reinterpret_cast<cAttachedWeapon*>(self->mpWeapon));
                        }
                    }
                }
                if ((u8)result != 1) {
                    if (!self->mbIncomingSent) {
                        projectileSendIncoming(self, object);
                    }
                    if ((u8)result == 2 || (u8)result == 7) {
                        projectilePlayRicochet(self, (u8)result == 7);
                    }
                }
            }
        }
    }
    return true;
}

// the probe's hit height
static inline f32 hitHeightOf(const cGroundProbe* probe) {
    return probe->mHit.mPosition.y;
}

// the shot's segment this frame against the ground (a bouncing bullet: the terrain under it) and the water:
// *ground / *water say what was met; the nearer hit goes to the probe and ends the segment; reaching the water first puts
// the shot under water (its drag, its water trail). True when the water was met
extern "C" bool projectileTestSegment(cProjectile* self, sSegment* segment, cGroundProbe* probe, sWaterHit* water, u8* ground,
                            u8* inWater) {
    bool hit = false;
    if (self->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_BOUNCE) {
        f32 xz[2];
        xz[0] = self->mPosition.x;
        xz[1] = self->mPosition.z;
        worldProbeTerrainAt(gWorld, xz, &probe->mHit);
        *ground = probe->mHit.isHit() && hitHeightOf(probe) >= self->mPosition.y;
    } else {
        *ground = worldIntersectSegment(gWorld, segment, &probe->mHit);
    }
    *inWater = waterIntersectSegmentFromAbove(gWorld, segment, water);
    if (*ground && probe->mHit.isHit()) {
        if (*inWater && hitHeightOf(probe) < water->mPosition.y) {
            hit = true;
            psCopyVec4(&probe->mStart, &water->mPosition);
            psCopyVec4(&probe->mAim, &water->mNormal);
            psCopyVec4(&probe->mHit.mPosition, &water->mPosition);
            psCopyVec4(&probe->mHit.mNormal, &water->mNormal);
            psCopyVec4(&probe->mEnd, &water->mPosition);
        } else {
            psCopyVec4(&probe->mStart, &probe->mHit.mPosition);
            psCopyVec4(&probe->mAim, &probe->mHit.mNormal);
        }
        psCopyVec4(&segment->mEnd, &probe->mStart);
    } else if (*inWater) {
        hit = true;
        psCopyVec4(&probe->mStart, &water->mPosition);
        psCopyVec4(&probe->mAim, &water->mNormal);
        psCopyVec4(&probe->mHit.mPosition, &water->mPosition);
        psCopyVec4(&probe->mHit.mNormal, &water->mNormal);
        psCopyVec4(&probe->mEnd, &water->mPosition);
        self->mUnderwater = hit;
        f32 dt = gFrameTime;
        self->mDragFactor = 1.0f - self->mpBullet->mWaterDrag * dt;
        self->mpTrailEffect = self->mpBullet->mTequilaWaterEffect;
        if (!self->mpTrailEffect) {
            self->mEmitter.clear();
        }
        projectileUpdateTrail(self);
    }
    return hit;
}

// the scan of the shot's segment this frame for objects unless the segment is empty
extern "C" void projectileScanSegment(cProjectile* self, sSegment* segment, sProjectileScanResult* scan) {
    scan->mpSegment = segment;
    scan->mpHitObject = 0;
    scan->mpOwner = findObject(self->mSourceId);
    scan->mpShot = static_cast<cWorldObject*>(self);
    scan->mDistance = 100000000.0f;
    scan->mbScanning = 1;
    sVector4 delta = psSub3Pairs(segment->mEnd, segment->mStart);
    if (psLengthSq3(&delta) > 0.0f) {
        self->scanObjects(scan);
    } else {
        scan->mpHitObject = 0;
    }
}

f32 gFallingBombForwardBlend = 0.005f;                  // the blend of the forward vector toward the velocity of a falling bomb
extern const f32 kBallisticGravityScale;              // the gravity factor of a ballistic shot
extern const f32 kGuidedClimbWobble;              // the wobble of a guided shot's climb

extern const volatile f32 kProjectileReachFactor = 3.3333333f;        // the shot's reach factor

// the shot's update: a finished shot is deleted (or kept one more frame); the life, the fall or the ballistic arc,
// the warning and the proximity fuse, the thrust delay and the guidance toward the target (or the climb), the move, the
// running depth and the depth trigger, the trail; at the end of the life or of the reach the segment moved along is tested
// against the ground, the water and the objects: an object takes the damage and the shot ends, the ground or the water
// goes to the shot's placing (projectilePlaceAtHit)
int cProjectile::onUpdate() {
    f32 turn;
    sVector4 aim;
    __ct__8sVector4Fv(&aim);
    sGroundProbeSpace probeSpace;
    probeSpace.construct();
    sWaterHit water;
    vec4DefaultConstruct(&water);
    sSegment segment;
    sSegmentConstruct(&segment);
    projectileGetBullet(this);
    sVector4 start;
    vec4CopyByFloats(&start, &mPosition);
    f32 intensity = 1.0f;
    if (mFlags & 0x80000) {
        if (mFlags & 0x200000) {
            mFlags &= ~0x200000;
            return 1;
        }
        delete this;
        return 0;
    }
    vec4Copy(&probeSpace.probe().mStart, &mPosition);
    if (mbHasTargetPoint && (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_DOSHM)) {
        sVector4 offset;
        __ct__8sVector4Fv(&offset);
        matrixTransformDirection(&mSHMOffset, reinterpret_cast<const sMatrix*>(&mRight), &offset);
        vec3SubInPlace(&mPosition, &offset);
    }
    if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_SHOTGUN_CONE) {
        sSphere sphere;
        sphereConstruct(&sphere);
        vec4Copy(&sphere, &mPosition);
        sphere.w = weaponGetType(mpWeapon)->MaxRange;
        worldQuerySphere(getWorld(), &sphere, projectileGetBullet(this)->mCollideWith,
                         reinterpret_cast<bool (*)(sVector4*, void*)>(projectileConeQueryCallback), this, 3);
        mLifeTimeLeft = 0.0f;
    }
    mLifeTimeLeft -= gameGetFrameTime();
    if (mLifeTimeLeft <= 0.0f) {
        if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_FALLATENDOFLIFE) {
            mVelocity.y += physicsGetGravityStep();
            if (!mUnderwater) {
            if (bulletFallsAtEndOfLife(projectileGetBullet(this))) {
                sVector4 facing = vec3Lerp(mForward, mVelocity, gFallingBombForwardBlend);
                matrixBuildRightUpForward(&mRight, &facing);
                if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDEDBOMB) {
                    cWorldObject* target = static_cast<cWorldObject*>(objectFindById(&mTarget));
                    if (target) {
                        cWorldObject* body = reinterpret_cast<cWorldObject*>(target->getBody());
                        if (body->getModel()) {
                            sVector4 centre;
                            vec4CopyByFloats(&centre, modelGetBoundingSphere(body->getModel()));
                            sVector4 toward = vec3Sub(centre, mPosition);
                            toward.y = 0.0f;
                            f32 limit = -0.2f * mVelocity.y;
                            toward.x = mathClamp(toward.x, -limit, limit);
                            toward.z = mathClamp(toward.z, -limit, limit);
                            vec3AddInPlace(&mPosition, &vec4ScaleInto(toward, gameGetFrameTime()));
                        }
                    }
                }
            } else {
                matrixBuildRightUpForward(&mRight, &mVelocity);
            }
            }
        } else {
            detonate(mUnderwater ? 13 : 10, intensity);
            return 1;
        }
    } else if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_BALLISTIC_TRAJECTORY) {
        mVelocity.y = kBallisticGravityScale * physicsGetGravityStep() + mVelocity.y;
        if (!mUnderwater) {
            matrixBuildRightUpForward(&mRight, &mVelocity);
        }
    }
    if (!mbIncomingSent) {
        projectileSendIncoming(this, 0);
    }
    if ((projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) && projectileGetBullet(this)->mMaxWarningDistance > 0.0f) {
        projectileSendRollDodge(this);
        projectileSendDodge(this);
    }
    if (projectileGetBullet(this)->mProximityFuseDistance > 0.0f && objectFindById(&mTarget)) {
        cWorldObject* body = reinterpret_cast<cWorldObject*>(static_cast<cWorldObject*>(objectFindById(&mTarget))->getBody());
        if (body->getModel()) {
            f32 length = vec3Length(&vec3Sub(*modelGetBoundingSphere(body->getModel()), mPosition));
            f32 distance = length - modelGetBoundingSphere(body->getModel())->w;
            if (distance < projectileGetBullet(this)->mProximityFuseDistance) {
                detonate(10, 1.0f);
                return 1;
            }
        }
    }
    if (mpTrailEffect || (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED)) {
        if (mThrustDelayLeft > 0.0f) {
            mThrustDelayLeft -= gameGetFrameTime();
            if (mThrustDelayLeft < 0.0f) {
                projectileUpdateTrail(this);
            }
        }
        if (mThrustDelayLeft <= 0.0f) {
            f32 accel = projectileGetBullet(this)->mAccel;
            if ((projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) && mLifeTimeLeft > 0.0f) {
                if (mTurnTime < projectileGetBullet(this)->mTimeToMaxTurnSpeed) {
                    mTurnTime += gameGetFrameTime();
                    mTurnRamp = mTurnTime / projectileGetBullet(this)->mTimeToMaxTurnSpeed;
                    turn = mTurnRamp * projectileGetBullet(this)->mTurnSpeed;
                } else {
                    turn = projectileGetBullet(this)->mTurnSpeed;
                    mTurnRamp = 1.0f;
                }
                if (objectFindById(&mTarget)) {
                    cWorldObject* body =
                        reinterpret_cast<cWorldObject*>(static_cast<cWorldObject*>(objectFindById(&mTarget))->getBody());
                    if (body->getModel()) {
                        mbHasTargetPoint = 1;
                        sVector4* sphere = modelGetBoundingSphere(body->getModel());
                        vec4Copy(&mTargetPoint, sphere);
                        mTargetPoint.w = 1.0f;
                        vec4Copy(&aim, &vec3Sub(*sphere, mPosition));
                        if (vec3Length(&aim) < 2.0f * sphere->w) {
                            mRangeLeft = 0.0f;
                        } else if (mLifeTimeLeft > 0.0f) {
                            sVector4 ahead = vec3Add(mPosition, vec4ScaleInto(mVelocity, 0.5f));
                            vec4Copy(&probeSpace.probe().mStart, &ahead);
                            f32 traceResult = probeSpace.probe().trace(static_cast<cWorldObject*>(this));
                            f32 ground = traceResult + mLoseLockHeight;
                            if (ahead.y <= ground) {
                                vec4Copy(&ahead, sphere);
                                ahead.y = ground + sphere->w;
                                vec4Copy(&aim, &vec3Sub(ahead, mPosition));
                            }
                        }
                        if ((projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_RUNNINGDEPTH) && mLifeTimeLeft > 0.0f) {
                            aim.y = 0.0f;
                        }
                        vec3Length(&aim);
                        f32 speed = vec3Length(&mVelocity);
                        vec3Normalize(&aim);
                        sVector4 wanted = vec4ScaleInto(aim, speed);
                        vec3AddInPlace(&mVelocity, &vec4ScaleInto(vec4ScaleInto(vec3Sub(wanted, mVelocity), 0.15f), mTurnRamp));
                        if (vec3SquaredLength(&mVelocity) > 0.01f) {
                            matrixBuildRightUpForward(&mRight, &mVelocity);
                        }
                    }
                } else if (!(projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_UNDERWATER)) {
                    vec4Copy(&aim, &mForward);
                    sVector4 wanted = vec4ScaleInto(aim, vec3Length(&mVelocity));
                    if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) {
                        f32 climb = projectileGetBullet(this)->mMaxLifeTime - mLifeTimeLeft - projectileGetBullet(this)->mThrustDelay;
                        if (climb > 0.0f) {
                            sVector4 wobble;
                            vec4CopyByFloats(&wobble, &gAxisY);
                            vec4ScaleInPlace(&wobble, kGuidedClimbWobble * climb);
                            vec2Rotate(&wobble, 6.2831855f * (2.0f * climb));
                            vec3AddInPlace(&wanted, &wobble);
                        }
                    }
                    vec3AddInPlace(&mVelocity, &vec4ScaleInto(vec4ScaleInto(vec3Sub(wanted, mVelocity), 0.25f), mTurnRamp));
                    if (vec3SquaredLength(&aim) > 0.0f) {
                        matrixTurnAboutYToward(reinterpret_cast<sMatrix*>(&mRight), turn, &aim);
                        matrixTurnForwardToward(reinterpret_cast<sMatrix*>(&mRight), turn, &aim);
                    }
                }
            }
            if (accel) {
                vec4Copy(&mVelocity, &vec3Add(mVelocity, vec4ScaleInto(mForward, projectileGetBullet(this)->mAccel)));
            }
        }
    }
    vec4Copy(&mVelocity, &vec4ScaleInto(mVelocity, mDragFactor));
    vec3AddInPlace(&mPosition, &vec4ScaleInto(mVelocity, gameGetFrameTime()));
    if (mPosition.y < 0.0f && mVelocity.y < 0.0f) {
        mFlags |= 0x80000;
        mEmitter.clear();
        return 1;
    }
    if ((projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_RUNNINGDEPTH) && mLifeTimeLeft > 0.0f) {
        projectileFollowRunningDepth(this);
    }
    if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_DEPTHTRIGGER) {
        f32 ground = objectQueryGroundHeight(&static_cast<cWorldObject&>(*this));
        if (mPosition.y <= ground - projectileGetBullet(this)->mExplodeDepth) {
            vec4Copy(&mTargetPoint, &mPosition);
            mTargetPoint.y = ground - 1.0f;
            matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&mRight), &gAxisY);
            detonate(13, intensity);
        }
    }
    mRangeLeft -= vec3Length(&vec4ScaleInto(mVelocity, gameGetFrameTime()));
    if (mVelocity.y < 0.0f && (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_BOUNCE)) {
        mRangeLeft = 0.0f;
    }
    if (mbHasTargetPoint && (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_DOSHM)) {
        mSHMVelocity.x -= mSHMOffset.x * projectileGetBullet(this)->mSHMFactor.x;
        mSHMVelocity.y -= mSHMOffset.y * projectileGetBullet(this)->mSHMFactor.y;
        mSHMVelocity.z -= mSHMOffset.z * projectileGetBullet(this)->mSHMFactor.z;
        vec3AddInPlace(&mSHMOffset, &mSHMVelocity);
        sVector4 offset;
        __ct__8sVector4Fv(&offset);
        matrixTransformDirection(&mSHMOffset, reinterpret_cast<const sMatrix*>(&mRight), &offset);
        vec3AddInPlace(&mPosition, &offset);
    }
    if (mpTrailEffect) {
        sMatrix unused;
        __ct__10cMatrix4x4Fv(&unused);
        const sMatrix* attach;
        if (mUnderwater) {
            sMatrix matrix;
            matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&matrix), reinterpret_cast<const cMatrix4x4*>(&mRight));
            matrixBuildRightUpForward(matrix.mRow, &mVelocity);
            attach = &matrix;
        } else {
            attach = reinterpret_cast<const sMatrix*>(&mRight);
        }
        mEmitter.setActiveInRange(static_cast<cWorldObject*>(this), &attach->mRow[3], 0.5f);
        mEmitter.setAttach(reinterpret_cast<const cAttachPoint*>(attach));
    }
    if (mPosition.x > 2048.0f || mPosition.x < -2048.0f || mPosition.z > 2048.0f || mPosition.z < -2048.0f) {
        mEmitter.clear();
        mFlags |= 0x80000;
        return 1;
    }
    if (mpModel) {
        modelPlaceAtMatrix(reinterpret_cast<cModelInstance*>(mpModel), reinterpret_cast<const sMatrix*>(&mRight));
    }
    if (mLifeTimeLeft <= 0.0f || mRangeLeft <= 0.0f) {
        u8 hitGround = 0;
        u8 hitWater = 0;
        f32 contact[16];
        sProjectileScanResult scan;
        scan.mpContact = reinterpret_cast<u32>(contact);
        mRangeLeft = getRangeFraction();
        vec4Copy(&segment.mStart, &mPrevPosition);
        if (mLifeTimeLeft <= 0.0f || mPosition.y < probeSpace.probe().mStart.y) {
            vec4Copy(&segment.mEnd, &mPosition);
        } else if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_FLAMETHROWER) {
            vec4Copy(&segment.mEnd, &mPosition);
        } else {
            vec4Copy(&segment.mEnd, &vec3Add(mPosition, vec3Divide(vec4ScaleInto(mForward, getRangeFraction()), 2.0f)));
        }
        bool inWater = projectileTestSegment(this, &segment, &probeSpace.probe(), &water, &hitGround, &hitWater);
        vec4Copy(&mPrevPosition, &segment.mEnd);
        projectileScanSegment(this, &segment, &scan);
        cObjectId id;
        if (scan.mpHitObject && (objectGetId(&id, reinterpret_cast<cUnit*>(scan.mpHitObject)), objectIdsDiffer(&id, &mSourceId))) {
            bool go = true;
            if (projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_DEPTHTRIGGER) {
                sVector4 toward = vec3Sub(objectGetMatrix(scan.mpHitObject->getBody())->mRow[3], mPosition);
                toward.y = 0.0f;
                sVector4 flat;
                vec4CopyByFloats(&flat, &mVelocity);
                flat.y = 0.0f;
                if (vec3Dot(&flat, &toward) > 0.0f) {
                    mVelocity.x *= -0.25f;
                    mVelocity.z *= -0.25f;
                    if (mVelocity.y < 0.0f) {
                        mVelocity.y *= -0.25f;
                    }
                }
                go = false;
            }
            if (go) {
                int result;
                bool face = true;
                if (scan.mpHitObject->getMaterial()) {
                    f32 rangeBonusFactor = weaponCalcRangeBonusFactor(
                        mpWeapon, vec3Length(&vec3Sub(objectGetMatrix(scan.mpHitObject->getBody())->mRow[3], mStartPosition)));
                    f32 damage = rangeBonusFactor * mPower.mDamageFactor;
                    bool apply = !projectileGetNoDamage(this);
                    if (scan.mpHitObject->isKindOf(unitGetClassDescriptor())) {
                        cUnit* unit = static_cast<cUnit*>(scan.mpHitObject);
                        if (unit->isFriendlyProjectile(this)) {
                            apply = false;
                            if (unit->isKindOf(characterGetClassDescriptor())) {
                                mbHitFriendlyCharacter = 1;
                            }
                        }
                        if (gameIsNetworkGame(&gGame) && !(weaponGetType(mpWeapon)->Flags & 0x2000) && unitIsRemote(unit)) {
                            apply = false;
                        }
                    }
                    if (apply) {
                        cReflect* owner = objectFindById(&mSourceId);
                        cUnit* attacker = owner->isKindOf(unitGetClassDescriptor()) ? static_cast<cUnit*>(owner) : 0;
                        cUnit* victim = scan.mpHitObject->isKindOf(unitGetClassDescriptor()) ? static_cast<cUnit*>(scan.mpHitObject) : 0;
                        result = scan.mpHitObject->getMaterial()->takeDamage(damage, static_cast<cWorldObject*>(this), 0, 0, &intensity);
                        if (victim && unitGetPlayer(victim)) {
                            if (controllerGetInvulnerableTime(reinterpret_cast<cPlayerController*>(unitGetPlayer(victim))) > 0.0f) {
                                face = false;
                            }
                            if ((projectileGetBullet(this)->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED) &&
                                projectileGetBullet(this)->mMaxWarningDistance > 0.0f &&
                                playerGetHUD(reinterpret_cast<cPlayerController*>(unitGetPlayer(victim)))) {
                                hudStartGuidedHitFlash(playerGetHUD(reinterpret_cast<cPlayerController*>(unitGetPlayer(victim))), projectileIsTorpedo(this));
                            }
                        }
                        if (attacker && victim && unitIsActive(attacker) &&
                            unitIsHostileTo(reinterpret_cast<cOrderUnit*>(attacker), reinterpret_cast<cOrderUnit*>(victim)) &&
                            (!unitIsInvisible(attacker) ||
                             unitCanDetectInvisOf(reinterpret_cast<cOrderUnit*>(victim), reinterpret_cast<cOrderUnit*>(attacker)))) {
                            timedUnitTableAddUnit(unitGetTimedEntryTable(victim), static_cast<cUnit*>(owner), 1.0f);
                        }
                        cReflect* target = objectFindById(&mTarget);
                        if (scan.mpHitObject == target && attacker) {
                            attacker->incrementWeaponCounter(reinterpret_cast<int>(target), reinterpret_cast<cAttachedWeapon*>(mpWeapon));
                        }
                    } else {
                        result = 2;
                    }
                } else {
                    result = 2;
                }
                if ((u8)result != 1) {
                    int surface;
                    if (face) {
                        surface = projectileMeetObject(this, &scan, result);
                    } else {
                        surface = -1;
                    }
                    if ((u8)result == 2 || (u8)result == 7) {
                        projectilePlayRicochet(this, (u8)result == 7);
                    }
                    if (mFlags & 0x80000) {
                        if (scan.mpSegment) {
                            vec4Copy(&mPosition, &scan.mPosition);
                        }
                        detonate((u8)surface, intensity);
                        if (((u8)result == 2 || (u8)result == 7) && projectileGetBullet(this)->mHitNoDamageRicochetEffect) {
                            projectilePlayNoDamageRicochet(this);
                        }
                    }
                    return 1;
                }
                if (hitGround || hitWater) {
                    onTerrainHit(inWater, probeSpace.probe(), water, segment);
                }
            }
        } else if (hitGround && !projectileIsTorpedo(this)) {
            detonate((u8)probeSpace.probe().mHit.getSurface(), intensity);
        } else if (hitWater || (hitGround && projectileIsTorpedo(this))) {
            onTerrainHit(inWater, probeSpace.probe(), water, segment);
        }
    }
    sMatrix* matrix = objectGetMatrix(&static_cast<cWorldObject&>(*this));
    cObjectId self;
    objectGetId(&self, reinterpret_cast<const cUnit*>(&static_cast<cWorldObject&>(*this)));
    mSounds.update(objectIdGetValue(&self), &matrix->mRow[3]);
    if (mpModel) {
        modelSetUnderwaterVisibleFlag(mpModel, mUnderwater);
    }
    return 1;
}

// the flame's object scan: a sphere at the shot whose radius grows from mJetStartScale to mJetEndScale over the
// life, burning what it touches; the flame stops when that ended it. The record finds nothing
void cFlameProjectile::scanObjects(void* state) {
    f32 life;
    f32 fraction = 0.0f;
    psCopyVec4(&mQuerySphere, &mPosition);
    sProjectileBase* bullet = mpBullet;
    life = bullet->mMaxLifeTime;
    if (__fabsf(life) > 1e-5f) {
        f32 zero = 0.0f;
        f32 t = 1.0f - mLifeTimeLeft / life;
        t = clampInPlace(t, zero, 1.0f);
        fraction = t;
    }
    f32 jetStartScale = bullet->mJetStartScale;
    mQuerySphere.w = fraction * (bullet->mJetEndScale - bullet->mJetStartScale) + jetStartScale;
    worldQuerySphere(gWorld, &mQuerySphere, mpBullet->mCollideWith, reinterpret_cast<bool (*)(sVector4*, void*)>(flameQueryCallback),
                     this, 3);
    if (mFlags & 0x80000) {
        detonateFull(0xFF);
    }
    static_cast<sProjectileScanResult*>(state)->mpHitObject = 0;
}

// the object scan along the segment of the record (the nearest hit point is kept): a vertical segment asks
// the trees at its x and z
void cProjectile::scanObjects(void* state) {
    sProjectileScanResult* scan = static_cast<sProjectileScanResult*>(state);
    const sSegment* segment = scan->mpSegment;
    f32 z;
    f32 x = segment->mStart.x;
    if (x == segment->mEnd.x && (z = segment->mStart.z, z == segment->mEnd.z)) {
        f32 xz[2];
        xz[0] = x;
        xz[1] = z;
        worldQueryTrees(gWorld, xz, mpBullet->mCollideWith,
                        reinterpret_cast<bool (*)(void*, void*)>(worldQueryKeepNearestHitPoint), scan, 3);
    } else {
        worldQueryTreesSegment(gWorld, &segment->mStart, mpBullet->mCollideWith,
                    reinterpret_cast<int (*)(void*, void*)>(worldQueryKeepNearestHitPoint), scan, 3);
    }
}

// the shot's placing: under water nothing (5); else at the probe's hit, or at its start when it
// hit nothing (4, the ground)
extern "C" u8 projectilePlaceAtHit(cProjectile* self, int water, cGroundProbe probe, sWaterHit hit) {
    if (water) {
        return 5;
    }
    if (probe.mHit.isHit()) {
        psCopyVec4(&self->mPosition, &probe.mHit.mPosition);
    } else {
        psCopyVec4(&self->mPosition, &probe.mStart);
    }
    return 4;
}

#pragma sym on
#include "game/cProjectileImpl.h"

extern f32 gFrameRate;                    // 60.0 (cGameLoop)
// the flame's speed after glancing off the ground (read here only, never written)
extern const f32 kFlameGlanceSpeedDivisor;

// the flame meets the ground (not the water): it glances off, along the ground and back toward where it came
// from at a fixed speed (bit 0 of mFlags14C marks it); otherwise the shot meets it as any shot and stops (4)
void cFlameProjectile::onTerrainHit(int water, cGroundProbe probe, sWaterHit hit, sSegment segment) {
    if (projectilePlaceAtHit(this, water, probe, hit) == 5) {
        psCopyVec4(&mPosition, &hit.mPosition);
    }
    if (probe.mHit.isHit() && hit.mPosition.y != -1.0f && !water) {
        sVector4 back = psSub3Pairs(segment.mStart, segment.mEnd);
        sVector4 normal = probe.mHit.mNormal;
        sVector4 push = psScale4(normal, -psDot3(&back, &normal));
        sVector4 along = psAdd3(back, push);
        sVector4 reverse = psScale4(along, -1.0f);
        f32 rate = gFrameRate;
        sVector4 velocity = psScale4(reverse, rate / kFlameGlanceSpeedDivisor);
        psCopyVec4(&mVelocity, &velocity);
        mFlags14C |= 1;
    } else {
        projectileMeetProbeHit(this, &probe, water);
        if (mFlags & 0x80000) {
            detonateFull(4);
        }
    }
}

// the shot meets the ground or the water: it is placed and meets the probe's hit; a shot
// that ends there stops with the hit's surface, a water hit plays the bullet's impact at the water's surface unless the
// bullet has a water impact burst
void cProjectile::onTerrainHit(int water, cGroundProbe probe, sWaterHit hit, sSegment segment) {
    projectilePlaceAtHit(this, water, probe, hit);
    s8 surface = projectileMeetProbeHit(this, &probe, water);
    if (mFlags & 0x80000) {
        matrixBuildUpForwardRight(reinterpret_cast<sMatrix*>(&mRight), &gAxisY);
        detonateFull((u8)surface);
    } else if (water && !(mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_WATERIMPACTBURST) && mpBullet->mImpactTable) {
        sMatrix matrix = *reinterpret_cast<const sMatrix*>(&mRight);
        psCopyVec4(&matrix.mRow[3], &hit.mPosition);
        impactPlayAtMatrix(mpBullet->mImpactTable, surface, &matrix,
                           reinterpret_cast<cOrderUnit*>(static_cast<cWorldObject*>(this)), mSourceId,
                           reinterpret_cast<int>(&mPower), 1.0f);
    }
}

// the bullet's hit-no-damage ricochet effect at the shot, when in view
extern "C" void projectilePlayNoDamageRicochet(cProjectile* self) {
    if (isSphereInFrustum(0, &self->mPosition, 0, 0.0f)) {
        cEffectHandle handle;
        gEffectManager->start(reinterpret_cast<const cEffectDef*>(self->mpBullet->mHitNoDamageRicochetEffect), &handle, 0, 0, 0);
        handle.setAttachPoint(reinterpret_cast<const cAttachPoint*>(&self->mRight));
    }
}

// the current view sees the model unless its per-view mask excludes it (cWorldObject::draw's, cWorldObject)
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

// draws the model in the light colour (unless the current view does not see it)
void cProjectile::draw() {
    cAnimatedModel* model = mpModel;
    if (model && isSeenInView(model->mFlags, gCurrentView->mId)) {
        gMaterialColour[0] = mLightColour[0];
        gMaterialColour[1] = mLightColour[1];
        gMaterialColour[2] = mLightColour[2];
        gMaterialColour[3] = mLightColour[3];
        model->placeJoints();
        modelDrawJoints(model, 0, 0);
    }
}

// the damage source's position: where the shot was a second ago (the position less the velocity)
void cProjectile::getPosition(sVector4* out) {
    sVector4 position = psSub3Pairs(mPosition, mVelocity);
    psCopyVec4(out, &position);
}

// the bullet's damage factor for the target's damage types, under water times its
// mUnderwaterDamageFactor; clamped to -65536 .. 65535
f32 cProjectile::getDamageFactor(int unused, const u32* damageTypes, const f32* damageFactors, int count, f32 defaultFactor) {
    f32 factor = bulletDamageFactor(mpBullet, unused, reinterpret_cast<const s32*>(damageTypes), damageFactors, count,
                                    defaultFactor);
    if (mUnderwater) {
        factor *= mpBullet->mUnderwaterDamageFactor;
    }
    factor = clampByOd(factor, -65536.0f, 65535.0f);
    return factor;
}

u32 cProjectile::hasDamageType(int what) {
    return bulletHasDamageType(mpBullet, what);
}

// a shot of `bullet` from the pools (a flame for a flamethrower bullet, 0x1D0 bytes; else 0x198). A guided
// shot keeps its target only when the weapon's preferred target types take the target's model, and drops it when it
// is an air vehicle and the weapon belongs to one
extern "C" cProjectile* projectileCreate(sProjectileBase* bullet, const cMatrix4x4* matrix, cObjectId* target,
                                    const cObjectId* owner, u32 flags, cWeapon* weapon) {
    if ((s32)target->mValue != gNoObject[0] && bullet && (bullet->mObjFlags & sProjectileBase::BULLETFLAG_GUIDED)) {
        cWorldObject* found = static_cast<cWorldObject*>(findObject(*target));
        u32 types = weapon->mpType->PreferredTargetType & 0xFFFDE3DC;
        if (!found || !(types & found->getRenderable()->getModel()->mShapeFlags)) {
            target->mValue = gNoObject[0];
        }
        if (found->isKindOf(&cAirVehicle::sClass) &&
            static_cast<cAirVehicleController&>(static_cast<cAirVehicle&>(*found)).isGroundState() && weapon &&
            weapon->mpOwner->isKindOf(&cAirVehicle::sClass)) {
            target->mValue = gNoObject[0];
        }
    }
    cProjectile* shot;
    if (bullet->mObjFlags & sProjectileBase::BULLETFLAG_FLAMETHROWER) {
        shot = new (gFlameProjectilePoolList) cFlameProjectile(bullet, matrix, *target, *owner, flags, weapon);
    } else {
        shot = new (gProjectilePoolList) cProjectile(bullet, matrix, *target, *owner, flags, weapon);
    }
    return shot;
}

// the squared distance between two points, through the difference vector (a local of the inline)
static inline f32 distanceSqOf(const sVector4& a, const sVector4& b) {
    sVector4 delta = psSub3Pairs(a, b);
    return psLengthSq3(&delta);
}

// the squared distance a speed (squared) covers in a time
static inline f32 reachSqIn(f32 speedSq, f32 time) {
    speedSq *= time;
    speedSq *= time;
    return speedSq;
}

// the incoming-shot message to the target (or `object`) once the bullet's reaction time has passed and the
// shot is within its mTimeToSendIncomingMessage of it (a shotgun cone: at once); sent once (mbIncomingSent)
extern "C" void projectileSendIncoming(cProjectile* self, cWorldObject* object) {
    cWorldObject* target = 0;
    if (object) {
        target = object;
    } else if ((s32)self->mTarget.mValue != gNoObject[0]) {
        target = static_cast<cWorldObject*>(findObject(self->mTarget));
    }
    if (target && self->mpBullet->mMaxLifeTime - self->mLifeTimeLeft > self->mpBullet->mReactionTime) {
        f32 distance = distanceSqOf(self->mPosition, target->mPosition);
        const sVector4* velocity = self->getVelocity();
        f32 reach = reachSqIn(psLengthSq3(velocity), self->mpBullet->mTimeToSendIncomingMessage);
        if (distance < reach ||
            (self->mpBullet->mObjFlags & sProjectileBase::BULLETFLAG_SHOTGUN_CONE)) {
            cIncomingProjectileMessage message(self->mId, self->mSourceId, reinterpret_cast<u32>(self->mpWeapon));
            message.dispatch(&static_cast<cMsgQueue&>(*target));
            self->mbIncomingSent = 1;
        }
    }
}

// the dodge message to the target: a target the local player commands within the bullet's warning distance;
// any other once, inside the roll dodge range, at the bullet's dodge chance (percent)
extern "C" void projectileSendDodge(cProjectile* self) {
    sProjectileBase* bullet;
    if ((s32)self->mTarget.mValue == gNoObject[0]) {
        return;
    }
    cWorldObject* target = static_cast<cWorldObject*>(findObject(self->mTarget));
    if (!target) {
        return;
    }
    bool send = false;
    sVector4 delta = psSub3Pairs(target->mPosition, self->mPosition);
    f32 distance = psLengthSq3(&delta);
    if (unitIsCommandedByLocalPlayer(reinterpret_cast<sPlayerManager*>(gPlayerControllers), reinterpret_cast<cPhysicsObject*>(target))) {
        if (distance < self->mpBullet->mMaxWarningDistance * self->mpBullet->mMaxWarningDistance) {
            send = true;
        }
    } else if (!self->mbDodgeChanceRolled) {
        bullet = self->mpBullet;
        if (distance > bullet->mRollDodgeMin * bullet->mRollDodgeMin &&
            distance < bullet->mRollDodgeMax * bullet->mRollDodgeMax) {
            if ((f32)randomU32Below(100) < bullet->mDodgeChance) {
                send = true;
            }
            self->mbDodgeChanceRolled = 1;
        }
    }
    if (send) {
        cProjectileDodgeMessage message(0, self->mId, distance);
        message.dispatch(&static_cast<cMsgQueue&>(*target));
    }
}

// the roll-dodge message to an air vehicle target inside the roll dodge range that can roll away (high enough
// for an aimed shot, flown by a player or able to roll), which then loses the shot's lock
extern "C" void projectileSendRollDodge(cProjectile* self) {
    if ((s32)self->mTarget.mValue == gNoObject[0]) {
        return;
    }
    cReflect* found = findObject(self->mTarget);
    if (found && found->isKindOf(&cAirVehicle::sClass)) {
        cAirVehicle* air = static_cast<cAirVehicle*>(found);
        f32 distance = distanceSqOf(self->mPosition, air->mPosition);
        if (distance > self->mpBullet->mRollDodgeMin * self->mpBullet->mRollDodgeMin &&
            distance < self->mpBullet->mRollDodgeMax * self->mpBullet->mRollDodgeMax) {
            if ((self->mLoseLockHeight > 0.0f && airVehicleIsBelowMissileLoseLockHeight(air)) ||
                (air->mRemote ? air->mbRollStartedRecently : rollStartedRecently(air->mpFlightPhysics)) ||
                unitIsInvulnerable(reinterpret_cast<cMovingUnit*>(air))) {
                cProjectileDodgeMessage message(1, self->mId, 0.0f);
                message.dispatch(&static_cast<cMsgQueue&>(*air));
                self->mTarget.mValue = gNoObject[0];
            }
        }
    }
}

// the time between the incoming warnings at that distance
extern "C" f32 projectileGetWarningInterval(cProjectile* self, f32 distance) {
    f32 fraction = projectileGetWarningFraction(self, distance);
    f32 atMinimum = self->mpBullet->mTimeBetweenWarningsAtMinDistance;
    return fraction * (self->mpBullet->mTimeBetweenWarningsAtMaxDistance - self->mpBullet->mTimeBetweenWarningsAtMinDistance) + self->mpBullet->mTimeBetweenWarningsAtMinDistance;
}

// how far into the warning range the shot is: 1 at mMaxWarningDistance and beyond, 0 inside the target's
// model radius (mMinWarningDistance without a target model)
extern "C" f32 projectileGetWarningFraction(cProjectile* self, f32 distance) {
    if (distance >= self->mpBullet->mMaxWarningDistance) {
        return 1.0f;
    }
    f32 minimum = self->mpBullet->mMinWarningDistance;
    if ((s32)self->mTarget.mValue != gNoObject[0]) {
        cWorldObject* target = static_cast<cWorldObject*>(findObject(self->mTarget));
        if (target && target->getModel()) {
            minimum = target->getModel()->mBoundingRadius;
        }
    }
    if (distance <= minimum) {
        return 0.0f;
    }
    f32 fraction = (distance - minimum) / (self->mpBullet->mMaxWarningDistance - minimum);
    return clampByOd(fraction, 0.0f, 1.0f);
}

// the weapon's power values for the shot
extern "C" void projectileSetPowerFromWeapon(cProjectile* shot, cWeapon* weapon) {
    if (weapon) {
        shot->mPower.mDamageFactor = advancedWeaponGetDamageScale(static_cast<cAdvancedWeapon*>(weapon));
        shot->mPower.mChargeScale = advancedWeaponGetChargeScale(static_cast<cAdvancedWeapon*>(weapon));
        shot->mPower.mPowerLimit = advancedWeaponGetPowerLimit(static_cast<cAdvancedWeapon*>(weapon));
    }
}

extern "C" cShotPower* projectileGetPower(cProjectile* shot) {
    return &shot->mPower;
}

cShotPower::cShotPower() {
    mChargeScale = 1.0f;
    mDamageFactor = 1.0f;
    mPowerLimit = 1.0f;
}

// a running-depth shot falls to the depth under the ground height (or by the gravity step above it) and
// turns level
extern "C" void projectileFollowRunningDepth(cProjectile* self) {
    f32 ground = objectQueryGroundHeight(&static_cast<cWorldObject&>(*self));
    if (self->mPosition.y > ground) {
        f32 gravityStep = gGravityStep;
        self->mVelocity.y += gravityStep;
    } else {
        sProjectileBase* bullet = self->mpBullet;
        f32 depth = ground - bullet->mRunningDepth;
        f32 offset = depth - self->mPosition.y;
        self->mVelocity.y = offset * bullet->mFloatFactor + self->mVelocity.y;
        self->mVelocity.y = self->mVelocity.y * (1.0f - bullet->mFloatFactor / 2.0f);
    }
    sVector4 forward = self->mForward;
    forward.y = 0.0f;
    matrixBuildRightUpForward(&self->mRight, &forward);
}

// ---- the inlines the update calls, the inline virtuals and the factory ----

extern "C" u32 objectIdGetValue(const cObjectId* id) {
    return id->mValue;
}

// the two ids differ
extern "C" bool objectIdsDiffer(const cObjectId* a, const cObjectId* b) {
    return a->mValue != b->mValue;
}

// from + (to -) * t over xyz, w from `from`
extern "C" sVector4 vec3Lerp(const sVector4& from, const sVector4& to, f32 t) {
    return psLerp3Value(from, to, t);
}

// v's x and y turned by angle (radians); returns v
extern "C" sVector4* vec2Rotate(sVector4* v, f32 angle) {
    f32 sine = (f32)sin(angle);
    f32 cosine = (f32)cos(angle);
    f32 y = v->y;
    f32 x = v->x;
    v->x = cosine * x - sine * y;
    v->y = sine * x + cosine * y;
    return v;
}

// out.xyz = v.xyz / divisor (0 when the divisor is not above 1e-6), out.w = v.w
extern "C" sVector4 vec3Divide(const sVector4& v, f32 divisor) {
    sVector4 out;
    if (divisor > 1e-6f) {
        f32 scale = 1.0f / divisor;
        out.x = v.x * scale;
        out.y = v.y * scale;
        out.z = v.z * scale;
    } else {
        out.z = 0.0f;
        out.y = 0.0f;
        out.x = 0.0f;
    }
    out.w = v.w;
    return out;
}

extern "C" sProjectileBase* projectileGetBullet(cProjectile* self) {
    return self->mpBullet;
}

f32 cProjectile::getRangeFraction() {
    return kProjectileReachFactor;
}

void cProjectile::detonateFull(int what) {
    detonate(what, 1.0f);
}

f32 cFlameProjectile::getRangeFraction() {
    return 0.5f;
}

extern "C" int projectileGetNoDamage(cProjectile* self) {
    return self->mFlag18B;
}

// a guided running-depth bullet (a torpedo)
extern "C" int projectileIsTorpedo(cProjectile* self) {
    return (self->mpBullet->mObjFlags & (sProjectileBase::BULLETFLAG_RUNNINGDEPTH | sProjectileBase::BULLETFLAG_GUIDED)) ==
           (sProjectileBase::BULLETFLAG_RUNNINGDEPTH | sProjectileBase::BULLETFLAG_GUIDED);
}

sDamageSource* cProjectile::getDamageSource() {
    return static_cast<sDamageSource*>(this);
}

u8 cProjectile::getLifeState() {
    return mFlags14C;
}

void* cProjectile::getVelocityInterface() {
    return static_cast<cVelocityInterface*>(this);
}

// the factory makes nothing
cReflect* cProjectile::create(const cObjectCreateArgs* args) {
    return 0;
}
