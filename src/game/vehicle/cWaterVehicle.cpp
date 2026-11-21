// cWaterVehicleBase and cWaterVehicle: the boats and submarines (the type data, the reflection functions, the dive and surface
// states, the air of a submarine, the spray and grounding sounds) and the unit's static initialiser.
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehiclePhysicsBase.h"
#include "game/cWaterVehicleSoundBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/kuju_ps.h"
#include "game/net/cGame.h"
#include "game/cLevelDescription.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cWaterVehiclePhysics.h"
#include "game/cPhysicsObject.h"
#include "game/cMemTag.h"
#include "game/cWaterVehicleNetState.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cWorld.h"
#include "game/cSimpleTequilaTaggedEffect.h"
#include "game/cSimpleTequilaTaggedEffectBase.h"
#include "game/cTaggedEffectList.h"
#include "game/net/cDrowningMessage.h"
#include "game/net/cSubmarineDiveMessage.h"
#include "game/net/cOrder.h"
#include "game/net/cRemoteWaterVehicleOrder.h"
#include "game/net/cBeachOrder.h"
#include "game/net/event_ids.h"
#include "game/net/sTreeNode.h"
#include "game/sNodeTagQuery.h"
#include "game/cProbeHit.h"
#include "game/sBounds.h"
#include "game/unit_state_calls.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/relation_calls.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/msl_math_calls.h"
#include "game/net/cAttachedWeapon.h"
#include "game/sQuaternion.h"
#include "game/aim_math.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroup.h"
#include "game/cFxStringBuf.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cObjectPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt16PropertyDef.h"
#include "game/cSInt8PropertyDef.h"
#include "game/cTequilaEffectResource.h"
#include "game/cFlagsDescriptor.h"
#include "game/cFlagValue.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cUnit.h"
#include "game/cCubicCurve.h"
#include "game/cWorldObject.h"
#include "game/cWorldQuadtree.h"
#include "game/cGroundProbe.h"

extern cMemTag gLevelTag;            // the memory tag the controllers and the sound state are allocated with

extern const sQuaternion kQuaternionIdentity;

extern "C" {
cActionStack* unitGetActions(cUnit* unit);
f32 gameGetTimeSeconds();
f32 objectQueryGroundHeight(cWorldObject* object);
void unitSetVelocity(cPhysicsObject* unit, const sVector4* velocity);
int hudPlaySoundAtCamera(sHud* hud, int sound, int, int);
int unitIsCommandedByLocalPlayer(cPlayerControllers* players, cUnit* unit);
sMatrix* physicsHandleGetPoseMatrix(const cPhysHandle* handle, sMatrix* out);
f32 physHandleGetBodyCPitch(cPhysHandle* handle);
f32 physGetMotorBValue(cPhysHandle* handle);
const sVector4* physHandleGetVelocity(cPhysHandle* handle);
void physPassVectorToBodyA(cPhysHandle* handle, const sVector4* v);
sVector4* physGetBodyAForce(cPhysHandle* handle);
void physSetBodyAForce(cPhysHandle* handle, const sVector4* v);
sVector4* physGetBodyATorque(cPhysHandle* handle);
void physSetBodyATorque(cPhysHandle* handle, const sVector4* v);
void modelDrawJoints(cAnimatedModel* model, bool (*filter)(sTreeNode*, cWaterVehicle*), cWaterVehicle* data);
}

extern u8 gAlphaLevel;                 // the draw state's alpha level (drawState)
extern u32 gDrawnPlayerIndex;                // the view being drawn
extern const f32 kNearlyOne;          // 0.95
extern f32 gFrameTime;                // the time of one frame
extern f32 gGameTime;                // the game time
extern cPlayerControllers* gPlayerControllers;      // the local players

s32 gDrowningMessageTypeId;                       // the type id of the message cDrowningMessage
s8 gDrowningMessageTypeIdGuard;                        // its guard
s32 gSubmarineDiveMessageTypeId;                       // the type id of the dive / surface message cSubmarineDiveMessage
s8 gSubmarineDiveMessageTypeIdGuard;                        // its guard

REFLECT_REGISTER_PROPERTY(cWaterVehicleBase)
REFLECT_SAVE(cWaterVehicleBase)
REFLECT_CREATE(cWaterVehicleBase)
REFLECT_ISKINDOF(cWaterVehicleBase, cSurfaceVehicleBase)

REFLECT_RESOLVE(cWaterVehicleBase, cSurfaceVehicleBase)

REFLECT_GET_CLASS(cWaterVehicleBase)

REFLECT_PROPERTIES(cWaterVehicleBase, cSurfaceVehicleBase)

int cWaterVehicleBase::getPool() {
    return 0;
}

void cWaterVehicleBase::endCreate() {
}

// the new-engine physics bases default to the old ones
void cWaterVehicleBase::onLevelLoaded() {
    cSurfaceVehicleBase::onLevelLoaded();
    if (!mPhysicsBaseNewEngine) {
        mPhysicsBaseNewEngine = mPhysicsBase;
    }
    if (!mAltPhysicsBaseNewEngine) {
        mAltPhysicsBaseNewEngine = mAltPhysicsBase;
    }
}

cWaterVehicleBase::cWaterVehicleBase() {
    mPhysicsBase = 0;
    mAltPhysicsBase = 0;
    mPhysicsBaseNewEngine = 0;
    mAltPhysicsBaseNewEngine = 0;
    mpWaterVehicleSoundBase = 0;
    mWaterVehicleFlags = 0;
    mDiveDepth = -0.5f;
    mDiveTime = 2.0f;
    mOxygenTime = 30.0f;
    mOxygenRechargeTime = 10.0f;
    mDrownDamagePerSecond = 100;
    mpOneShotSurfacingEffect = 0;
    mpOneShotDivingEffect = 0;
    mpDivingSound = 0;
    mpSurfacingSound = 0;
    mpSurfacingAlarm = 0;
    mPathFindingMinWaterDepth = 1;
    mPathFindingMaxWaterDepth = 4;
}

REFLECT_REGISTER_PROPERTY(cWaterVehicle)
REFLECT_SAVE(cWaterVehicle)
REFLECT_CREATE(cWaterVehicle)
REFLECT_ISKINDOF(cWaterVehicle, cSurfaceVehicle)

REFLECT_RESOLVE(cWaterVehicle, cSurfaceVehicle)

REFLECT_GET_CLASS(cWaterVehicle)

REFLECT_PROPERTIES(cWaterVehicle, cSurfaceVehicle)

cWaterVehicle::cWaterVehicle() : mMovementController(reinterpret_cast<cMovingUnit*>(this)) {
    mpPhysics = 0;
    mpDivePhysics = 0;
    mBase = 0;
    mSubmerged = 0.0f;
    mAir = 1.0f;
    mAlarmTime = 0.0f;
    mAirAlarmPulse = 255.0f;
    mAlarmPeriod = 0.0f;
    mAlarmStart = 0.0f;
    mSprayLeft = 0.0f;
    mSprayRight = 0.0f;
    mDiveFlag = 0;
    mSavedAlphaLevel = 0xFF;
    mBeachState = 0;
    mDiveAnimState = 1;
    mbBeached = 0;
    mSinkTilt = 0.0f;
    clearSubmergeEffects();
    mPropellerCount = 0;
    mPropellerAngle = 0.0f;
    mPropellerSpeed = 0.0f;
    for (int i = 0; i < 4; i++) {
        mpPropellerNodes[i] = 0;
    }
    mRadarCount = 0;
    for (int i = 0; i < 4; i++) {
        mpRadarNodes[i] = 0;
        mRadarAngles[i] = 0.0f;
    }
    mScopeCount = 0;
    for (int i = 0; i < 4; i++) {
        mpScopeNodes[i] = 0;
        mScopeAngles[i] = 0.0f;
        mScopeTargetAngles[i] = 0.0f;
        mScopeTimers[i] = 0.0f;
    }
    mRudderCount = 0;
    for (int i = 0; i < 2; i++) {
        mpRudderNodes[i] = 0;
    }
    mAileronCount = 0;
    for (int i = 0; i < 2; i++) {
        mpAileronNodes[i] = 0;
    }
    if (gGame.mIsNetworkGame) {
        mpNetSender = new (gLevelTag, 0) cWaterVehicleNetState(this);
    }
    for (int i = 0; i < 2; i++) {
        mViewAlliedTarget[i] = 0.0f;
        mViewAlliedFade[i] = 0.0f;
    }
    mCurrentViewFade = 0.0f;
}

// Defined below.
extern f32 gSprayLevelEasing;
extern f32 kSpraySpeedWeight;
extern f32 kSpraySideVelocityWeight;

// the physics controllers (the submerged one only for a diving vessel: flags 1 and 4), the sound state, then
// cSurfaceVehicle's start-up
void cWaterVehicle::onLevelLoaded() {
    mpTypeData = mBase;
    s32 kind = gGame.mpMissionInfo->mPhysEngine;
    if (kind != 2) {
        mPhysEngine = kind;
    }
    cWaterVehiclePhysicsBase* physics = mBase->getEnginePhysicsBase(mPhysEngine);
    cSurfaceVehiclePhysics* controller = new (gLevelTag, 0) cWaterVehiclePhysics(physics, mPhysEngine);
    mpPhysics = controller;
    controller->attach(reinterpret_cast<cPhysicsObject*>(this));
    if ((mBase->mWaterVehicleFlags & 1) && (mBase->mWaterVehicleFlags & 4)) {
        physics = mBase->getEngineAltPhysicsBase(mPhysEngine);
        controller = new (gLevelTag, 0) cWaterVehiclePhysics(physics, mPhysEngine);
        mpDivePhysics = controller;
        controller->attach(reinterpret_cast<cPhysicsObject*>(this));
    }
    mWasSubmerged = isSubmerged();
    if (mBase->getWaterVehicleSoundBase()) {
        cWaterVehicleSounds* sound = new (gLevelTag, 0) cWaterVehicleSounds(mBase->getWaterVehicleSoundBase());
        mpSound = sound;
        if (sound) {
            sound->mpPosition = &mPosition;
        }
    }
    cSurfaceVehicle::onLevelLoaded();
    getDraft();
    getPathFindingMinWaterDepth();
}

// a remote unit takes the network order
cOrder* cWaterVehicle::createDefaultOrder(int flag) {
    if (mRemote) {
        return new cRemoteWaterVehicleOrder(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 0);
    }
    return cSurfaceVehicle::createDefaultOrder(flag);
}

// the frame update: a submerged submarine uses up its air (and drowns without it; the low-air alarm pulses
// mAirAlarmPulse), a surfaced one breathes again; the grounding sound and its damage; cSurfaceVehicle's update; the dive state
// change, the spray and the view fades
int cWaterVehicle::onUpdate() {
    mAirAlarmPulse = 255.0f;
    if (mSubmerged > 0.9f) {
        if (gGame.anyViewNotReady()) {
            if (mAir > 0.0f) {
                f32 frame = gFrameTime;
                mAir -= frame / mBase->mOxygenTime;
            } else if (gGameTime > 1.0f + mLastHazardDamageTime) {
                takeDamage(1.0f, this, 0xC, mBase->mDrownDamagePerSecond, 0);
                if (objectIsLive(this) && !unitIsCommandedByLocalPlayer(gPlayerControllers, this)) {
                    cDrowningMessage message;
                    msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId));
                }
                mLastHazardDamageTime = gGameTime;
            }
            if (mAir <= 0.5f) {
                f32 now = gameGetTimeSeconds();
                if (now > mAlarmTime) {
                    if (mpPlayer) {
                        hudPlaySoundAtCamera(gPlayerControllers->mpPlayer[0]->mpHud, 0x24, 0, 0);
                    }
                    f32 t = mAir / 0.5f;
                    mAlarmStart = now;
                    f32 period = 3.0f * t + 0.55f * (1.0f - t);
                    mAlarmTime = now + period;
                    mAlarmPeriod = period / 2.0f;
                }
                mAirAlarmPulse = 255.0f * ((1.0f + (f32)cos(6.2831855f * ((now - mAlarmStart) / mAlarmPeriod))) / 2.0f);
            }
        }
        if (mBase->mWaterVehicleFlags & 2) {
            mbInvisible = 1;
        }
        if ((mBase->mWaterVehicleFlags & 8) && (unitSelectWeapon(static_cast<cOrderUnit*>(static_cast<cReflect*>(this)), 1)->mFlags & 0x400)) {
            waterVehicleRefreshInvisDetection(this);
        }
    } else {
        if (mAir < 1.0f) {
            f32 frame = gFrameTime;
            mAir += frame / mBase->mOxygenRechargeTime;
        }
        mbInvisible = 0;
    }
    mAir = clampInPlace(mAir, 0.0f, 1.0f);
    if (getPhysicsController()->mpHandle) {
        cWaterVehicleSounds* sound = static_cast<cWaterVehicleSounds*>(mpSound);
        if (objectIsLive(this) && State
            && ((mpPlayer && static_cast<cWaterVehiclePhysics*>(getPhysicsController())->mAgroundFloatCount > 0)
                || (!mpPlayer && static_cast<cWaterVehiclePhysics*>(getPhysicsController())->mAgroundFloatCount >= 4))) {
            sound->startGrounding(&mPosition);
            if (gGameTime > 1.0f + mLastHazardDamageTime) {
                takeDamage(1.0f, this, 0xC, (int)(3.0f * mBase->mDrownDamagePerSecond), 0);
                mLastHazardDamageTime = gGameTime;
            }
        } else {
            sound->stopGrounding();
        }
    }
    int result = updateVehicle();
    animateJoints();
    if (mWasSubmerged != (mSubmerged > 0.9f)) {
        waterVehicleSwapPhysics(this);
        mWasSubmerged = mSubmerged > 0.9f;
    }
    waterVehicleUpdateSpray(this);
    if (mpSound) {
        static_cast<cWaterVehicleSounds*>(mpSound)->setSprayVolume(mSprayLeft, mSprayRight);
    }
    waterVehicleUpdateViewFade(this);
    return result;
}

// the physics controller aground on fewer than 4 floats, and manned
bool cWaterVehicle::isTransferable() {
    if (static_cast<cWaterVehiclePhysics*>(getPhysicsController())->mAgroundFloatCount < 4 && isManned()) {
        return true;
    }
    return false;
}

// the left and right spray (mSprayLeft / mSprayRight) eased towards the side levels while the hull is at the waterline
extern "C" void waterVehicleUpdateSpray(cWaterVehicle* vehicle) {
    sVector4 left = psScale4(vehicle->mRight, -1.0f);
    f32 leftLevel = waterVehicleGetSideSpray(vehicle, &left);
    f32 rightLevel = waterVehicleGetSideSpray(vehicle, &vehicle->mRight);
    cNodeHierarchy* resource = vehicle->mpModel->mpResource;
    f32 height = resource->mMax.y - resource->mMin.y;
    f32 buoyancy = vehicle->getPhysicsController()->getParams()->buoyancy;
    f32 water = gWorld->mWaterLevel;
    f32 depth = height * (1.0f - buoyancy);
    f32 factor = vehicle->mPosition.y - (water - depth);
    double a = __fabs(factor);
    factor = (f32)a;
    factor = clampByOd(factor, 0.0f, 1.0f);
    f32 wet = 1.0f - factor;
    vehicle->mSprayLeft = wet * ((1.0f - gSprayLevelEasing) * leftLevel) + gSprayLevelEasing * vehicle->mSprayLeft;
    vehicle->mSprayRight = wet * ((1.0f - gSprayLevelEasing) * rightLevel) + gSprayLevelEasing * vehicle->mSprayRight;
}

f32 gSprayLevelEasing = 0.1f;                // the spray levels' easing (the share of the old value kept each frame)
f32 kSpraySpeedWeight = 0.15f;               // the spray's share of the speed
f32 kSpraySideVelocityWeight = 0.25f;               // its share of the velocity along the side

// the spray of one side: the speed and the velocity along the side's direction, over 5, clamped to 0..1
extern "C" f32 waterVehicleGetSideSpray(cWaterVehicle* vehicle, const sVector4* side) {
    f32 share = vehicle->mSpeed;
    f32 speed = kSpraySpeedWeight * share;
    f32 along = kSpraySideVelocityWeight * psDot3(side, &vehicle->mVelocity);
    f32 level = (speed + along) / 5.0f;
    level = clampByOd(level, 0.0f, 1.0f);
    return level;
}

// the detection of invisible units for each of the seven armies
extern "C" void waterVehicleRefreshInvisDetection(cWaterVehicle* vehicle) {
    for (u32 army = 0; army < 7; army++) {
        unitRefreshInvisDetection(vehicle, army);
    }
}

// the submerged physics base while submerged (a diving vessel: flag 4)
cSurfaceVehiclePhysicsBase* cWaterVehicle::getCurrentPhysicsBase() {
    if (mSubmerged > 0.9f && (mBase->mWaterVehicleFlags & 4)) {
        return mBase->getEngineAltPhysicsBase(mPhysEngine);
    }
    return mBase->getEnginePhysicsBase(mPhysEngine);
}

// a submarine (flag 1) dives or surfaces; another vessel only acts while surfaced
int cWaterVehicle::toggleDive() {
    if (mBase->mWaterVehicleFlags & 1) {
        if (mSubmerged > 0.9f) {
            cSubmarineDiveMessage message(0);
            msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId));
        } else {
            cSubmarineDiveMessage message(1);
            msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId));
        }
    } else if (!(mSubmerged > 0.9f)) {
        queueVoice(0x1C);
    }
    return 1;
}

// a submarine may always surface
extern "C" int waterVehicleCanSurface(cWaterVehicle* vehicle) {
    return 1;
}

// a submarine may dive where the terrain under the four bottom corners of its model (in the world) stays below
// the ground height less the hull and the dive depth; a probe that hits land above the water level counts as 0
extern "C" int waterVehicleCanDive(cWaterVehicle* vehicle) {
    sBounds box = *reinterpret_cast<const sBounds*>(&vehicle->mpModel->mpResource->mMin);   // mMin, mMax
    f32 ground = objectQueryGroundHeight(vehicle);
    f32 hull = box.mMax.y - box.mMin.y;
    f32 limit = ground - (hull + vehicle->mBase->mDiveDepth);
    for (u32 i = 0; i < 4; i++) {
        sVector4 corner;
        corner.x = (i & 1) ? box.mMax.x : box.mMin.x;
        corner.y = 0.0f;
        corner.z = (i & 2) ? box.mMax.z : box.mMin.z;
        psXformPoint(&corner, &corner, &vehicle->mRight);
        cProbeHit hit;
        f32 height = getTerrainHeight(&hit, corner.x, corner.z);
        if (hit.isHit() && (height <= gWorldInstance->mSeabedHeight || height < ground - 5.0f)) {
            height = 0.0f;
        }
        if (height > limit) {
            return 0;
        }
    }
    return 1;
}

// the invisibility's alpha, scaled by how far it is submerged
f32 cWaterVehicle::getInvisibilityAlpha() {
    if (!objectIsLive(this)) {
        return 1.0f;
    } else {
        f32 alpha = unitGetInvisAlpha(this);
        f32 t = mSubmerged;
        return t * (alpha - 1.0f) + 1.0f;
    }
}

// the dive state changed: the controller now in use takes over the old one's actor (its pose, motor values,
// velocity and the body vectors), and the old one lets its actor go
extern "C" void waterVehicleSwapPhysics(cWaterVehicle* vehicle) {
    cSurfaceVehiclePhysics* physics[2] = {0, 0};      // the controller given up, the one taking over
    cPhysHandle* handle[2] = {0, 0};     // their actors
    if (vehicle->mpDivePhysics) {
        if (!(vehicle->mSubmerged > 0.9f)) {   // surfacing: the dive controller hands over
            physics[0] = vehicle->mpDivePhysics;
            physics[1] = vehicle->mpPhysics;
        } else {
            physics[0] = vehicle->mpPhysics;
            physics[1] = vehicle->mpDivePhysics;
        }
        if (!physics[1]->mFlag1C) {
            physics[1]->createActor();
        }
        if (physics[0]) {
            handle[0] = physics[0]->mpHandle;
        }
        if (physics[1]) {
            handle[1] = physics[1]->mpHandle;
        }
        if (handle[0] && handle[1]) {
            sMatrix pose;
            physicsHandleGetPoseMatrix(handle[0], &pose);
            f32 barrel = handle[0]->mpSet->mCountC ? physHandleGetBodyCPitch(handle[0]) : 0.0f;
            f32 motor = handle[0]->mpSet->mCountB ? physGetMotorBValue(handle[0]) : 0.0f;
            handle[1]->setPoseFromMatrix((const cMatrix4x4*)&pose, motor, barrel);
            handle[1]->setVelocity(physHandleGetVelocity(handle[0]));
            physPassVectorToBodyA(handle[1], reinterpret_cast<const sVector4*>(reinterpret_cast<u8*>(handle[0]) + 0x120));
            physSetBodyAForce(handle[1], physGetBodyAForce(handle[0]));
            physSetBodyATorque(handle[1], physGetBodyATorque(handle[0]));
        }
        if (physics[0]) {
            physics[0]->release();
        }
    }
}

// the height the movement controller keeps above the ground: the model's height above the waterline (the physics
// base's buoyancy), towards the dive depth below the top as a submarine submerges
f32 cWaterVehicle::getDraft() {
    cNodeHierarchy* resource = mpModel->mpResource;
    f32 height = resource->mMax.y - resource->mMin.y;
    f32 depth = height * (1.0f - getPhysicsController()->getParams()->buoyancy);
    if (mBase->mWaterVehicleFlags & 1) {
        f32 dive = mpModel->mpResource->mMax.y + mBase->mDiveDepth;
        depth = depth * (1.0f - mSubmerged) + dive * mSubmerged;
    }
    return depth;
}

// cSurfaceVehicle's records, then this vessel's nodes by tag: up to four each of 0x1D, 4 and 5, two of 0x88 / 0x89
// and two of 0x86 / 0x87, each count kept beside its list
static inline u8 collectedCount(u8 count, u8 maximum) {
    return count < maximum ? count : maximum;
}

void cWaterVehicle::onModelSet() {
    cSurfaceVehicle::onModelSet();
    if (!(mFlags & 0x100000)) {
        sNodeTagQuery query;
        query.mType = 0x1D;
        query.mMaximum = 4;
        query.mCount = 0;
        query.mpNodes = mpPropellerNodes;
        query.mpParents = 0;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        mPropellerCount = collectedCount(query.mCount, 4);
        query.mType = 4;
        query.mMaximum = 4;
        query.mCount = 0;
        query.mpNodes = mpRadarNodes;
        query.mpParents = 0;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        mRadarCount = collectedCount(query.mCount, 4);
        query.mType = 5;
        query.mMaximum = 4;
        query.mCount = 0;
        query.mpNodes = mpScopeNodes;
        query.mpParents = 0;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        mScopeCount = collectedCount(query.mCount, 4);
        query.mType = 0x88;
        query.mMaximum = 2;
        query.mCount = 0;
        query.mpNodes = mpRudderNodes;
        query.mpParents = 0;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        query.mType = 0x89;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        mRudderCount = collectedCount(query.mCount, 2);
        query.mType = 0x86;
        query.mMaximum = 2;
        query.mCount = 0;
        query.mpNodes = mpAileronNodes;
        query.mpParents = 0;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        query.mType = 0x87;
        modelNodeTreeWalk(mpModel->mpNode, modelNodeCollectByType, 0, &query);
        mAileronCount = collectedCount(query.mCount, 2);
    }
}

// the joints' rotation at rest
static inline void resetRotation(sQuaternion& rotation) {
    rotation.x = kQuaternionIdentity.x;
    rotation.y = kQuaternionIdentity.y;
    rotation.z = kQuaternionIdentity.z;
    rotation.w = kQuaternionIdentity.w;
}

// multiplies the rotation by a turn about y
static inline void spinAboutY(sQuaternion& rotation, f32 angle) {
    sQuaternion q = rotation;
    f32 c = cos(angle * 0.5f);
    f32 s = sin(angle * 0.5f);
    rotation.x = q.x * c - q.z * s;
    rotation.y = q.w * s + q.y * c;
    rotation.z = q.z * c + q.x * s;
    rotation.w = q.w * c - q.y * s;
}

static inline f32 cosine(f32 angle) {
    return (f32)cos(angle);
}

static inline f32 sine(f32 angle) {
    return (f32)sin(angle);
}

// spinAboutY with the half angle written / 2.0f
static inline void spinAboutYDiv1(sQuaternion& rotation, f32 angle) {
    sQuaternion q = rotation;
    f32 c = cosine(angle / 2.0f);
    f32 s = sine(angle / 2.0f);
    rotation.x = q.x * c - q.z * s;
    rotation.y = q.w * s + q.y * c;
    rotation.z = q.z * c + q.x * s;
    rotation.w = q.w * c - q.y * s;
}

// and about x (cSurfaceVehicle's wheel spin)
static inline void spinAboutX(sQuaternion& rotation, f32 angle) {
    f32 half = angle / 2.0f;
    sQuaternion q = rotation;
    f32 c = cos(half);
    f32 s = sin(half);
    rotation.x = q.w * s + q.x * c;
    rotation.y = q.y * c + q.z * s;
    rotation.z = q.z * c - q.y * s;
    rotation.w = q.w * c - q.x * s;
}

// -1 for a joint on the right of the model (x above 0), else 1
static inline f32 sideSign(cModelNode* node) {
    return -node->mLocalPosition.x >= 0.0f ? -1.0f : 1.0f;
}

// the joints' animation: the propellers (tags 0x88 / 0x89, about y; 0x86 / 0x87, about x) turn with the movement
// controller's speed, the rudders (0x1D) with the eased steering, the radar dishes (4) at their own rates, the searching
// turrets (5) towards a random heading now and then; then the model's dive animation (mDiveAnimState: 0 surfaced, 1 diving, 2
// submerged, 3 surfacing)
void cWaterVehicle::animateJoints() {
    if (objectIsLive(this)) {
        u32 i;
        f32 speed = static_cast<cSurfaceVehicleController*>(getWaterController())->getTurnRate();
        for (i = 0; i < mRudderCount; i++) {
            if (mpRudderNodes[i]) {
                resetRotation(mpRudderNodes[i]->mRotation);
                spinAboutYDiv1(mpRudderNodes[i]->mRotation, 0.7853982f * speed);
            }
        }
        for (i = 0; i < mAileronCount; i++) {
            if (mpAileronNodes[i]) {
                resetRotation(mpAileronNodes[i]->mRotation);
                cModelNode* node = mpAileronNodes[i];
                spinAboutX(node->mRotation, 0.5235988f * speed * sideSign(node));
            }
        }
        sQuaternion rotation = kQuaternionIdentity;
        f32 push = mThrottle;
        mPropellerSpeed = 0.0125f * push + mPropellerSpeed;
        mPropellerSpeed = clampByOd(mPropellerSpeed, 0.0f, 0.44879895f);
        mPropellerAngle += mPropellerSpeed;
        mPropellerSpeed *= 0.9f;
        for (i = 0; i < mPropellerCount; i++) {
            cModelNode* node = mpPropellerNodes[i];
            if (node) {
                spinAboutYDiv1(node->mRotation, mPropellerSpeed * sideSign(node));
            }
        }
        for (i = 0; i < mRadarCount; i++) {
            if (mpRadarNodes[i]) {
                resetRotation(rotation);
                f32 frame = gFrameTime;
                f32 sign = sideSign(mpRadarNodes[i]);
                mRadarAngles[i] += sign * (6.2831855f / (i + 1) * frame);
                spinAboutYDiv1(rotation, mRadarAngles[i]);  // the angles in place: the spin's parameters, above its cosine
                mpRadarNodes[i]->mRotation = rotation;
            }
        }
        for (i = 0; i < mScopeCount; i++) {
            if (mpScopeNodes[i]) {
                if (mScopeTimers[i] <= 0.0f) {
                    f32 diff = mScopeTargetAngles[i] - mScopeAngles[i];
                    if (__fabsf(diff) < 0.1f) {
                        mScopeTimers[i] = 1.0f + randomFloatBelow(3.0f);
                    } else {
                        if (diff > 3.1415927f || diff < -3.1415927f) {
                            diff = -diff;
                        }
                        if (diff > 0.0f) {
                            mScopeAngles[i] += 0.1f;
                        } else {
                            mScopeAngles[i] -= 0.1f;
                        }
                        mScopeAngles[i] = wrapAngle(mScopeAngles[i]);
                        resetRotation(rotation);
                        spinAboutYDiv1(rotation, mScopeAngles[i]);
                        mpScopeNodes[i]->mRotation = rotation;
                    }
                } else {
                    f32 dt = gFrameTime;
                    mScopeTimers[i] -= dt;
                    if (mScopeTimers[i] <= 0.0f) {
                        mScopeTargetAngles[i] = randomFloatBelow(6.2831855f);
                    }
                }
            }
        }
        if (unitIsCarrierGroup(this)) {
            cAnimatedModel* model = mpModel;
            if (model->mpResource->mAnimationCount) {
                cOrder* current = unitGetActions(this)->mpCurrent;
                if (model && current) {
                    current->getOrderType();
                    switch (mDiveAnimState) {
                    case 1:
                        if (mbBeached) {
                            if (model) {
                                model->playAnimation(2, 0.0f);
                                model->queueAnimation(3, 0.0f);
                            }
                            mDiveAnimState = 2;
                        } else if (model->mAnimationState != 1) {
                            model->playAnimation(1, 0.0f);
                            model->queueAnimation(1, 0.0f);
                        }
                        break;
                    case 2:
                        if (model && model->mAnimationState == 2) {
                            model->advanceAnimation(gFrameTime);
                        } else {
                            mDiveAnimState = 3;
                        }
                        break;
                    case 3:
                        if (!mbBeached) {
                            if (model) {
                                model->playAnimation(0, 0.0f);
                                model->queueAnimation(1, 0.0f);
                            }
                            mDiveAnimState = 0;
                            mBeachState = 2;
                        } else if (model->mAnimationState != 3) {
                            model->playAnimation(3, 0.0f);
                            model->queueAnimation(3, 0.0f);
                        }
                        break;
                    case 0:
                        if (model && model->mAnimationState == 0) {
                            model->advanceAnimation(gFrameTime);
                        } else {
                            mDiveAnimState = 1;
                        }
                        break;
                    }
                }
            }
        }
    }
}

// dives when the air is at least 0.33 and allows it
int cWaterVehicle::goInvisible() {
    if ((mBase->mWaterVehicleFlags & 1) && !(mSubmerged > 0.9f) && mAir >= 0.33f && waterVehicleCanDive(this)) {
        cSubmarineDiveMessage message(1);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId));
        return 1;
    }
    return 0;
}

// surfaces when allows it
int cWaterVehicle::goVisible() {
    if ((mBase->mWaterVehicleFlags & 1) && !(mSubmerged > 0.9f) && waterVehicleCanSurface(this)) {
        cSubmarineDiveMessage message(0);
        msgQueueDispatch(&static_cast<cMsgQueue&>(*this), &message, getEventTypeId(gSubmarineDiveMessageTypeIdGuard, gSubmarineDiveMessageTypeId));
        return 1;
    }
    return 0;
}

// the wreck's tilt, read where it is used
static inline f32 tiltOf(const cWaterVehicle* vehicle) {
    return vehicle->mSinkTilt;
}

// the wreck: the physics controller lets its actor go; the hull sinks (submerged: tipping forward and 0.75 down a
// frame; surfaced: rolling over as it slows, then pushed down along its forward row) until its bottom reaches the floor, and
// fades out (the base's dead-model decay time) once it is under the ground or settled
static inline f32 mulAdd(f32 x, f32 k, f32 c) { return x * k + c; }

void cWaterVehicle::updateDead() {
    unitUpdateDeathScoreEffect(this);
    cSurfaceVehiclePhysics* controller = getPhysicsController();
    if (controller && controller->mFlag1C) {
        controller->release();
    }
    if (!(mFlags & 0x1000)) {
        sVector4 top;
        boundsGetHighestCornerThroughMatrix(&mpModel->mpResource->mMin, &mRight, &top);
        psAddVec3(&top, &top, &mPosition);
        sVector4 bottom;
        boundsGetLowestCornerThroughMatrix(&mpModel->mpResource->mMin, &mRight, &bottom);
        psAddVec3(&bottom, &bottom, &mPosition);
        f32 ground = objectQueryGroundHeight(this);
        f32 floor = objectProbeGroundHeight(this);
        if (floor <= gWorldInstance->mSeabedHeight || floor < ground - 5.0f) {
            floor = 0.0f;
        }
        bool settled = false;
        if (bottom.y > floor) {
            if (mSubmerged > 0.9f) {
                f32 cosine, sine, angle;
                angle = -0.0021816615f;
                sine = sin(angle);
                cosine = cos(angle);
                psRotateZ(&mUp, sine, cosine);
                mPosition.y -= 0.75f;
            } else {
                f32 angle = mulAdd(mSinkTilt, 0.01308997f, -0.017453292f);
                f32 sine = sin(angle);
                f32 cosine = cos(angle);
                psRotateZ(&mUp, sine, cosine);
                f32 sinkRate = mulAdd(tiltOf(this), 3.0f, 2.0f);
                f32 frame = gFrameTime;
                f32 sink = sinkRate * frame;
                sVector4 velocity = mVelocity;
                psScaleVec4PairsInPlace(velocity, kNearlyOne);
                unitSetVelocity(reinterpret_cast<cPhysicsObject*>(this), &velocity);
                f32 dt = gFrameTime;
                sVector4 step = psScale4PairsZwOwn(velocity, dt);
                sVector4* position = &mPosition;
                psAddVec3AzPtr(position, position, &step);
                if (mForward.y < 0.9f) {
                    mSinkTilt += 0.005f;
                    mSinkTilt = clampByOd(mSinkTilt, 0.0f, 1.0f);
                    mPosition.y -= sink;
                } else {
                    mSinkTilt += 0.02f;
                    mSinkTilt = clampInPlace(mSinkTilt, 0.0f, 1.0f);
                    sVector4 push = psScale4ZwOwn(mForward, sink);
                    psSubVec3AzPtr(position, position, &push);
                }
            }
        } else {
            settled = true;
        }
        if (top.y < ground - 5.0f || settled) {
            if (getSurfaceVehicleBase()->mDeadModelDecayTime > 0.0f) {
                f32 step = gFrameTime;
                mFadeTimer += step;
                if (mFadeTimer < getSurfaceVehicleBase()->mDeadModelDecayTime) {
                    f32 decay = getSurfaceVehicleBase()->mDeadModelDecayTime;
                    f32 time = getSurfaceVehicleBase()->mDeadModelDecayTime;
                    mAlpha = (u8)(255.0f * (time - mFadeTimer) / decay);
                    if (mpModel && mAlpha < 200.0f) {
                        modelSetShapeFlags(mpModel, 0);
                    }
                } else {
                    mFlags |= 0x1000;
                }
            }
        }
        worldPlaceModel(gWorld, mpModel, &mRight, 1);
        mFlags |= 0x20000;
    }
}

void cWaterVehicle::updatePlacement() {
    if (objectIsLive(this)) {
        cSurfaceVehicle::updatePlacement();
    }
}

// a blast moves the controller (0.15 of it while the actor's flag is set)
void cWaterVehicle::applyBlast(cReflect* source, f32 strength, sVector4* __restrict blast) {
    f32 factor = 1.0f;
    if (getPhysicsController()->mFlag1C && ((cPlainPhysHandle*)getPhysicsController()->mpHandle)->mbGroundContact) {
        factor = 0.15f;
    }
    sVector4Copy copy = *reinterpret_cast<const sVector4Copy*>(blast);
    getPhysicsController()->applyBlast(reinterpret_cast<const sVector4*>(&copy), strength * factor);
}

// the draw's joint filter: a joint of the kind 5 (the periscope's) is drawn while its fade level is up, at that level
extern "C" bool waterVehicleDrawJointFilter(sTreeNode* node, cWaterVehicle* vehicle) {
    if (node->mpOwner->mId == 5) {
        f32 fade = vehicle->mCurrentViewFade;
        if (fade <= 10.0f) {
            if (gAlphaLevel) {
                gAlphaLevel = 0;
            }
            return false;
        }
        f32 alpha = 0.003921569f * fade * psLoadU8(&vehicle->mSavedAlphaLevel);
        u8 level = (u8)clampByOd(alpha, 0.0f, 255.0f);
        if (!level) {
            return false;
        }
        if (gAlphaLevel != level) {
            gAlphaLevel = level;
        }
        return true;
    }
    bool drawn = isPlayerOwned(node, vehicle);
    if (drawn && gAlphaLevel != vehicle->mSavedAlphaLevel) {
        gAlphaLevel = vehicle->mSavedAlphaLevel;
    }
    return drawn;
}

// draws the joints with the current view's fade (the draw state's level kept around it)
void cWaterVehicle::drawJoints() {
    if (mpModel) {
        mSavedAlphaLevel = gAlphaLevel;
        mCurrentViewFade = mViewAlliedFade[gDrawnPlayerIndex];
        modelDrawJoints(mpModel, waterVehicleDrawJointFilter, this);
        if (gAlphaLevel != mSavedAlphaLevel) {
            gAlphaLevel = mSavedAlphaLevel;
        }
    }
}

// per local view, the fade towards 255 for a view whose player is allied with the vehicle, else towards 0
extern "C" void waterVehicleUpdateViewFade(cWaterVehicle* vehicle) {
    for (u32 i = 0; i < 2; i++) {
        bool allied = false;
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
        if (player && unitOwnersAreAllied(reinterpret_cast<cNetObject*>(vehicle), player->mpLocalUnit)) {
            allied = true;
        }
        if (allied) {
            vehicle->mViewAlliedTarget[i] = 255.0f;
        } else {
            vehicle->mViewAlliedTarget[i] = 0.0f;
        }
        vehicle->mViewAlliedFade[i] = 8.0f * gFrameTime * (vehicle->mViewAlliedTarget[i] - vehicle->mViewAlliedFade[i]) + vehicle->mViewAlliedFade[i];
    }
}

// the speed levels scaled by how close the hull is to the waterline
static inline f32 waterlineFactor(cWaterVehicle* vehicle) {
    cNodeHierarchy* resource = vehicle->mpModel->mpResource;
    f32 height = resource->mMax.y - resource->mMin.y;
    f32 buoyancy = vehicle->getPhysicsController()->getParams()->buoyancy;
    f32 water = gWorld->mWaterLevel;
    f32 depth = height * (1.0f - buoyancy);
    f32 factor = vehicle->mPosition.y - (water - depth);
    double a = __fabs(factor);
    factor = (f32)a;
    factor = clampByOd(factor, 0.0f, 1.0f);
    return factor;
}

extern "C" f32 waterVehicleGetWakeSpeed(cWaterVehicle* vehicle) {
    f32 level = vehicle->getSpeedLevel();
    return level * (1.0f - waterlineFactor(vehicle));
}

extern "C" f32 waterVehicleGetWakeMotion(cWaterVehicle* vehicle) {
    f32 level = vehicle->getThrottleLevel();
    return level * (1.0f - waterlineFactor(vehicle));
}

int cWaterVehicle::getTargetClassMask() {
    return 4;
}

// the submerge effects fade with the submerged amount
extern "C" void waterVehicleUpdateSubmergeEffects(cWaterVehicle* vehicle) {
    for (u32 i = 0; i < 2 && vehicle->mSubmergeEffects[i]; i++) {
        vehicle->mSubmergeEffects[i]->setIntensity(reinterpret_cast<const void*>(1), 1.0f - vehicle->mSubmerged);
    }
}

void cWaterVehicle::clearSubmergeEffects() {
    mSubmergeEffects[0] = 0;
    mSubmergeEffects[1] = 0;
}

// the first two effects of the base's mSubmergeChannelFXSlots that are simple Tequila effects
extern "C" void waterVehicleFindSubmergeEffects(cWaterVehicle* vehicle) {
    u32 count = 0;
    for (u32 i = 0; i < 2 && count < 2; i++) {
        int slot = reinterpret_cast<const cWaterVehicleBase*>(i + reinterpret_cast<u32>(vehicle->mBase))
                       ->mSubmergeChannelFXSlots[0];
        if ((u32)slot < 20) {
            cTaggedEffectBase* base = vehicle->mBase->mTaggedEffectBase[slot];
            if (base && base->isKindOf(&cSimpleTequilaTaggedEffectBase::sClass)) {
                cTaggedEffect* effect = vehicle->mEffects.findSlot((u8)slot, 0);
                while (effect && count < 2) {
                    if (effect) {
                        vehicle->mSubmergeEffects[count] = static_cast<cSimpleTequilaTaggedEffect*>(effect);
                        count++;
                    }
                    effect = vehicle->mEffects.findSlot((u8)slot, effect);
                }
            }
        }
    }
    if (count < 2) {
        vehicle->mSubmergeEffects[count] = 0;
    }
}

// ---- static data and property tables ----
// the resource members' definition, as in cSurfaceVehicle
inline cTequilaEffectResource::cTequilaEffectResource(const char* typeName, const char* name,
                                                      void (*registerFn)(cPropertyDef*), int offset, int count,
                                                      int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define FLAG(name, value) cFlagValue(name, value)

// the flags type of mWaterVehicleFlags
static cFlagsDescriptor sWaterVehicleFlags("eWaterVehicleFlags",
    FLAG("cWaterVehicleBase::WVF_SUBMERSIBLE", 1) | FLAG("cWaterVehicleBase::WVF_INVIS_WHEN_SUBMEGED", 2)
    | FLAG("cWaterVehicleBase::WVF_ALT_PHYSICS_WHEN_SUBMERGED", 4) | FLAG("cWaterVehicleBase::WVF_DECLOAK_WHEN_FIRING", 8));

REFLECT_STATICS(cWaterVehicleBase, cSurfaceVehicleBase, cWaterVehicleBase::create,
                cTypeLink("cSurfaceVehicleBase") | cTypeLink("cWaterVehiclePhysicsBase") | cTypeLink("cWaterVehicleSoundBase")
                    | cTypeLink("cNodeHierarchy") | cTypeLink("cSimpleTequilaTaggedEffectBase")
                    | cTypeLink("cImpactTableTaggedEffectBase") | cTypeLink("cSeatBase") | cTypeLink("cSprite")
                    | cTypeLink("sWeaponBase"))

REFLECT_REGISTRAR(cWaterVehicleBaseRegistrar, sWaterVehicleBaseProperties)

inline cWaterVehicleBaseRegistrar::cWaterVehicleBaseRegistrar() {
    static cPropertyGroup sNormalControls(cFxString("NormalControls"), cFxStringBuf("Normal Scroll Region Controls"), &cWaterVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegion, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUp, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDown, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mRevConCameraAngleUp, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mRevConCameraAngleDown, 1, 4);
    static cPropertyGroupEnd sNormalControlsEnd;

    static cPropertyGroup sAdvancedControls(cFxString("AdvancedControls"), cFxStringBuf("Advanced Scroll Region Controls"), &cWaterVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cRevConScrollRegionBase", mRevConScrollRegionDownAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mRevConCameraAngleUpAdvanced, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mRevConCameraAngleDownAdvanced, 1, 4);
    static cPropertyGroupEnd sAdvancedControlsEnd;

    REFLECT_PROPERTY(cEnumPropertyDef, cWaterVehicleBase, "eBoolean", mDisableStrafeWhenNotLocked, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cWaterVehiclePhysicsBase", mPhysicsBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cWaterVehiclePhysicsBase", mPhysicsBaseNewEngine, 1, 4);

    static cPropertyGroup sPathfinding(cFxString("PATHFINDING"), cFxStringBuf("Pathfinding parameters"), &cWaterVehicleBase::sClass);
    REFLECT_PROPERTY(cEnumPropertyDef, cWaterVehicleBase, "ePathingWaterDepth", mPathFindingMinWaterDepth, 1, 4);
    REFLECT_PROPERTY(cEnumPropertyDef, cWaterVehicleBase, "ePathingWaterDepth", mPathFindingMaxWaterDepth, 1, 4);
    static cPropertyGroupEnd sPathfindingEnd;

    REFLECT_PROPERTY(cSUInt32PropertyDef, cWaterVehicleBase, "sUInt32", mWaterVehicleFlags, 1, 4);

    static cPropertyGroup sSubmarine(cFxString("SUBMARINE"), cFxStringBuf("Submarine parameters"), &cWaterVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cWaterVehiclePhysicsBase", mAltPhysicsBase, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cWaterVehiclePhysicsBase", mAltPhysicsBaseNewEngine, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mDiveDepth, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mDiveTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mOxygenTime, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehicleBase, "sFloat", mOxygenRechargeTime, 1, 4);
    REFLECT_PROPERTY(cSUInt16PropertyDef, cWaterVehicleBase, "sUInt16", mDrownDamagePerSecond, 1, 2);
    REFLECT_PROPERTY(cTequilaEffectResource, cWaterVehicleBase, "cTequilaEffect", mpOneShotSurfacingEffect, 1, 4);
    REFLECT_PROPERTY(cTequilaEffectResource, cWaterVehicleBase, "cTequilaEffect", mpOneShotDivingEffect, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cSoundBase", mpSurfacingSound, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cSoundBase", mpSurfacingAlarm, 1, 4);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cSoundBase", mpDivingSound, 1, 4);
    REFLECT_PROPERTY(cSInt8PropertyDef, cWaterVehicleBase, "sInt8", mSubmergeChannelFXSlots, 2, 1);
    static cPropertyGroupEnd sSubmarineEnd;

    static cPropertyGroup sSound(cFxString("Sound"), cFxStringBuf("Sound"), &cWaterVehicleBase::sClass);
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicleBase, "cWaterVehicleSoundBase", mpWaterVehicleSoundBase, 1, 4);
    static cPropertyGroupEnd sSoundEnd;
}

REFLECT_STATICS(cWaterVehicle, cSurfaceVehicle, cWaterVehicle::create,
                cTypeLink("cWaterVehicleBase") | cTypeLink("cTroop") | cTypeLink("cHorse"))

REFLECT_REGISTRAR(cWaterVehicleRegistrar, sWaterVehicleProperties)

inline cWaterVehicleRegistrar::cWaterVehicleRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cWaterVehicle, "cWaterVehicleBase", mBase, 1, 4);
}

// only builds its function-local name
void cWaterVehicleBase::onPropertyChanged(const cFxString& name, int index) {
    static cFxString sName("mSubmergeChannelFXSlots");
}

// the carrier's effects, then the submerge effects found again / faded
void cWaterVehicle::attachTaggedEffects(cObject* owner, cModelNode* node, cTaggedEffectBase** effects, int mode) {
    clearSubmergeEffects();
    cDestroyableMaterial::attachTaggedEffects(owner, node, effects, mode);
    waterVehicleFindSubmergeEffects(this);
}

void cWaterVehicle::clearTaggedEffects() {
    clearSubmergeEffects();
    cDestroyableMaterial::clearTaggedEffects();
}

void cWaterVehicle::updateTaggedEffects(cObject* object, int inView) {
    cDestroyableMaterial::updateTaggedEffects(object, inView);
    waterVehicleUpdateSubmergeEffects(this);
}

// 6 while the current order is the walk to a destination (cBeachOrder) in its state 3, else 5
int cWaterVehicle::getMovementState(int) {
    if (unitGetActions(this)->mpCurrent) {
        if (unitGetActions(this)->mpCurrent->getOrderType() == 0x2E && static_cast<cBeachOrder*>(unitGetActions(this)->mpCurrent)->mState == 3) {
            return 6;
        }
    }
    return 5;
}

// the type data's sound and physics bases
cWaterVehicleSoundBase* cWaterVehicleBase::getWaterVehicleSoundBase() {
    return mpWaterVehicleSoundBase;
}

// the submerged controller while submerged (when there is one)
cSurfaceVehiclePhysics* cWaterVehicle::getPhysicsController() {
    if (mSubmerged > 0.9f && mpDivePhysics) {
        return mpDivePhysics;
    }
    return mpPhysics;
}

cSurfaceVehicleBase* cWaterVehicle::getSurfaceVehicleBase() const {
    return mBase;
}

f32 cWaterVehicle::getDrownFraction() {
    return 1.0f - mAir;
}

f32 cWaterVehicle::getAirAlarmPulse() {
    return mAirAlarmPulse;
}

f32 cWaterVehicle::getAir() {
    return mAir;
}

bool cWaterVehicle::isOutOfAir() {
    return getAir() <= 0.0f;
}

cSurfaceVehiclePhysics* cWaterVehicle::getSurfacePhysics() {
    if (mSubmerged > 0.9f && mpDivePhysics) {
        return mpDivePhysics;
    }
    return mpPhysics;
}

// the movement controller
void* cWaterVehicle::getWaterMovementController() {
    return &mMovementController;
}

cSurfaceVehicleController* cWaterVehicle::getSurfaceController() {
    return &mMovementController;
}

cMovementController* cWaterVehicle::getMovementController() {
    return &mMovementController;
}

cUnitSensor* cWaterVehicle::getMoveController() {
    return reinterpret_cast<cUnitSensor*>(&mMovementController);
}

cUnitSensor* cWaterVehicle::getNavigationController() {
    return reinterpret_cast<cUnitSensor*>(&mMovementController);
}

cUnitCarrierBase* cWaterVehicle::getCarrierBase() {
    return mBase;
}

cUnitBase* cWaterVehicle::getInfo() {
    return mBase;
}

f32 cWaterVehicle::getExtraRadius() {
    return 15.0f;
}

f32 cWaterVehicle::getFollowDistance() {
    return 15.0f;
}

cSurfaceVehicleSoundBase* cWaterVehicleBase::getSoundBase() {
    return reinterpret_cast<cSurfaceVehicleSoundBase*>(mpWaterVehicleSoundBase);
}

cSurfaceVehiclePhysicsBase* cWaterVehicleBase::getPhysicsBase(int) {
    return mPhysicsBase;
}

// the two messages' dispatch
void cSubmarineDiveMessage::dispatch(cMsgQueue* queue) {
    msgQueueDispatch(queue, this, typeId());
}

void cDrowningMessage::send(void* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gDrowningMessageTypeIdGuard, gDrowningMessageTypeId));
}

// the type data has nothing to undo
cWaterVehicleBase::~cWaterVehicleBase() {
}

cWaterVehicle::~cWaterVehicle() {
}

