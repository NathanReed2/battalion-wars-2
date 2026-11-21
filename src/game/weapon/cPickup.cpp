// Pickups: the reflection of sPickupBase and cPickupReflected, and cPickup, the collectable in the world (its
// construction from a base, the falling / floating / hovering updates, the army sign-ups, collection and the net tables).
// The static initialiser and sPickupBase's destructor are cPickupInit (one translation unit with this one).
#include "game/sPickupBase.h"
#include "game/cPickupReflected.h"
#include "game/cPickup.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/cFixedPoolLists.h"
#include "game/cAnimatedModel.h"
#include "game/cWorld.h"
#include "game/cUnit.h"
#include "game/cCharacter.h"
#include "game/cVehicle.h"
#include "game/cAirVehicle.h"
#include "game/sAirVehicleBase.h"
#include "game/sProbeMaterial.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cSaveData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/net/cPickupClaimLostMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "MSL/math.h"
#include "MSL/cmath"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"
#include "game/frame_time.h"
#include "game/cWorldObject.h"
#include "game/cCubicCurve.h"
#include "game/cWorldQuadtree.h"
#include "game/soundEngine.h"
#include "game/cSoundBase.h"

static inline void copyVectorHiFirst(void* dst, const void* src) { psCopyVec4HiFirst(dst, src); }
static inline void turnAboutY(void* m, f32 sine, f32 cosine) { psMatrixRotateYRow0FirstSinCos(m, sine, cosine); }

extern cPickupPoolList gPickupPoolList;           // the pickups' pool list (cPoolListRegistry)
extern cSaveData gSaveData;           // save data: mCursor's bits are the gold coins collected
extern f32 gFrameTime;                    // one frame (1/60 s)
extern f32 gGravityStep;                    // the fall speed gained in one frame (cGameLoop)
extern f32 gGameTime;                    // the game time (seconds)
extern const f32 kNearlyOne;

// The table of the bases (index sPickupBase::mTableIndex) and the table of the pickups by net index (cPickupInit defines
// them).
extern sPickupBase* gPickupBases[16];
extern cPickup* gPickupNetTable[250];
extern u8 gPickupBaseCount;                     // the number of bases in the table
extern u32 gPickupNextNetIndex;                    // the next net index of a pickup the host makes
extern u32 gPickupNetIndexCursor;                    // the net index search's start
extern u32 gPickupCoinCount;                    // the number of gold coins made

extern "C" {
f32 objectQueryGroundHeight(cWorldObject* object);
f32 gameGetTime();
void objectSetLightColourFromColour(cWorldObject* object, u8* colour, f32 factor, f32 saturation);
int unitHasLocalPlayer(cUnit* unit);
int unitIsCommandedByLocalPlayer(cPlayerControllers* root, cWorldObject* object);
u32 soundPlay(cSoundBase* sound, u32 tag, void* owner, const sVector4* position, void (*callback)(void*), int userData,
              int unscaled, int forceTv);

cPickup* pickupDrop(cUnit* unit, const sPickupBase* base, const sVector4* position, const sVector4* velocity, u16 flags);
cPickup* pickupSpawnRemoteDrop(u8 netIndex, u8 baseIndex, const sVector4* position, const sVector4* velocity, int toss);
void holderSetUnitForArmy(cPickup* pickup, cOrderUnit* unit);
void pickupClearSignUp(cPickup* pickup, cOrderUnit* unit);
void pickupCollect(cPickup* pickup, cUnit* unit);
u8 pickupGetNetIndex(cPickup* pickup);
}

REFLECT_REGISTER_PROPERTY(sPickupBase)

REFLECT_SAVE(sPickupBase)

inline sPickupBase::sPickupBase() {
    mModel = 0;
    mHitSoundBase = 0;
    mType = 0;
    mData = 0;
    mRotationRate = 0.0f;
    mCollideType = 0x100000;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mDespawnTimeOut = 10.0f;
    mAutoRespawnTime = 0.0f;
    mAbsoluteHeight = 0.0f;
    mActiveEffectStartTime = 1.0f;
    mFallSpeed = 1.0f;
    mFallTime = 20.0f;
    mRiseSpeed = 1.0f;
    mRiseTime = 10.0f;
    mSpawnEffect = 0;
    mActiveEffect = 0;
    mHitEffect = 0;
    mDespawnEffect = 0;
}

REFLECT_CREATE(sPickupBase)

REFLECT_ISKINDOF(sPickupBase, cBase)

REFLECT_RESOLVE(sPickupBase, cBase)

REFLECT_GET_CLASS(sPickupBase)

REFLECT_PROPERTIES(sPickupBase, cBase)

REFLECT_REGISTER_PROPERTY(cPickupReflected)

REFLECT_SAVE(cPickupReflected)

REFLECT_CREATE(cPickupReflected)

REFLECT_ISKINDOF(cPickupReflected, cWorldObject)

REFLECT_RESOLVE(cPickupReflected, cWorldObject)

REFLECT_GET_CLASS(cPickupReflected)

REFLECT_PROPERTIES(cPickupReflected, cWorldObject)

bool cPickup::isKindOf(const cClassDescriptor* descriptor) const {
    if (&cPickup::sClass == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

// the rotation rate per frame; the base files itself in the table
void sPickupBase::onLevelLoaded() {
    f32 frame = gFrameTime;
    mRotationRate = mRotationRate * frame;
    mTableIndex = gPickupBaseCount;
    gPickupBases[gPickupBaseCount] = this;
    gPickupBaseCount++;
}

int sPickupBase::getPool() {
    return 0;
}

void sPickupBase::endCreate() {
}

int cPickupReflected::getPool() {
    return 0;
}

void cPickupReflected::endCreate() {
}

cPickupReflected::cPickupReflected() {
    mBase = 0;
    mState = 0;
    mpPickup = 0;
}

// makes the pickup at the object's position
void cPickupReflected::onLevelLoaded() {
    mpPickup = pickupCreate(mBase, &mPosition, mState);
    if (mpPickup) {
        mpPickup->mpReflected = this;
    }
}

void pickupReflectedSpawn(cPickupReflected* object) {
    if (object->mpPickup) {
        pickupSpawn(object->mpPickup);
    }
}

void pickupReflectedDespawn(cPickupReflected* object) {
    if (object->mpPickup) {
        pickupDespawn(object->mpPickup);
    }
}

void pickupResetTables() {
    int i;
    for (i = 0; i < 250; i++) {
        gPickupNetTable[i] = 0;
    }
    gPickupNextNetIndex = 0;
    gPickupCoinCount = 0;
    gPickupBaseCount = 0;
}

inline void* cPickup::operator new(unsigned long size) {
    return gPickupPoolList.alloc(size);
}

// a pickup of the level (state: ePickupState); the host numbers it for the net
cPickup* pickupCreate(const sPickupBase* base, const sVector4* position, int state) {
    sVector4 velocity = gOrigin;
    sVector4 at = *position;
    if (base->mAbsoluteHeight > 0.0f) {
        at.y = base->mAbsoluteHeight;
    }
    cPickup* pickup = new cPickup(const_cast<sPickupBase*>(base), &at, &velocity, state, 0);
    if (pickup && gGame.mIsNetworkGame) {
        gPickupNetTable[pickup->mNetIndex = gPickupNextNetIndex] = pickup;
        gPickupNextNetIndex++;
    }
    return pickup;
}

// a pickup a unit drops (thrown with the velocity); in a net game the machine that makes it tells the others
cPickup* pickupDrop(cUnit* unit, const sPickupBase* base, const sVector4* position, const sVector4* velocity, u16 flags) {
    cPickup* pickup = 0;
    if (base->mType != 5) {
        if (gGame.mIsNetworkGame) {
            if (!unit->mRemote) {
                pickup = new cPickup(const_cast<sPickupBase*>(base), position, const_cast<sVector4*>(velocity), 1, flags | 8);
                if (pickup) {
                    pickupTakeNetIndex(pickup);
                    cNetObjectTable* net = gGame.mpSession->mpMessages;
                    net->sendPickupDrop(pickupGetNetIndex(pickup), base->mTableIndex,
                                         (const sNetVec4*)&pickup->mPosition, (const sNetVec4*)&pickup->mVelocity,
                                         (flags >> 4) & 1);
                }
            }
        } else if (!unitHasLocalPlayer(unit) || gGame.mNumPlayers > 1) {
            pickup = new cPickup(const_cast<sPickupBase*>(base), position, const_cast<sVector4*>(velocity), 1, flags | 8);
        }
    }
    return pickup;
}

// a dropped pickup another machine made
cPickup* pickupSpawnRemoteDrop(u8 netIndex, u8 baseIndex, const sVector4* position, const sVector4* velocity, int toss) {
    u16 flags;
    sPickupBase* base = gPickupBases[baseIndex];
    cPickup* pickup = 0;
    if (base->mType != 5) {
        flags = 8;
        if (toss) {
            flags = 0x18;
        }
        pickup = new cPickup(base, position, const_cast<sVector4*>(velocity), 1, flags);
        if (pickup) {
            pickup->mNetIndex = netIndex;
            gPickupNetTable[netIndex] = pickup;
        }
    }
    return pickup;
}

// the first free net index of this machine's share (the players take turns); 0 when the table is full
int pickupTakeNetIndex(cPickup* pickup) {
    u8 i = 0;
    u8 step = gGame.mNumPlayers;
    for (; i < 250; i += step) {
        gPickupNetIndexCursor += step;
        u8 index = gPickupNetIndexCursor + gGame.mpSession->getLocalPlayer();
        if (!gPickupNetTable[index]) {
            pickup->mNetIndex = index;
            gPickupNetTable[index] = pickup;
            return 1;
        }
    }
    return 0;
}

// the end at the origin
static inline void endAtOrigin(sVector4* end) {
    psCutPad(end);
    copyVector(end, &gOrigin);
}

static inline void pickupResetProbe(cGroundProbe* probe) {
    copyVectorHiFirst(&probe->mStart, &gOrigin);
    probe->mStart.y = -1.0f;
    copyVectorHiFirst(&probe->mAim, &gAxisY);
    copyVector(&probe->mHit.mPosition, &gOrigin);
    probe->mHit.mPosition.y = -1.0f;
    copyVector(&probe->mHit.mNormal, &gAxisY);
    probe->mHit.mCellX = 0;
    probe->mHit.mCellZ = 0;
    probe->mHit.mColour[0] = gProbeColour[0];
    probe->mHit.mColour[1] = gProbeColour[1];
    probe->mHit.mColour[2] = gProbeColour[2];
    probe->mHit.mColour[3] = gProbeColour[3];
    probe->mHit.mpObject = 0;
    probe->mHit.mMask = 15;
    probe->mHit.mFlags = 0;
    probe->mObjectId = gNoObject[0];
    endAtOrigin(&probe->mEnd);
    probe->mEnd.y = -1.0f;
    probe->mFlag = 0;
}

// x, at least lo
static inline f32 atLeast(f32 x, f32 lo) {
    return (x - lo) >= 0.0f ? x : lo;
}

// flags 0x100 tosses it in a random direction
cPickup::cPickup(sPickupBase* base, const sVector4* position, sVector4* velocity, int state, u16 flags)
    : mpBase(base), mState(0), mFlags(flags), mSpinAngle(0.0f), mSoundHandle(0), mProbe(cGroundProbe::kIdFirst), mVelocity(*velocity) {
    mCurrentEffect = -1;
    mSpinRate = 1.0f;
    mNetIndex = 0xFF;
    mCoinIndex = 0xFF;
    mpReflected = 0;
    psCopyMtx44(&mRight, &gIdentityMatrix);
    psCopyVec4(&mPosition, position);
    mPosition.w = 1.0f;
    if (flags & 0x100) {
        sVector4 toss;
        toss.x = 0.0f;
        toss.y = 8.0f;
        toss.z = 1.0f;
        toss.w = 1.0f;
        psCopyVec4(&mVelocity, &toss);
        f32 angle = randomFloatBelow(6.2831855f);
        f32 x, z;
        f32 s = sin(angle);
        f32 c = cos(angle);
        x = mVelocity.x;
        z = mVelocity.z;
        mVelocity.z = c * z - s * x;
        mVelocity.x = s * z + c * x;
        mSpinRate = 8.0f;
    }
    pickupResetProbe(&mProbe);
    pickupClearSignUps(this);
    if (mpBase->mModel) {
        mpModel = (cAnimatedModel*)new cModelInstance(mpBase->mModel, this, 0);
    }
    modelSetShapeFlags((cModelInstance*)mpModel, mpBase->mCollideType);
    f32 water = gWorldInstance->mWaterLevel;
    if (mPosition.y < water) {
        f32 under = water - 5.0f * mpModel->mBoundingRadius;
        if (mPosition.y < under) {
            mPosition.y = under;
        }
    }
    f32 ground = objectProbeGroundHeight(this);
    cObject::mFlags |= 0x1000;
    mPosition.y = maxByDifference(mPosition.y, ground);
    if (mpBase->mType == 5) {
        if (gPickupCoinCount < 32) {
            mCoinIndex = gPickupCoinCount;
            gPickupCoinCount++;
            if (gSaveData.mCursor.isSet(mCoinIndex)) {
                state = 3;
            }
        } else {
            state = 3;
        }
    }
    if (state == 1) {
        pickupSpawn(this);
    }
    psCopyVec4(&mSpawnPosition, &mPosition);
    if (mFlags & 0x10) {
        mFallDeadline = mpBase->mFallTime + gameGetTime();
    }
}

cPickup::~cPickup() {
    pickupStopSound(this);
}

void pickupStopSound(cPickup* pickup) {
    soundHandleLetPlayOut(&pickup->mSoundHandle);
}

// out = a x b over xyz
static inline void cross3(sVector4& out, const sVector4& a, const sVector4& b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

// scales xyz to length 1 (0 when shorter than 1e-6)
static inline void normalizeXyz(sVector4& v) {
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

// normalizeXyz through psSqrtNewton for pickupUpdateSignUps
static inline void normalizeXyzNewton(sVector4& v) {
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

// the pickup's matrix: turned about y by its angle (which the base's rotation rate advances, faster after a
// toss), up from the probe's aim
void pickupTurn(cPickup* pickup) {
    sVector4 position = pickup->mPosition;
    if (pickup->mpBase->mRotationRate) {
        f32 rate = pickup->mpBase->mRotationRate;
        pickup->mSpinAngle = pickup->mSpinRate * rate + pickup->mSpinAngle;
        pickup->mSpinAngle = fmod(pickup->mSpinAngle, 6.2831855f);
        pickup->mSpinRate = pickup->mSpinRate - (pickup->mSpinRate - 1.0f) / 7.0f;
    }
    psCopyMtx44(&pickup->mRight, &gIdentityMatrix);
    f32 angle = pickup->mSpinAngle;
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    turnAboutY(&pickup->mRight, sine, cosine);
    psCopyVec4(&pickup->mUp, &pickup->mProbe.mAim);
    cross3(pickup->mRight, pickup->mUp, pickup->mForward);
    pickup->mForward.w = 0.0f;
    pickup->mUp.w = 0.0f;
    pickup->mRight.w = 0.0f;
    normalizeXyz(pickup->mRight);
    pickup->cObject::mFlags |= 0x60000;
    cross3(pickup->mForward, pickup->mRight, pickup->mUp);
    pickup->mForward.w = pickup->mRight.w;
    psCopyVec4(&pickup->mPosition, &position);
}

// under the water it sinks to the ground, held up by the water the deeper it is; at the surface it floats
void pickupUpdateInWater(cPickup* pickup) {
    f32 water = gWorldInstance->mWaterLevel;
    if (water >= 0.0f) {
        sVector4 step = psScale4XyFirst(pickup->mVelocity, frameTime());
        psAddVec3ToPairs(&pickup->mPosition, &step);
        f32 ground = objectProbeGroundHeight(pickup);
        if (pickup->mPosition.y < ground) {
            pickup->mPosition.y = ground;
            psCopyVec4(&pickup->mVelocity, &gOrigin);
        } else if (pickup->mPosition.y < water) {
            f32 frame = gFrameTime;
            f32 depth = (water - pickup->mPosition.y) / (2.0f * pickup->mpModel->mBoundingRadius);
            depth = clampInPlace(depth, 0.0f, 1.0f);
            f32 lift = 9.0f * depth;
            pickup->mVelocity.y = lift * frame + pickup->mVelocity.y;
            psScaleVec4InPlace(&pickup->mVelocity, kNearlyOne);
        } else {
            f32 height = pickupFloatHeight(pickup);
            pickup->mVelocity.y = 2.0f * (water + height - pickup->mPosition.y) * frameTime() + pickup->mVelocity.y;
            psScaleVec4InPlace(&pickup->mVelocity, 0.97f);
        }
        pickupAttachEmitter(pickup);
        pickup->cObject::mFlags |= 0x60000;
        if (!(pickup->mFlags & 1)) {
            pickup->mFlags |= 1;
        }
    }
    pickupUpdateSignUps(pickup);
    pickupTurn(pickup);
}

// once at rest it finds the ground below once and takes the ground's light
void pickupUpdateLanding(cPickup* pickup) {
    cGroundProbe probe;
    if (!(pickup->mFlags & 1)) {
        psCopyVec4(&pickup->mProbe.mStart, &pickup->mPosition);
        pickup->mProbe.mScale = 2.0f * std::fabs(pickup->mVelocity.y) * frameTime() + 0.25f;
        pickup->mProbe.trace(pickup);
        if (pickup->mProbe.mStart.y >= 0.0f) {
            pickup->mPosition.y = pickup->mProbe.mStart.y;
            if (pickup->mProbe.mHit.isHit() && !(pickup->mProbe.mHit.mFlags & 0x10)) {
                sPickupBase* base = pickup->mpBase;
                objectSetLightColourFromColour(pickup, pickup->getGroundLightColour(), base->mfGroundLightFactor,
                                               base->mfGroundLightColourSaturation);
            }
            pickup->mFlags |= 0x41;
            pickupAttachEmitter(pickup);
        }
    }
    pickupUpdateSignUps(pickup);
    pickupTurn(pickup);
}

// a hovering pickup bobs over where it was made until its fall time ends
void pickupUpdateHover(cPickup* pickup) {
    if ((pickup->mFlags & 8) && pickup->mFallDeadline < gameGetTime()) {
        pickup->mFlags &= ~0x10;
        return;
    }
    pickupAttachEmitter(pickup);
    pickupUpdateSignUps(pickup);
    psCopyVec4(&pickup->mProbe.mAim, &gAxisY);
    pickupTurn(pickup);
    f32 phase = pickup->mSpinAngle;
    psCopyVec4(&pickup->mPosition, &pickup->mSpawnPosition);
    pickup->mPosition.y = 0.5f * (f32)sin(phase) + pickup->mPosition.y;
    if (!(pickup->mFlags & 0x40)) {
        cGroundProbe probe;
        probe.mHit.mMask = 1;
        psCopyVec4Pairs(probe.mStart, &pickup->mPosition);
        probe.mScale = 0.25f;
        f32 ground = pickup->traceGround(&probe);
        if (ground >= 0.0f && pickup->mPosition.y > 4.0f + ground) {
            pickup->mFlags |= 0x20;
        }
        pickup->mFlags |= 0x40;
    }
}

// a falling pickup bounces on the ground until it is slow, then lies there (or floats on the water)
void pickupUpdateFalling(cPickup* pickup) {
    cGroundProbe probe;
    probe.mHit.mMask = 1;
    psCopyVec4Pairs(probe.mStart, &pickup->mPosition);
    f32 dt = gFrameTime;
    f32 twiceFall = 2.0f * (f32)fabs(pickup->mVelocity.y);
    probe.mScale = twiceFall * dt + 0.25f;
    f32 ground = pickup->traceGround(&probe);
    dt = gFrameTime;
    sVector4 step = psScale4(pickup->mVelocity, dt);
    psAddVec3ToPairs(&pickup->mPosition, &step);
    f32 gravityStep = gGravityStep;
    pickup->mVelocity.y = pickup->mVelocity.y + gravityStep;
    if (ground >= 0.0f) {
        f32 floor = objectQueryGroundHeight(pickup);
        if (ground > floor) {
            if (pickup->mPosition.y <= ground) {
                if (pickup->mVelocity.y <= 0.0f) {
                    pickup->mVelocity.y *= -0.5f;
                    if (absf(pickup->mVelocity.y) < 2.0f) {
                        pickup->mPosition.y = ground;
                        pickup->mFlags = (pickup->mFlags | 2) & ~0x20;
                        psCopyVec4(&pickup->mVelocity, &gOrigin);
                    }
                } else {
                    pickup->mPosition.y = ground;
                    psCopyVec4(&pickup->mVelocity, &gOrigin);
                }
            }
        } else if (pickup->mPosition.y <= floor) {
            pickup->mFlags = (pickup->mFlags | 6) & ~0x20;
        }
    } else {
        pickup->mVelocity.y = 0.0f;
    }
    pickup->cObject::mFlags |= 0x60000;
    pickupAttachEmitter(pickup);
    pickupTurn(pickup);
}

int cPickup::onUpdate() {
    if (mpModel) {
        bool visible = (mpModel->mFlags & 0x3C) != 0;
        f32 now = gGameTime;
        switch (mState) {
        case 0:
            if ((mFlags & 0x80) && now > mSpawnTime) {
                pickupSpawn(this);
                return 1;
            }
            return 1;
        case 1:
            if (mFlags & 0x10) {
                pickupUpdateHover(this);
            } else if (mFlags & 2) {
                if (mFlags & 4) {
                    pickupUpdateInWater(this);
                } else {
                    pickupUpdateLanding(this);
                }
            } else {
                pickupUpdateFalling(this);
            }
            if (now > mActiveEffectTime) {
                if (visible) {
                    pickupSetEffect(this, 1);
                } else {
                    pickupSetEffect(this, -1);
                }
            }
            if ((mFlags & 8) && now > mDespawnTime) {
                pickupDespawn(this);
                pickupRemove(this, 0);
                return 1;
            }
            break;
        case 2:
            pickupRemove(this, 1);
            return 1;
        case 3:
            gPickupNetTable[mNetIndex] = 0;
            if (mpReflected) {
                mpReflected->mpPickup = 0;
            }
            delete this;
            return 0;
        }
        if (cObject::mFlags & 0x40000) {
            if (mpModel) {
                worldPlaceModel(gWorld, mpModel, &mRight, 1);
            }
            cObject::mFlags &= ~0x40000;
        }
        if (cObject::mFlags & 0x20000) {
            if (mpModel) {
                mpModel->placeJoints();
            }
            cObject::mFlags &= ~0x20000;
        }
        mEmitter.setActiveInRange(this, &mPosition, 0.5f);
        pickupAttachEmitter(this);
    }
    return 1;
}

// the unit of an army signs up with the pickup; the unit signed up before is told it lost it
void holderSetUnitForArmy(cPickup* pickup, cOrderUnit* unit) {
    cOrderUnit** slot = &pickup->mpSignedUp[unit->mArmy];
    if (*slot && *slot != unit) {
        cPickupClaimLostMessage message;
        message.mpHolder = (cOrderUnit*)pickup;
        message.dispatch((*slot)->mMessages);
    }
    *slot = unit;
}

void pickupClearSignUp(cPickup* pickup, cOrderUnit* unit) {
    pickup->mpSignedUp[unit->mArmy] = 0;
}

// the local players' units near the pickup sign up with it (an air vehicle collects a vehicle-health pickup
// from its range); a unit that went away is dropped
void pickupUpdateSignUps(cPickup* pickup) {
    cOrderUnit* signedUp;
    cOrderUnit* unit;
    bool fromAir;
    sVector4 position = pickup->mPosition;
    if (!pickup->mpBase) {
        return;
    }
    for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
        signedUp = pickup->mpSignedUp[player->mLocalSide];
        if (!player) {
            continue;
        }
        unit = (cOrderUnit*)player->mpLocalUnit;
        if (!unit) {
            continue;
        }
        bool moving;
        bool kept = false;
        moving = unit->mRect.z > 0.1f;
        fromAir = false;
        if (unit->isKindOf(&cAirVehicle::sClass) && pickup->mpBase->mType == 3) {
            fromAir = true;
        }
        if (moving || fromAir) {
            sVector4 unitPosition = unit->mPosition;
            sVector4 offset = psSub3(position, unitPosition);
            f32 distanceSq = psLengthSq3(&offset);
            if (moving && distanceSq <= 900.0f) {
                sVector4 direction = psSub3(unit->mPosition, position);
                normalizeXyzNewton(direction);
                if (psDot3(&unit->mForward, &direction) < -0.8f) {
                    holderSetUnitForArmy(pickup, unit);
                    kept = true;
                }
            }
            if (fromAir) {
                sAirVehicleBase* base = ((cAirVehicle*)unit)->mBase;
                f32 range = 0.0f;
                if (base) {
                    range = base->mPlayerOnlyPickupRange;
                }
                f32 rangeSq = range * range;
                if (distanceSq <= rangeSq) {
                    cObjectInReachMessage message((cMovingUnit*)pickup);
                    message.dispatch(unit->mMessages);
                }
            }
        }
        if (!kept && signedUp == unit) {
            pickupClearSignUp(pickup, unit);
        }
    }
}

// a unit takes the pickup
void pickupCollect(cPickup* pickup, cUnit* unit) {
    if (pickup->mState != 1) {
        return;
    }
    switch (pickup->mpBase->mType) {
    case 0:
    case 1:
        break;
    case 2:
        if (unit->isKindOf(&cCharacter::sClass) && unit->getMaterial()->getHealthPercent() < 100) {
            pickupHealUnit(pickup, unit);
            pickup->mState = 2;
            pickupSetEffect(pickup, 2);
            pickupPlayHitSound(pickup, unit);
        }
        break;
    case 3:
        if (unit->isKindOf(&cVehicle::sClass) && unit->getMaterial()->getHealthPercent() < 100) {
            pickupHealUnit(pickup, unit);
            pickup->mState = 2;
            pickupSetEffect(pickup, 2);
            pickupPlayHitSound(pickup, unit);
        }
        break;
    case 5:
        if (unit->isKindOf(&cUnit::sClass) && unit->mpPlayer) {
            gSaveData.mCursor.set(pickup->mCoinIndex);
            pickup->mState = 2;
            pickupSetEffect(pickup, 2);
            pickupPlayHitSound(pickup, unit);
        }
        break;
    }
}

void pickupHealUnit(cPickup* pickup, cUnit* unit) {
    unit->takeDamage(-(f32)pickup->mpBase->mData, 0, 99, 0, 0);
}

static inline f32 gameSeconds() { return gGameTime; }

void pickupSpawn(cPickup* pickup) {
    if (pickup->mState == 0) {
        pickup->mState = 1;
        pickup->cObject::mFlags &= 0xEFFF;
        pickupSetEffect(pickup, 0);
        sPickupBase* base = pickup->mpBase;
        pickup->mDespawnTime = base->mDespawnTimeOut + gameSeconds();
        pickup->mActiveEffectTime = base->mActiveEffectStartTime + gameSeconds();
        pickupClearSignUps(pickup);
    }
}

void pickupDespawn(cPickup* pickup) {
    pickupSetEffect(pickup, 3);
    pickup->cObject::mFlags |= 0x1000;
    pickup->mState = 0;
    if (pickup->mpModel) {
        worldRemoveEntry(gWorld, pickup->mpModel->mWorldEntry);
        pickup->mpModel->mShapeFlags = 0;
    }
    pickupClearSignUps(pickup);
}

// a pickup another machine reports taken
void pickupOnRemoteTaken(u8 netIndex) {
    cPickup* pickup = gPickupNetTable[netIndex];
    if (pickup) {
        pickupRemove(pickup, 0);
    }
}

void pickupRemove(cPickup* pickup, u32 send) {
    if (pickup->mNetIndex != 0xFF && gGame.mIsNetworkGame && send == 1) {
        gGame.mpSession->mpMessages->sendPickupRemove(pickup);
    }
    if (pickup->mFlags & 0x80) {
        pickupDespawn(pickup);
        return;
    }
    pickup->mState = 3;
    if ((pickup->mFlags & 1) && pickup->mpModel) {
        worldRemoveEntry(gWorld, pickup->mpModel->mWorldEntry);
    }
    pickupClearEffect(pickup, pickup->mCurrentEffect);
    pickup->cObject::mFlags |= 0x1000;
}

void cPickup::draw() {
    cWorldObject::draw();
}

void pickupPlayHitSound(cPickup* pickup, cUnit* unit) {
    if (pickup->mpBase->mHitSoundBase && !pickup->mSoundHandle) {
        int remote = 1;
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, unit)) {
            remote = 0;
        }
        pickup->mSoundHandle = soundPlay(pickup->mpBase->mHitSoundBase, 0x504B5530, &pickup->mSoundHandle,
                                         &pickup->mPosition, soundClearOwnerHandle, 0, 0, remote);
    }
}

// effect n of the base (0 spawn, 1 active, 2 hit, 3 despawn) on the emitter
void pickupSetEffect(cPickup* pickup, int effect) {
    if (pickup->mCurrentEffect != -1 && effect != pickup->mCurrentEffect) {
        pickupClearEffect(pickup, pickup->mCurrentEffect);
    }
    cTequilaEffect* def = (&pickup->mpBase->mSpawnEffect)[effect];
    if (def && effect != pickup->mCurrentEffect) {
        pickup->mEmitter.init((const cEffectDef*)def, 0, 1, 0);
        pickup->mEmitter.setAttach((const cAttachPoint*)&pickup->mRight);
        pickup->mCurrentEffect = effect;
    }
}

void pickupClearEffect(cPickup* pickup, int effect) {
    if ((&pickup->mpBase->mSpawnEffect)[effect] && effect == pickup->mCurrentEffect) {
        pickup->mEmitter.clear();
        pickup->mCurrentEffect = -1;
    }
}

void pickupAttachEmitter(cPickup* pickup) {
    pickup->mEmitter.setAttach((const cAttachPoint*)&pickup->mRight);
}

u8* cPickup::getGroundLightColour() {
    return mProbe.mHit.mColour;
}

void pickupClearSignUps(cPickup* pickup) {
    pickup->mpSignedUp[0] = 0;
    pickup->mpSignedUp[1] = 0;
    pickup->mpSignedUp[2] = 0;
    pickup->mpSignedUp[3] = 0;
    pickup->mpSignedUp[4] = 0;
    pickup->mpSignedUp[5] = 0;
    pickup->mpSignedUp[6] = 0;
}

u8 pickupGetNetIndex(cPickup* pickup) {
    return pickup->mNetIndex;
}

// how high it floats on the water (ePickupType)
f32 pickupFloatHeight(cPickup* pickup) {
    switch (pickup->mpBase->mType) {
    case 0:
    case 1:
    case 3:
        return 4.0f;
    case 2:
    case 4:
    case 5:
        return 0.5f;
    }
    return 0.0f;
}

inline void cPickupClaimLostMessage::dispatch(void* queue) {
    msgQueueDispatch(queue, this, typeId());
}

u8 cPickup::getLifeState() {
    return mState;
}

cPickupReflected::~cPickupReflected() {
}

cReflect* cPickup::create(const cObjectCreateArgs*) {
    return 0;
}
