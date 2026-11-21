// The buildings: cBuildingImpBase (type data), cBuildingImp (the building unit), cBuilding, cMorphingBuilding.
#include "game/cObject.h"
#include "game/sExplodeBase.h"
#include "game/cExplosion.h"
#include "game/cBuildingImpBase.h"
#include "game/cBuildingImp.h"
#include "game/cBuilding.h"
#include "game/cMorphingBuilding.h"
#include "game/ReflectObject.h"
#include "game/cAnimatedModel.h"
#include "game/cTileGrid.h"
#include "game/cUnitHolder.h"
#include "game/net/cGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/cWorld.h"
#include "game/cSeatBase.h"
#include "game/cWeapon.h"
#include "game/cSoundBase.h"
#include "game/cDamagedMessage.h"
#include "game/cClassDescriptor.h"
#include "game/net/sProbe.h"
#include "game/cGroundProbe.h"
#include "game/cSceneRenderer.h"
#include "game/kuju_ps.h"
#include "game/cViewer.h"
#include "game/sU8Color.h"
#include "game/net/sTreeNode.h"
#include "game/sVector4Ret.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cTextureResource.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/net/libc.h"
#include "game/cBuildingNetState.h"
#include "game/cUnitBrain.h"
#include "game/cPropertyGroupEnd.h"
#include "game/net/cRemoteBuildingOrder.h"
#include "game/net/cBuildingControlOrder.h"
#include "game/net/cBuildingGuardOrder.h"
#include "game/cUnoccupiedOrder.h"
#include "game/msl_math_calls.h"
#include "game/cArmyAllegiance.h"
#include "game/cModelInstance.h"
#include "game/soundEngine.h"
#include "game/cWorldObject.h"
#include "game/cWorldQuadtree.h"

#include "game/cPhysicsObject.h"
#include "game/cCamera.h"
#include "game/sCollideGroups.h"
#include "game/cWaterVehicleSounds.h"
#include "game/unit_state_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/cProjectile.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectClass.h"
#include "game/cUnit.h"
#include "game/cUnitCarrier.h"
#include "game/cCubicCurve.h"

static inline void addVector(void* a, const void* b) { psAddVec3To(a, b); }

struct sUnitBrainData {
  u8 pad_00[0x45];
  u8 mbWeaponsAiming;
};
class cWeapon;
struct sQuaternion;
extern "C" {
void unitSetVelocity(cUnit* unit, sVector4* value);
void unitSetAngularVelocity(cUnit* unit, sVector4* value);
void unitSetRotationAngles(cUnit* unit, sVector4* axis, f32 angle);
int worldIsCellLoadedAt(void* terrain, f32* xz);
void* unitGetActions(cUnit* unit);
void unitSetActive(cUnit* unit, int, int, int);
class cPlayerControllers;
extern cPlayerControllers* gPlayerControllers;                         // the players
int unitIsCommandedByLocalPlayer(cPlayerControllers* players, cUnit* unit);
void unitStartDamageFlash(cUnit* unit);
void unitStartPlayerRumble(cUnit* unit, f32 damage);
void unitNotifyPlayer(cUnit* unit);
void onAddToWorld__12cUnitCarrierFv(cUnit* unit);
void unitStopBottomAction(cUnit* unit);
void polynodeSetDisplayListCommand(void* node);
void onRemoveFromWorld__12cUnitCarrierFv(cUnit* unit);
void controllerStartTransfer(sScriptPlayerController* player, int value);
}
extern f32 gFrameTime;  // the time of one frame
#define kFrameTime gFrameTime
static inline f32 frameTime() {
    return kFrameTime;
}
extern cBuildingImpBase* gBuildingTypes;                    // the building type table, 0x3D0 bytes each
extern u8 gBuildingTypeCount;                               // its length
extern u8 kColourByteGrey[4];                                  // a colour: the building colour before the first probe
extern cMemTag gLevelTag;                                // a memory tag (the network objects)
extern u32 gNumLocalViews;                                    // the player count: above 1 the multiplayer camera positions are used
#define kCamPos2Z (-30.0f)
#define kCamCloseUpY 2.1f

// slot 20 (getBody) returns the physics body, whose transform gives the pose
static inline sTransform* getPose(cBuildingImp* building) {
    return (sTransform*)building->getBody();
}

// draw's helpers (as cAirVehicle / cSurfaceVehicle declare them)
extern "C" {
void unitSetDrawColour(cUnit* unit, const sU8Color* colour);                               // 0 for the unit's own
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, void*), void* data);
}
extern u8 gAlphaLevel;                         // the draw state's alpha level (drawState)
extern u8 gDrawPass;                         // the draw pass
extern u32 gDrawStateFlags;                        // draw state flags (sSprite)
extern sU8Color gDestroyableBurntColour;                   // the destroyed objects' burnt colour (cDestroyableObject)

// as cSurfaceVehicle's (cSurfaceVehicle::draw)
static inline bool isSeenInView(u32 flags, int view) {
    if ((flags & MODEL_PER_VIEW) && (flags & (MODEL_VIEW_FIRST >> view)) && !((flags >> (view * 2)) & 3)) {
        return false;
    }
    return true;
}

static inline bool isDrawn(cBuildingImp* unit) {
    if (!unit->State || (unit->mFlags & 0x1000)) {
        return false;
    }
    return isSeenInView(unit->getCollisionModel()->mFlags, gCurrentView->mId);
}

// slot 65: draws the building when its model is seen in the view being drawn: the alpha level of a fading building,
// the scorch texture, the burnt colour (the type's colour modulated by the light) once it is destroyed, the joints, then the
// passengers
// the building's fade alpha, read through an inline
static inline f32 alphaOf(const cBuildingImp* building) {
    return building->mAlpha;
}

// the message's (source, flag 14, flag 15) constructor, inline as in cCharacter (flag 16 is 1)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15)
    : mAmount(0.0f), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

// the type data's aim offset, added when it is switched on
static inline void addAimOffset(cBuildingImpBase* base, sVector4* position) {
    if (base && base->mbUseAimOffsetPosition) {
        addVector(position, &base->mAimOffsetPos);
    }
}

// the reflection system hands out one shared buffer per name, so names are equal when the handles are
static inline bool sameName(const cFxString& a, const cFxString& b) {
    return a.mpRep == b.mpRep;
}

// ---- cBuildingImpBase ----

// reflection boilerplate
REFLECT_SUPER_RESOLVE(cBuildingImpBase)

REFLECT_REGISTER_PROPERTY(cBuildingImpBase)
REFLECT_SUPER_PROPERTIES(cBuildingImpBase)
REFLECT_SAVE(cBuildingImpBase)

cReflect* cBuildingImpBase::create(const cObjectCreateArgs* args) {
    cBuildingImpBase* object = new (gReflectedTag, getPool()) cBuildingImpBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}
REFLECT_ISKINDOF(cBuildingImpBase, cUnitCarrierBase)

REFLECT_RESOLVE(cBuildingImpBase, cUnitCarrierBase)
REFLECT_GET_CLASS(cBuildingImpBase)
REFLECT_PROPERTIES(cBuildingImpBase, cUnitCarrierBase)

// ---- cBuildingImp ----

REFLECT_SUPER_RESOLVE(cBuildingImp)

REFLECT_REGISTER_PROPERTY(cBuildingImp)
REFLECT_SUPER_PROPERTIES(cBuildingImp)
REFLECT_SAVE(cBuildingImp)
REFLECT_ISKINDOF(cBuildingImp, cUnitCarrier)

REFLECT_RESOLVE(cBuildingImp, cUnitCarrier)
REFLECT_GET_CLASS(cBuildingImp)
REFLECT_PROPERTIES(cBuildingImp, cUnitCarrier)

// ---- cBuilding ----

REFLECT_REGISTER_PROPERTY(cBuilding)
REFLECT_SAVE(cBuilding)

cReflect* cBuilding::create(const cObjectCreateArgs* args) {
    cBuilding* object = new (gReflectedTag, getPool()) cBuilding;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}
REFLECT_ISKINDOF(cBuilding, cBuildingImp)

REFLECT_RESOLVE(cBuilding, cBuildingImp)
REFLECT_GET_CLASS(cBuilding)
REFLECT_PROPERTIES(cBuilding, cBuildingImp)

// ---- cMorphingBuilding ----

REFLECT_REGISTER_PROPERTY(cMorphingBuilding)
REFLECT_SAVE(cMorphingBuilding)

cReflect* cMorphingBuilding::create(const cObjectCreateArgs* args) {
    cMorphingBuilding* object = new (gReflectedTag, getPool()) cMorphingBuilding;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}
REFLECT_ISKINDOF(cMorphingBuilding, cBuildingImp)

REFLECT_RESOLVE(cMorphingBuilding, cBuildingImp)
REFLECT_GET_CLASS(cMorphingBuilding)
REFLECT_PROPERTIES(cMorphingBuilding, cBuildingImp)

// the camera block 0x288-0x36B is the second base sUnitCamera (its inline constructor runs before the vptr store)
cBuildingImpBase::cBuildingImpBase() {
    mpModel = 0;
    mpDamagedModel = 0;
    mpDeadModel = 0;
    mYOffset = 0.0f;
    UseAnim = -1;
    mNoBurntColour = 0;
    mShapeFlags = 0;
    mTouchShapeMask = 0;
    mExplodeType = 0;
    mIndestructible = 0;
    mDamageFromVehicleCollisions = 0;
    mpScorchTexture = 0;
    mfGroundLightFactor = 1.0f;
    mfGroundLightColourSaturation = 0.0f;
    mAimOffsetPos = gOrigin;
    mbUseAimOffsetPosition = 0;
    mMinGuardRadius = 0.0f;
    mpConstructionSound = 0;
    mpAmbientLoop = 0;
    mBuildingIconType = -1;
}

int cBuildingImpBase::getPool() {
    return 0;
}

void cBuildingImpBase::endCreate() {
}

void cBuildingImpBase::onLevelLoaded() {
    // Slot 179 (cBuildingImp::getTouchShapeMask) returns this word; its callers use it as a filter mask.
    // 0x100000 is not an e32CollideType bit, so the mask is plain hex.
    mTouchShapeMask = 0x80000000 | 0x100000 | 0x200 | 0x100 | 0x80 | 0x40;
    u32 flags = armyGetMask(mArmy) | COL_SOLID | COL_ACTIVEBUILDING;
    mShapeFlags = flags;
    if (mDamageFromVehicleCollisions) {
        mShapeFlags = flags | COL_TANKCRUSHABLE;
    }
}

cBuilding::cBuilding() {
    mBase = 0;
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cBuildingNetState(this);
    }
}

// ---- the buildings' own code ----

int cBuilding::getPool() {
    return 0;
}

void cBuilding::endCreate() {
}

void cBuilding::onLevelLoaded() {
    cBuildingImp::onLevelLoaded();
    if (mpModel && getLifeState() != 1) {
        attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
    }
}

void cBuildingImp::onLevelLoaded() {
    cUnit::onLevelLoaded();
    mRevivable = 0;
    unitSetVelocity(this, &gOrigin);
    unitSetAngularVelocity(this, &gOrigin);
    f32 z = getPose(this)->mMatrix.mRow[2].z;
    f32 heading = atan2(getPose(this)->mMatrix.mRow[2].x, z);
    sVector4 axis(0.0f, heading, 0.0f, 0.0f);
    unitSetRotationAngles(this, &axis, heading);
    psCopyVec4HiFirst(&mAimAngles, &mRotationAngles);
    resetState();
    psCopyVec4(&mLastFreePosition, &getPose(this)->mMatrix.mRow[3]);
    if (getLifeState() == 1) {
        unitActivate(this);
    }
    unitStartAction(reinterpret_cast<cUnitBrain*>(mpBrain), createDefaultOrder(0));   // cUnit::mpBrain is the command centre (typed sUnitBrainData in cUnit.h)
    cBuildingRig::set(this, getBase());                 // a direct call
    getSeats()->seatPassengers(mPassenger, getBase()->mSeatData);
    if (mLockToSurface) {
        unitPlaceOnGround(this, 1);
    }
    mFlags |= 0x20000;
    mFlags |= 8;
    mFlags |= 0x40000;
    probeColour();
    if (!(mUnitFlags & 0x100000) || hasPassengers() == 0) {
        unitSetArmy(this, getInfo()->mArmy);
    }
}

// the upcast to the seat list (null-checked)
cSeatList* cBuildingImp::getSeats() {
    return this;
}

cUnitBase* cBuildingImp::getInfo() {
    return 0;
}

void cBuildingImp::onPropertyChanged(const cFxString& name, int index) {
    bool matches = sameName(name, cFxString("Mat")) || sameName(name, cFxString("mLockToSurface"));
    if (matches) {
        mLockY = mPosition.y;
        if (mLockToSurface) {
            unitPlaceOnGround(this, 0);
        }
        mFlags |= 0x60000;
        if (mpModel) {
            modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&mRight));
        }
        refreshModelPlacement(1);
        mFlags |= 8;
    }
}

cOrder* cBuilding::createDefaultOrder(int) {
    if (mRemote) {
        return new cRemoteBuildingOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    } else if (getSeats() && getSeats()->isManned()) {
        if (mpPlayer) {
            return new cBuildingControlOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
        }
        return new cBuildingGuardOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));      // the unit as an order unit
    }
    return new cUnoccupiedOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));      // the unit as an order unit
}

void cBuildingImp::onPlayerLeaving() {
}

void cBuildingImp::onPlayerEntered() {
}

void cBuildingImp::resetState() {
    unitSetModel(this, 1, getTypeFlags(), 0);
    initSeats(getBase()->mSeatData);
    u32 flags = mFlags;
    mFlags = flags & ~0x1000;
    if (flags & 0x80) {
        mFlags |= 0x1200;
    }
    mFlags |= 0x100;
    mUnitFlags |= getBase()->mUnitFlags;
    psCopyMtx44(&spawnMatrix, &mRight);       // mRight .. mPosition: the unit's placement
    mFlags |= 0x60000;
    State = 1;
    mLifePhase = -1;
}

u32 cBuildingImp::getTypeFlags() {
    return getBase()->mShapeFlags;
}

int cBuildingImp::getTargetClassMask() {
    return 1;
}

void cBuildingImp::onModelSet() {
    if (!(mFlags & 0x100000)) {
        modelPlaceAtMatrix(mpModel, reinterpret_cast<const sMatrix*>(&gIdentityMatrix));
        mFlags |= 0x20000;
        refreshModelPlacement(0);
    }
}

cObjectIdRef cBuildingImp::unloadSeat(u8 seat, const sVector3* position, f32 unused, u8 send) {
    cObjectIdRef result;
    result.mValue = gNoObject[0];
    cUnit* unit = removeUnitFromSeat(seat);
    if (unit) {
        result.mValue = unit->mId;
        unit->exitCarrier(this, seat, position, 0.0f);
        mSeatRefreshTimer = 0.1f;
        if (gGame.mIsNetworkGame && send) {
            gGame.mpSession->mpMessages->sendSlotVacateForUnit((cNetObject*)unit, (cNetObject*)this, seat, (mMaterialFlags >> 6) & 1);   // units are net objects
        }
    }
    return result;
}

void cBuildingImp::onKilled(cUnit* a, int b, int c) {
    if (!(mFlags & 0x100000)) {
        if (mpModel) {
            pathWorldResetObjectBlocking(gGame.mpPathWorld, this);
        }
        clearTaggedEffects();
        onKilled__5cUnitFP5cUnitii(this, a, b, c);
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
            unitNotifyPlayer(this);
        }
        for (u32 i = 0; i < 10; i++) {
            sSeat* seat = getSeats()->getSeat(i);
            if (seat->mpUnit) {
                seat->mpUnit->onKilled(0, 1, 1);
                seat->mpUnit->mFlags |= 0x100000;
                getSeats()->removeUnitFromSeat(i);
            }
        }
    }
}

int cBuildingImp::updateDying() {
    if (!(mStateFlags & 4)) {
        if (!(mStateFlags & 2)) {
            if (getBase()->mpDeadModel) {
                unitSetModel(this, 3, 0, 0);
                sTransform* pose = getPose(this);
                pose->mMatrix.mRow[3].y = objectProbeGroundHeight(this);
                worldPlaceModel(gWorld, mpModel, &mRight, 0);
                mFlags |= 0x20000;
            }
            unitStopBottomAction(this);
            mStateFlags |= 2;
            setMaterialFlags(2);
        }
        if (getBase()->mExplodeType) {
            cObjectId owner;
            owner.mValue = mId;
            explosionSpawn(getBase()->mExplodeType, reinterpret_cast<const sMatrix*>(&mRight), this, 0, &owner, 0, 0, 0.0f);
        }
        mStateFlags |= 4;
    }
    updateDead();
    if (mStateFlags & 6) {
        cleanup();
        return 1;
    }
    return 0;
}

void cBuildingImp::updateDead() {
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
        unitNotifyPlayer(this);
    }
    if (!(mFlags & 0x1000)) {
        if (getBase()->mDeadModelDecayTime >= 0.0f) {
            f32 step = kFrameTime;
            mFadeTimer += step;
            if (mFadeTimer < getBase()->mDeadModelDecayTime) {
                f32 decay = getBase()->mDeadModelDecayTime;
                f32 time = getBase()->mDeadModelDecayTime;
                mAlpha = (u8)(255.0f * (time - mFadeTimer) / decay);
                if (mpModel && mAlpha < 200.0f) {
                    modelSetShapeFlags(mpModel, 0);
                }
            } else {
                mFlags |= 0x1000;
                modelSetShapeFlags(mpModel, 0);
                mAlpha = 0.0f;
                unitReleaseShadow(this);
            }
        }
    }
}

u32 cBuildingImp::getTouchShapeMask() {
    return getBase()->mTouchShapeMask;
}

void cBuildingImp::onDamaged(f32 damage, cReflect* attacker, int) {
    unitStartDamageFlash(this);
    unitStartPlayerRumble(this, damage);
    if (getMaterial()->getHealth() <= 0.0f && attacker && (mUnitFlags & 0x2000)) {
        if (attacker->isKindOf(&cProjectile::sClass) || attacker->isKindOf(&sClass__10cExplosion)) {
            if (damage > 80.0f) {
                getMaxHealth();
            }
        } else if (damage > 100.0f) {
            if (damage > (f32)(getMaxHealth() / 10)) {
                randomFloatBelow(1.0f);
            }
        }
    }
}

u16 cBuildingImp::getMaxHealth() {
    return getInfo()->mMaxHealth;
}

cTequilaEffect* cBuildingImp::getTakingDamageEffect() {
    return getBase()->mTakingDamageEffect;
}

cTequilaEffect* cBuildingImp::getDrowningEffect() {
    return getBase()->mDrowningEffect;
}

cTequilaEffect* cBuildingImp::getTakingHealingEffect() {
    return getBase()->mTakingHealingEffect;
}

s8 cBuildingImp::getSurface() {
    return getBase()->mSurfaceType;
}

void cBuildingImp::onAddToWorld() {
    modelSetShapeFlags(mpModel, getBase()->mShapeFlags);
    if (mpModel) {
        attachTaggedEffects(this, mpModel->mpNode, getBase()->mTaggedEffectBase, 0);
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
        mpModel->placeJoints();
        tileGridVisitObject(gTileGrid, this, 1);
    }
    onAddToWorld__12cUnitCarrierFv(this);
}

void cBuildingImp::getSpawnPlacement(sVector4* matrix) {
    psCopyMtx44(matrix, &spawnMatrix);
    if (mLockToSurface) {
        f32 raw = objectProbeGroundHeight(this);
        matrix[3].y = raw;
        f32 height = matrix[3].y;
        if (height > 0.0f) {
            matrix[3].y = height + mLockY;
        }
    }
}

cBuildingImp::cBuildingImp() {
    mpUnitHolder = 0;
    mLoopSoundHandle = 0;
    mColour[0] = kColourByteGrey[0];
    mColour[1] = kColourByteGrey[1];
    mColour[2] = kColourByteGrey[2];
    mColour[3] = kColourByteGrey[3];
    mbFireAnimPlaying = 0;
    mLockToSurface = 1;
    mNavalGuardOffset = gOrigin;
    memset(mPassenger, 0, sizeof(mPassenger));
    new cGridBlockerPoolEntry(this);
}

void cBuildingImp::probeColour() {
    f32 xz[2];
    f32 z = mPosition.z;
    xz[0] = mPosition.x;
    xz[1] = z;
    if (gWorldInstance && worldIsCellLoadedAt(gWorldInstance, xz)) {
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &mPosition);
        if (traceGround(&probe) >= 0.0f && (probe.mHit.mFlags & 4)) {
            unitSetLightColourFromProbeHit(this, &probe.mHit, getBase()->mfGroundLightFactor, getBase()->mfGroundLightColourSaturation);
            mColour[0] = probe.mHit.mColour[0];
            mColour[1] = probe.mHit.mColour[1];
            mColour[2] = probe.mHit.mColour[2];
            mColour[3] = probe.mHit.mColour[3];
            modelUpdateBelowHeightFlag(mpModel, 0, 0.0f);
            mFlags &= ~8;
        }
    }
}

void cBuildingImp::applyChanges() {
    if (mFlags & 8) {
        probeColour();
    }
    if (mFlags & 0x40000) {
        worldPlaceModel(gWorld, mpModel, &mRight, 0);
    }
    if (mFlags & 0x20000) {
        refreshModelPlacement(1);
    }
}

void cBuildingImp::refreshPathBlocking() {
}

void cBuildingImp::updateAnimation() {
    if (mpModel->mFlags & 0x3C) {
        mDrawFlags |= 1;
    } else {
        mDrawFlags &= ~1;
    }
    if (objectIsLive(this) && unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
        if (mpModel) {
            mpModel->mDetailLevelBias = -1;
        }
        if (mpModel->mFlags & 0x3C) {
            if (State && !(mDrawFlags & 2) && !(mFlags & 0x1000) && (!(mFlags & 0x100000) || getLifeState() == 2)) {
                mDrawFlags |= 4;
            }
        } else if (mDrawFlags & 2) {
            unitReleaseShadow(this);
        }
    } else if (mpModel) {
        mpModel->mDetailLevelBias = 0;
    }
    cAnimatedModel* model = mpModel;
    if (model->mpResource->mAnimationCount) {
        if (getBase()->UseAnim >= 0) {
            model->advanceAnimation(kFrameTime);
            mFlags |= 0x20000;
        } else {
            if (mpModel->mFlags & 0x3C) {
                if (getSeat(0)->mpData && (getSeat(0)->mpData->mFlags & 0x400)) {
                    mbFireAnimPlaying = 1;
                }
            }
            if (mbFireAnimPlaying) {
                sVector4Copy after[10];
                sVector4Copy before[10];
                for (u32 i = 0; i < 10; i++) {
                    sSeat* seat = getSeat(i);
                    if (seat && seat->mpData) {
                        weaponGetTurretAndBarrelRotations(seat->mpData, (sQuaternion*)&after[i], (sQuaternion*)&before[i]);
                    }
                }
                model->advanceAnimation(kFrameTime);
                mFlags |= 0x20000;
                for (u32 i = 0; i < 10; i++) {
                    sSeat* seat = getSeat(i);
                    if (seat && seat->mpData) {
                        weaponSetTurretAndBarrelRotations(seat->mpData, (const sQuaternion*)&after[i], (const sQuaternion*)&before[i]);
                    }
                }
                f32 time, step;
                f32 end = model->mWindowEnd;
                time = model->mAnimTime;
                step = kFrameTime;
                if (time + step > end) {
                    mbFireAnimPlaying = 0;
                }
            }
        }
    }
    cSoundBase* loop = 0;
    if (getBase()) {
        loop = getBase()->mpAmbientLoop;
    }
    if (loop) {
        if (mLoopSoundHandle) {
            if (!objectIsLive(this)) {
                soundHandleRelease(&mLoopSoundHandle);
            } else {
                f32 volume = loop->mVolume;
                soundSetVoiceVolume(mLoopSoundHandle, volume);
            }
        } else if (objectIsLive(this) && loop->mHasLoop) {
            mLoopSoundHandle = soundPlay(loop, 0x42554930, 0, &mPosition, 0, 0, 0, 0);
        }
    }
}

void cBuildingImp::postPhysicsUpdate() {
    if (objectIsLive(this)) {
        updateTaggedEffects(this, isSphereInFrustum(mDrawFlags & 1, &mPosition, 0, mEffects.mRadius));
        refreshModelPlacement(0);
    }
    cUnit::postPhysicsUpdate();
}

void cBuildingImp::draw() {
    mDrawFlags &= ~0x800;
    if (mpModel && isDrawn(this)) {
        u8 savedLevel = 0xFF;
        u8 savedPass = 0;
        mDrawAlpha = (u8)alphaOf(this);
        if (mAlpha < 255.0f) {
            savedLevel = gAlphaLevel;
            savedPass = gDrawPass;
            u8 level = (u8)mAlpha;
            if (savedLevel != level) {
                gAlphaLevel = level;
            }
            gDrawPass = 1;
        }
        scorchTextureApplyForHealth(&static_cast<cDestroyableMaterial&>(*this), getBase()->mpScorchTexture);
        if (static_cast<cDestroyableMaterial&>(*this).getHealth() <= 0.0f && !getBase()->mNoBurntColour) {
            sU8Color burnt;
            burnt = gDestroyableBurntColour;
            psModulateColourPairs(burnt, mLightColour);
            unitSetDrawColour(this, &burnt);
        } else {
            unitSetDrawColour(this, 0);
        }
        refreshModelPlacement(0);
        modelDrawJoints(mpModel, isPlayerOwned, 0);
        gDrawStateFlags &= ~2;
        if (!(mFlags & 0x100000) && (mpModel->mFlags & 0x3C)) {
            mDrawFlags |= 0x800;
        }
        mDrawAlpha = (u8)alphaOf(this);
        if (mAlpha < 255.0f) {
            if (gAlphaLevel != savedLevel) {
                gAlphaLevel = savedLevel;
            }
            gDrawPass = savedPass;
        }
        modelFinishDraw(mpModel, 0.0f, 0);
        carrierPlacePassengers(this, 1, 0xFF);
    }
}

void cBuildingImp::cleanup() {
    unitStopWeapons(this);
}

void cBuildingImp::reduceHealth(int amount, cUnit* attacker) {
    if (unitCanTakeDamage(this)) {
        getMaterial()->addHealth((f32)-amount);
        cDamagedMessage message(reinterpret_cast<cNetObject*>(attacker ? attacker : this), 0, !mRemote);
        message.send(&static_cast<cMsgQueue&>(*this));  // the message queue base, no null test
        mpLastAttacker = attacker;
    }
}

void cBuildingImp::teleport(cUnit*, sVector3*, f32, int) {
}

sVector4Ret cBuildingImp::getBodyCentre() {
    cAnimatedModel* model = mpModel;
    sVector4Ret position;
    psCopyVec4(&position, &mPosition);
    if (model) {
        position.y += model->mBoundingRadius / 2.0f;
    }
    return position;
}

void cBuildingImp::setPolynodeDisplayListCommand(int) {
    if (mpModel && mpModel->mpNode && mpModel->mpNode->mpPolynode) {
        polynodeSetDisplayListCommand(mpModel->mpNode->mpPolynode);
    }
}

sVector4Copy* cBuildingImp::getCamFocusOffset() const {
    cBuildingImpBase* base = getBase();
    if (mpModel) {
        base->mCamFocusOffset.y = mpModel->mBoundingRadius;
    }
    return &base->mCamFocusOffset;
}

int cBuildingImp::getAimPoint(sVector4* position, cAttachedWeapon*, int) {
    sSeat* seat = getSeat(0);
    cBuildingImpBase* base = getBase();
    if (seat && seat->mpAttach && !isDestroyed() && !isDying()) {
        psCopyVec4(position, &seat->mpAttach->mPosition);
        if (position->y < mPosition.y) {
            position->y = 0.5f + mPosition.y;
        }
        addAimOffset(base, position);
    } else if (getModelCentre(position)) {
        if (position->y < 0.5f + mPosition.y) {
            position->y = 0.5f + mPosition.y;
        }
        addAimOffset(base, position);
    } else {
        psCopyVec4(position, &mPosition);
        position->y += 0.5f;
        addAimOffset(base, position);
        return 0;
    }
    return 1;
}

int cBuildingImp::blocksPathfinding() {
    if (getModel()) {
        if (objectIsLive(this)) {
            return 1;
        }
        if (getBase() && getBase()->mExplodeType && (explodeGetObjFlags(getBase()->mExplodeType) & 4) && !decaysWhenDead()) {
            return 1;
        }
        if (getDeadModel()) {
            return 1;
        }
    }
    return 0;
}

cNodeHierarchy* cBuildingImp::getDeadModel() {
    return getBase()->mpDeadModel;
}

cUnit* cBuildingImp::getAimTargetUnit() {
    if (!getUnitHolder()) {
        return this;
    }
    if (unitSelectWeapon(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 1)) {
        return this;
    }
    if (getUnitHolder()->mCapturePoint) {
        cUnit* unit = getUnitHolder()->mCapturePoint;
        return unit;
    }
    return this;
}

bool cBuildingImp::canTransferControl() {
    return isEmpty();
}

cBuildingRig::cBuildingRig() {
    mBase = 0;
}

cBuildingRig::~cBuildingRig() {
}

void cBuildingRig::set(cBuildingImp* building, cBuildingImpBase* base) {
    mBuilding = building;
    mBase = base;
}

void cBuilding::revive(int revive) {
    cUnit::revive(revive);
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
        unitSetModel(this, 1, getTypeFlags(), 0);
        mFlags |= 0x60000;
        initSeats(mBase->mSeatData);
        attachTaggedEffects(this, mpModel->mpNode, mBase->mTaggedEffectBase, 0);
    }
}

void cBuildingImp::releaseUnseatedPlayer() {
    if (mpPlayer && !mpPlayerPassenger) {
        controllerStartTransfer(mpPlayer, 5);
    }
}

void cBuildingImp::onRemoveFromWorld() {
    pathWorldResetObjectBlocking(gGame.mpPathWorld, this);
    onRemoveFromWorld__12cUnitCarrierFv(this);
}

cMorphingBuilding::cMorphingBuilding() {
    mBase = 0;
    mAllegiance = 5;
    mState = 0;
    mNextBase = 0;
    mBaseWF = 0;
    mBaseXY = 0;
    mBaseTT = 0;
    mBaseSE = 0;
    mBaseUW = 0;
    mBaseNeutral = 0;
    mBaseAG = 0;
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cBuildingNetState(this);
    }
}

int cMorphingBuilding::getPool() {
    return 0;
}

void cMorphingBuilding::endCreate() {
}

void cMorphingBuilding::onLevelLoaded() {
    mBase = (&mBaseWF)[mAllegiance];
    cBuildingImp::onLevelLoaded();
}

cOrder* cMorphingBuilding::createDefaultOrder(int) {
    if (mRemote) {
        return new cRemoteBuildingOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    } else if (getSeats() && getSeats()->isManned()) {
        return new cBuildingGuardOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));      // the unit as an order unit
    }
    return new cUnoccupiedOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)));      // the unit as an order unit
}

void cMorphingBuilding::changeBase(cBuildingImpBase* base, int animate) {
    if (mBase == base) {
        return;
    }
    if (mBase) {
        clearTaggedEffects();
        getSeats()->unloadPassengers(1, 1);
    }
    if (base) {
        mNextBase = base;
        if (animate) {
            startMorph();
        } else {
            applyBase();
        }
    }
}

void cMorphingBuilding::revive(int revive) {
    cUnit::revive(revive);
    if (mpModel) {
        delete mpModel;
        mpModel = 0;
        unitSetModel(this, 1, getTypeFlags(), 0);
        initSeats(getBase()->mSeatData);
        attachTaggedEffects(this, mpModel->mpNode, getBase()->mTaggedEffectBase, 0);
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
        mpModel->placeJoints();
        tileGridVisitObject(gTileGrid, this, 1);
    }
}

cBuildingImpBase* cMorphingBuilding::getBase() const {
    return mBase;
}

void cMorphingBuilding::setArmy(int army, int animate) {
    mAllegiance = army;
    unitSetArmy(this, army);
    changeBase((&mBaseWF)[mAllegiance], animate);
}

void cMorphingBuilding::startMorph() {
    unitSetModel(this, 3, getTypeFlags(), 0);
    mFlags |= 0x20000;
    applyChanges();
    mStateFlags |= 2;
    setMaterialFlags(2);
    if (getBase()->mExplodeType) {
        cObjectId owner;
        owner.mValue = mId;
        explosionSpawn(mBase->mExplodeType, reinterpret_cast<const sMatrix*>(&mRight), this, 0, &owner, 0, 0, 0.0f);
    }
    if (mpModel && mpModel->mpResource->mAnimationCount) {
        mStateFlags |= 4;
        cAnimatedModel* model = mpModel;
        model->playAnimation(3, 0.0f);
        model->queueAnimation(0, 0.0f);
        mFlags |= 0x60000;
        mState = 1;
        mTimer = 0.2f;
    } else {
        applyBase();
    }
}

void cMorphingBuilding::finishMorph() {
    if (mNextBase) {
        mBase = mNextBase;
        mNextBase = 0;
    }
    unitSetModel(this, 3, getTypeFlags(), 0);
    applyChanges();
    mFlags &= ~0x100000;
    mFlags &= ~0x400000;
    clearMaterialFlags(0xFF);
    mStateFlags = 0;
    if (mpModel->mpResource->mAnimationCount) {
        cModelInstance* model = mpModel;  // the base that declares playAnimation / queueAnimation
        model->playAnimation(1, 0.0f);
        model->queueAnimation(2, 0.0f);
        mState = 4;
        if (mBase->mpConstructionSound) {
            soundPlay(mBase->mpConstructionSound, 0x42554931, this, &mPosition, 0, 0, 0, 0);
        }
        mFlags |= 0x60000;
    }
}

void cMorphingBuilding::applyBase() {
    if (mNextBase) {
        mBase = mNextBase;
        mNextBase = 0;
    }
    unitSetModel(this, 1, getTypeFlags(), 0);
    mFlags |= 0x60000;
    clearMaterialFlags(0xFF);
    mStateFlags = 0;
    applyChanges();
    if (mpModel) {
        initSeats(getBase()->mSeatData);
        attachTaggedEffects(this, mpModel->mpNode, getBase()->mTaggedEffectBase, 0);
    }
    cBuildingRig::set(this, getBase());
    mUnitFlags |= getBase()->mUnitFlags;
    mState = 0;
    cOrder* orders = createDefaultOrder(0);
    cActionStack* holder = static_cast<cActionStack*>(unitGetActions(this));
    actionStackPopAll(holder, holder);
    actionStackPushAction(static_cast<cActionStack*>(unitGetActions(this)), orders);
    unitSetActive(this, 1, 1, 1);
}

int cMorphingBuilding::onUpdate() {
    if (isDestroyed()) {
        return 0;
    }
    if (State == 0) {
        unitUpdateScript(this);
        return 1;
    }
    cAnimatedModel* model = mpModel;
    int animated = 0;
    if (model && model->mpResource->mAnimationCount) {
        animated = 1;
    }
    model = animated ? model : 0;
    switch (mState) {
    case 0:
        unitCarrierUpdate(this);
        updateAnimation();
        break;
    case 1:
        mTimer -= frameTime();
        if (mTimer <= 0.0f) {
            if (model && model->mAnimationState == 3) {
                model->advanceAnimation(frameTime());
                mFlags |= 0x20000;
            } else {
                mState = 2;
                mTimer = 1.0f;
            }
        }
        break;
    case 2:
        mTimer -= frameTime();
        if (mTimer <= 0.0f) {
            finishMorph();
        }
        break;
    case 4:
        if (model && model->mAnimationState == 1) {
            model->advanceAnimation(frameTime());
            mFlags |= 0x20000;
        } else {
            applyBase();
        }
        break;
    }
    applyChanges();
    return 1;
}

u8* cBuildingImp::getGroundLightColour() {
    return mColour;
}

f32 cBuildingImp::getSightRange() {
    return getInfo()->mSightRange;
}

f32 cBuildingImp::getSightCone() {
    return getInfo()->mSightCone;
}

f32 cBuildingImp::getRetargetTime() {
    return getInfo()->mRetargetTime;
}

void cBuildingImp::onTouchObject(cUnit*, sVector4*) {
}

void cBuildingImp::setScriptedFlag(int) {
}

int cBuildingImp::getUnitCategory() {
    return 3;
}

void cBuildingImp::avoidApproachingUnit(cUnit*) {
}

int cBuildingImp::getMovementState(int) {
    return 4;
}

cSeatBase** cBuildingImp::getSeatData() {
    return getBase()->mSeatData;
}

int cBuildingImp::isCatchingFire() {
    if (getBase()->mIndestructible) {
        return 0;
    }
    u8 limit = getCarrierBase()->mCatchFireHealth;
    return getHealthPercent() <= limit;
}

cNodeHierarchy* cBuildingImp::getModelResource() {
    return getBase()->mpModel;
}

f32 cBuildingImp::getPitch() {
    return mRotationAngles.x;
}

f32 cBuildingImp::getHeading() {
    return mAimAngles.y;
}

void* cBuildingImp::getVelocityInterface() {
    return static_cast<cVelocityInterface*>(this);
}

void* cBuildingImp::getPartB8() {
    return static_cast<cMassInterface*>(this);
}

cUnitCarrierBase* cMorphingBuilding::getCarrierBase() {
    return mBase;
}

int cMorphingBuilding::getUnitSortKey() {
    return 0x40000000;
}

int cBuilding::getUpdateKey() {
    return 0x70000000;
}

int cBuilding::getDrawKey() {
    return 0x70000000;
}

cUnitCarrierBase* cBuilding::getCarrierBase() {
    return mBase;
}

cUnitBase* cBuilding::getInfo() {
    return mBase;
}

cBuildingImpBase* cBuilding::getBase() const {
    return mBase;
}

int cBuilding::getUnitSortKey() {
    return 0x40000000;
}

cUnitCarrierBase* cBuildingImp::getCarrierBase() {
    return 0;
}

cBuildingImp::~cBuildingImp() {
    cleanup();
    for (u32 type = 0; type < gBuildingTypeCount; type++) {
        for (u32 i = 0; i < 10; i++) {
            if (gBuildingTypes[type].mSeatData[i]) {
                delete gBuildingTypes[type].mSeatData[i];
            }
            gBuildingTypes[type].mSeatData[i] = 0;
        }
    }
}

int cBuildingImp::onUpdate() {
    return updateBuilding();
}

int cBuildingImp::updateBuilding() {
    cCamera* nearest = 0;
    f32 height = (f32)(double)cameraNearestDistance(&mPosition, &nearest, 1);
    f32 d = height - 1.0f;  // the lower bound as a select on the difference
    mCameraDistance = d >= 0.0f ? height : 1.0f;
    if (isDestroyed()) {
        return 0;
    }
    if (State == 0) {
        unitUpdateScript(this);
        unitResendDeactivate(this);
        return 1;
    }
    objectVisitTileGridIfFlagged(this);
    unitCarrierUpdate(this);
    updateAnimation();
    if (mpBrain->mbWeaponsAiming) {
        mFlags |= 0x20000;
    }
    applyChanges();
    return 1;
}

f32 cBuildingImp::getMass() {
    return 0.0f;
}

sVector4Copy* cBuildingImp::getCamLookPos() {
    if (gNumLocalViews > 1) {
        return &getBase()->mMultiplayerCamLookPos;
    }
    return &getBase()->mCamLookPos;
}

sVector4Copy* cBuildingImp::getCamLookPos2() {
    if (gNumLocalViews > 1) {
        return &getBase()->mMultiplayerCamLookPos;
    }
    return &getBase()->mCamLookPos2;
}

const u32* cBuildingImp::getDamageTypes(int) {
    return getBase()->mDamageType;
}

const f32* cBuildingImp::getDamageFactors(int) {
    return getBase()->mDamageFactor;
}

f32 cBuildingImp::getDefaultDamageFactor(int) {
    return getBase()->mDefaultDamageFactor;
}

int cMorphingBuilding::getUpdateKey() {
    return 0x70000000;
}

int cMorphingBuilding::getDrawKey() {
    return 0x70000000;
}

void buildingImpBaseDestruct(cBuildingImpBase* base) {
    base->cBuildingImpBase::~cBuildingImpBase();
}

cBuilding::~cBuilding() {
}

cMorphingBuilding::~cMorphingBuilding() {
}

// ---- flags and enum types, class descriptors and property tables ----

// The resource members' definitions.
inline cNodeHierarchyResource::cNodeHierarchyResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

// The building flag (BuildingFlags type, registered below).
enum {
    AIUNIT_ENEMIES_CAN_GET_IN = 0x100000
};

static cFlagsDescriptor sBuildingFlags("BuildingFlags", cFlagValue("AIUNIT_ENEMIES_CAN_GET_IN", AIUNIT_ENEMIES_CAN_GET_IN));

static cEnumDescriptor sBuildingIconType("eBuildingIconType",
    cEnumValue("eNoIconType", -1) | cEnumValue("eSkyLineIconType", 0) | cEnumValue("eExplosionIconType", 1)
    | cEnumValue("eAntennaeIconType", 2) | cEnumValue("eMGNIconType", 3));

// cBuildingImpBase
cFxString cBuildingImpBase::sClassName("cBuildingImpBase");
cTypeList cBuildingImpBase::sBaseTypes(cTypeLink("cSimpleTequilaTaggedEffectBase") | cTypeLink("cNodeHierarchy")
                                       | cTypeLink("cSeatBase") | cTypeLink("cSprite") | cTypeLink("sWeaponBase"));
cClassDescriptor cBuildingImpBase::sClass(cFxString("cBuildingImpBase"), cFxString("cUnitCarrierBase"),
                                          cBuildingImpBase::create, &cBuildingImpBase::sBaseTypes, 0);
static cPropertyGroup sBuildingImpBaseGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cBuildingImpBase::sClass);

#define BASE_PROPERTY(DefClass, TypeName, Member, Count, ElemSize) \
    REFLECT_PROPERTY(DefClass, cBuildingImpBase, TypeName, Member, Count, ElemSize)

REFLECT_REGISTRAR(cBuildingImpBaseRegistrar, sBuildingImpBaseRegistrar)

inline cBuildingImpBaseRegistrar::cBuildingImpBaseRegistrar() {
    BASE_PROPERTY(cSUInt32PropertyDef, "sUInt32", mUnitFlags, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cSprite", mUnitSprite, 1, 4);
    BASE_PROPERTY(cEnumPropertyDef, "eBuildingIconType", mBuildingIconType, 1, 4);
    BASE_PROPERTY(cEnumPropertyDef, "eBoolean", mNoBurntColour, 1, 4);

    static cPropertyGroup sModels(cFxString("Models"), cFxStringBuf("Model Data"),
                                  &cBuildingImpBase::sClass);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mpModel, 1, 4);
    BASE_PROPERTY(cNodeHierarchyResource, "cNodeHierarchy", mpDeadModel, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mYOffset, 1, 4);
    BASE_PROPERTY(cSInt8PropertyDef, "sInt8", UseAnim, 1, 1);
    static cPropertyGroupEnd sModelsEnd;

    static cPropertyGroup sHealth(cFxString("Health_And_Damage"), cFxStringBuf("Collision and Health"),
                                  &cBuildingImpBase::sClass);
    BASE_PROPERTY(cSUInt32PropertyDef, "sUInt32", mIndestructible, 1, 4);
    BASE_PROPERTY(cSUInt32PropertyDef, "sUInt32", mDamageFromVehicleCollisions, 1, 4);
    static cPropertyGroupEnd sHealthEnd;

    static cPropertyGroup sEffects(cFxString("SpecialEffects"), cFxStringBuf("Special Effects"),
                                   &cBuildingImpBase::sClass);
    BASE_PROPERTY(cObjectPropertyDef, "sExplodeBase", mExplodeType, 1, 4);
    BASE_PROPERTY(cTextureResource, "cTexture", mpScorchTexture, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mfGroundLightFactor, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mfGroundLightColourSaturation, 1, 4);
    static cPropertyGroupEnd sEffectsEnd;

    static cPropertyGroup sSounds(cFxString("Sounds"), cFxStringBuf("Sounds"),
                                  &cBuildingImpBase::sClass);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", mpConstructionSound, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cSoundBase", mpAmbientLoop, 1, 4);
    static cPropertyGroupEnd sSoundsEnd;

    static cPropertyGroup sCamera(cFxString("Camera"), cFxStringBuf("Camera"),
                                  &cBuildingImpBase::sClass);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mCamPos, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mCamPos2, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mCamLookPos, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mCamLookPos2, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mCamCloseUpPos, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mMultiplayerCamPos, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mMultiplayerCamLookPos, 1, 16);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mPivotOffset, 1, 16);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat32", mLagFactor, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat32", mMaximumCameraSpeed, 1, 4);
    static cPropertyGroupEnd sCameraEnd;

    static cPropertyGroup sTargetting(cFxString("Targetting"), cFxStringBuf("Targetting"),
                                      &cBuildingImpBase::sClass);
    BASE_PROPERTY(cSVector4PropertyDef, "sVector4", mAimOffsetPos, 1, 16);
    BASE_PROPERTY(cSUInt32PropertyDef, "sUInt32", mbUseAimOffsetPosition, 1, 4);
    static cPropertyGroupEnd sTargettingEnd;

    static cPropertyGroup sGuarding(cFxString("Guarding"), cFxStringBuf("Guarding"),
                                    &cBuildingImpBase::sClass);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mMinGuardRadius, 1, 4);
    static cPropertyGroupEnd sGuardingEnd;

    static cPropertyGroup sScrollRegion(cFxString("ScrollRegion"), cFxStringBuf("ScrollRegion"),
                                        &cBuildingImpBase::sClass);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mRevConCameraAngleUp, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sScrollRegionEnd;

    static cPropertyGroup sAdvanced(cFxString("AdvancedControls"), cFxStringBuf("Advanced Scroll Region"),
                                    &cBuildingImpBase::sClass);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    BASE_PROPERTY(cObjectPropertyDef, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    BASE_PROPERTY(cSFloatPropertyDef, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedEnd;
}

// cBuildingImp
cFxString cBuildingImp::sClassName("cBuildingImp");
cTypeList cBuildingImp::sBaseTypes((cTypeLink(0)));
cClassDescriptor cBuildingImp::sClass(cFxString("cBuildingImp"), cFxString("cUnitCarrier"), 0,
                                      &cBuildingImp::sBaseTypes, 0);
static cPropertyGroup sBuildingImpGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cBuildingImp::sClass);

REFLECT_REGISTRAR(cBuildingImpRegistrar, sBuildingImpRegistrar)

inline cBuildingImpRegistrar::cBuildingImpRegistrar() {
    static cPropertyGroup sPassengers(cFxString("BuildingPassengers"), cFxStringBuf("Passengers"),
                                      &cBuildingImp::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cBuildingImp, "cUnit", mPassenger, 10, 4);
    static cPropertyGroupEnd sPassengersEnd;
    REFLECT_PROPERTY(cEnumPropertyDef, cBuildingImp, "eBoolean", mLockToSurface, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, cBuildingImp, "sVector4", mNavalGuardOffset, 1, 16);
}

// cBuilding
cFxString cBuilding::sClassName("cBuilding");
cTypeList cBuilding::sBaseTypes(cTypeLink("cBuildingImpBase") | cTypeLink("cTroop") | cTypeLink("cHorse"));
cClassDescriptor cBuilding::sClass(cFxString("cBuilding"), cFxString("cBuildingImp"), cBuilding::create,
                                   &cBuilding::sBaseTypes, 0);
static cPropertyGroup sBuildingGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cBuilding::sClass);

REFLECT_REGISTRAR(cBuildingRegistrar, sBuildingRegistrar)

inline cBuildingRegistrar::cBuildingRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cBuilding, "cBuildingImpBase", mBase, 1, 4);
}

// cMorphingBuilding
cFxString cMorphingBuilding::sClassName("cMorphingBuilding");
cTypeList cMorphingBuilding::sBaseTypes(cTypeLink("cBuildingImpBase") | cTypeLink("cTroop") | cTypeLink("cHorse"));
cClassDescriptor cMorphingBuilding::sClass(cFxString("cMorphingBuilding"), cFxString("cBuildingImp"),
                                           cMorphingBuilding::create, &cMorphingBuilding::sBaseTypes, 0);
static cPropertyGroup sMorphingBuildingGroup(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &cMorphingBuilding::sClass);

REFLECT_REGISTRAR(cMorphingBuildingRegistrar, sMorphingBuildingRegistrar)

inline cMorphingBuildingRegistrar::cMorphingBuildingRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseWF, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseXY, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseTT, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseSE, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseUW, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseNeutral, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cMorphingBuilding, "cBuildingImpBase", mBaseAG, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cMorphingBuilding, "eArmy", mAllegiance, 1, 4);
}

// never written; ~cBuildingImp walks them
u8 gBuildingTypeCount;
cBuildingImpBase* gBuildingTypes;
