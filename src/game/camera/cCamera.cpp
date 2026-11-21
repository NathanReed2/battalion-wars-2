// cCameraBase (the camera settings) and cCamera (the camera object) with its helpers, and cGroundProbe's out-of-line
// constructor (groundProbeConstruct: its callers build their probe in a sGroundProbeSpace, cGroundProbe.h).
// Free functions of this file, declared in cCamera.h: cameraNearestDistance, cameraStartTransition, matrixRotateZ.
#include "game/cCameraBase.h"
#include "game/cCamera.h"
#include "game/ReflectClass.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cWaypoint.h"
#include "game/net/sProbe.h"
#include "game/cCharacter.h"
#include "game/cAirVehicle.h"
#include "game/cSurfaceVehicle.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/cMovingUnit.h"
#include "game/cGrowPoolLists.h"
#include "game/cCameraPoolEntry.h"
#include "game/fastSqrt.h"
#include "game/zoneProjection.h"
#include "game/sVector2Pod.h"
#include "game/sVector2.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/libc.h"
#include "game/msl_math_calls.h"      // atan2
#include "game/cProbeHit.h"          // gNoObject
#include "game/sSegment.h"
#include "game/cSceneRenderer.h"
#include "game/cCheatCodeReader.h"
#include "game/cViewer.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cAnimatedModel.h"
#include "game/cUnit.h"
#include "game/frame_time.h"       // gFrameTime
#include "game/cWorld.h"
#include "game/sCollideGroups.h"   // COL_ flags
#include "game/sWaterHit.h"
#include "game/cGroundProbe.h"
#include "game/cObjectIdRef.h"
#include "game/cSurfaceVehiclePhysics.h"      // sContactNode, sContactInfo
#include "game/cVehicleCollisionResponse.h"      // sBox
#include "game/cPhysicsObject.h"
#include "game/sSphere.h"
#include "game/sBounds.h"
#include "game/sCameraSubject.h"
#include "game/sCapsule.h"
#include "game/collision_tests.h"      // collisionBoxPlacedCapsule
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cObjectRef.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroup.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"
#include "game/cFlagValue.h"
#include "game/cEnumValue.h"
#include "game/cSceneryCluster.h"
#include "game/net/cPlayerInput.h"      // gPlayerViews
#include "game/scalar_ops.h"
#include "game/fxMath.h"
#include "game/cWeapon.h"
#include "game/cCutsceneSkip.h"
#include "game/collisionContact.h"
#include "game/cPlayerAim.h"
#include "game/cNodeHierarchy.h"
#include "game/cModelInstance.h"
#include "game/cCubicCurve.h"
#include "game/cViewControls.h"
#include "game/net/cGameLoop.h"
#include "game/cHUD.h"
#include "game/cWorldQuadtree.h"
#include "game/cWorldObject.h"
#include "game/cRenderParams.h"

// normalizeXyz (include/game/zoneProjection.h) through the engine's vector length, for onLevelLoaded
static inline void normalizeXyzNewton(sVector4& v) {
    divideXyz(v, vecLength(&v));
}

class cHUD;
class cWorld;
class cGame;

// other units' functions
extern "C" {
sCollisionShape* collisionShapeFromSphere(sVector4* sphere);
cObjectId* __ct__12cObjectIdRefFPCl(cObjectId* out, const s32* id);   // cObjectIdRef(const s32*)
class cMatrix4x4;
struct sDriver;
void playerStartRumble(sDriver* driver, int port, u8 amount, f32 duration);   // (as physics_calls.h)
int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);
// the rest of this file
f32 unitGetSpeed(cUnit* unit);
}
struct sSegmentSweep;
extern "C" {
bool worldSegmentSweepCheckShape(cCamera* owner, sVector4* sphere, sSegmentSweep* sweep);
}

extern f32 gGameTime;                // game time (seconds)
extern sVector4 gCameraFadeEye;          // the last marker sphere of a line-of-sight sweep
extern sVector4 gCameraFadeLookPoint;          // the end point of that sweep
f32 kCameraSlideThreshold = 0.501f;            // the camera's mCameraSlide threshold (cUnit reads it too)
f32 gCameraHeightMargin = 1.0f;              // subtracted from the height of a line of sight's ends
extern s32 gActiveCameraKind;               // the current camera base's mCameraKind
extern cCameraPoolList gCameraPoolList;

// ---- static data: the reflection types and both classes' descriptors and properties ----

#define CAMERA_FLAG(flag) cFlagValue(#flag, flag)
#define CAMERA_TYPE(type) cEnumValue(#type, type)

static cFlagsDescriptor sCameraFlags("eCameraFlag",
    CAMERA_FLAG(eCAMFLAG_INTERPOLATEFROMCHOPPERHEIGHTANDSPEED) | CAMERA_FLAG(eCAMFLAG_INTERPOLATEFOVFROMCHOPPERSPEED)
    | CAMERA_FLAG(eCAMFLAG_EXTERNALFOV) | CAMERA_FLAG(eCAMFLAG_DOLOOKOFFSETY) | CAMERA_FLAG(eCAMFLAG_ALWAYSFACEFORWARDS)
    | CAMERA_FLAG(eCAMFLAG_INTERPOLATELAG) | CAMERA_FLAG(eCAMFLAG_DOESSHAKE) | CAMERA_FLAG(eCAMFLAG_INTERPOLATEMOTIONBLUR));

static cEnumDescriptor sCameraType("eCameraType",
    CAMERA_TYPE(eCAMTYPE_STATIC) | CAMERA_TYPE(eCAMTYPE_CHASETARGET) | CAMERA_TYPE(eCAMTYPE_LOOKAT)
    | CAMERA_TYPE(eCAMTYPE_ISOMETRIC) | CAMERA_TYPE(eCAMTYPE_CIRCLECAM) | CAMERA_TYPE(eCAMTYPE_WAYPOINTCAM));

static cFlagsDescriptor sCamInstanceFlags("eCamInstanceFlag",
    CAMERA_FLAG(eCINST_FIRSTCAM) | CAMERA_FLAG(eCINST_CUTCAM) | CAMERA_FLAG(eCINST_SCREEN_1_CAM)
    | CAMERA_FLAG(eCINST_SCREEN_2_CAM) | CAMERA_FLAG(eCINST_PLAYER_CAM) | CAMERA_FLAG(eCINST_SCREEN_3_CAM)
    | CAMERA_FLAG(eCINST_SCREEN_4_CAM) | CAMERA_FLAG(eCINST_FORCELODBIAS));

// A group's description is a string buffer where a cFxString is expected (same layout)
#define DESCRIPTION(text) cFxStringBuf(text)

#define CAMERA_BASE_PROPERTY(DefClass, TypeName, Name, Member, Count, ElemSize)     static DefClass s_##Member(TypeName, Name, cCameraBase::registerProperty, offsetof(cCameraBase, Member), Count, ElemSize)

REFLECT_STATICS(cCameraBase, cBase, cCameraBase::create, cTypeLink(0))

REFLECT_REGISTRAR_DIRECT(cCameraBaseRegistrar, sCameraBaseRegistrar)

// cCameraBase's property definitions, called by its registrar's constructor (expanded in the __sinit)
inline void registerCameraBaseProperties() {
    static cPropertyGroup sLagData(cFxString("lag"), DESCRIPTION("Lag data"), &cCameraBase::sClass);
    CAMERA_BASE_PROPERTY(cSVector4PropertyDef, "sVector4", "lagFactor", mLagFactor, 1, 16);
    CAMERA_BASE_PROPERTY(cSVector4PropertyDef, "sVector4", "initialLagFactor", mInitialLagFactor, 1, 16);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "lagInterpolationTime", mLagInterpolationTime, 1, 4);
    static cPropertyGroupEnd sLagDataEnd;
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "motionBlurInterpTime", mMotionBlurInterpTime, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "targetTime", mTargetTime, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "decayFactor", mDecayFactor, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "expMagnifier", mExpMagnifier, 1, 4);
    static cPropertyGroup sAngularShake(cFxString("angular_shake"), DESCRIPTION("Angular Shake"), &cCameraBase::sClass);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "rotFreq", mRotFreq, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "maxShakeRot", mMaxShakeRot, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "minShakeRot", mMinShakeRot, 1, 4);
    static cPropertyGroupEnd sAngularShakeEnd;
    static cPropertyGroup sFieldOfView(cFxString("fov"), DESCRIPTION("Field of View"), &cCameraBase::sClass);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "fov", mFov, 1, 4);
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "fovAccel", mFovAccel, 1, 4);
    static cPropertyGroupEnd sFieldOfViewEnd;
    CAMERA_BASE_PROPERTY(cSFloatPropertyDef, "sFloat", "minHeightAboveGround", mMinHeightAboveGround, 1, 4);
    CAMERA_BASE_PROPERTY(cSUInt32PropertyDef, "sUInt32", "mCamFlags", mCamFlags, 1, 4);
    CAMERA_BASE_PROPERTY(cSUInt8PropertyDef, "sUInt8", "blurAmount", mBlurAmount, 1, 1);
}

inline cCameraBaseRegistrar::cCameraBaseRegistrar() {
    registerCameraBaseProperties();
}

#define CAMERA_PROPERTY(DefClass, TypeName, Member) REFLECT_PROPERTY(DefClass, cCamera, TypeName, Member, 1, 4)

REFLECT_STATICS(cCamera, cWorldObject, cCamera::create,
    cTypeLink("cCameraBase") | cTypeLink("cTroop") | cTypeLink("cHorse") | cTypeLink("cSurfaceVehicle")
    | cTypeLink("cAirVehicle"))

REFLECT_REGISTRAR_DIRECT(cCameraRegistrar, sCameraRegistrar)

// cCamera's property definitions, likewise
inline void registerCameraProperties() {
    CAMERA_PROPERTY(cObjectPropertyDef, "cCameraBase", mBase);
    CAMERA_PROPERTY(cSInt32PropertyDef, "sInt32", mInstanceFlags);
    CAMERA_PROPERTY(cEnumPropertyDef, "eCameraType", mCamType);
    CAMERA_PROPERTY(cObjectPropertyDef, "cEntity", mTarget);
    CAMERA_PROPERTY(cObjectPropertyDef, "cWaypoint", mCurrentWP);
    CAMERA_PROPERTY(cSInt32PropertyDef, "sInt32", mLodBias);
}

inline cCameraRegistrar::cCameraRegistrar() {
    registerCameraProperties();
}

cCamera* gCameraByScreen[4];               // the camera of each of the four screens
cObjectRef gCurrentCameraIds[2];             // the current camera's id per player (indexed by cCamera::mPlayer)
cCamera* gLocalCameras[2];
s32 gViewCameraId = gNoObject[0];        // the id of the current camera

// the player object a camera slot belongs to; both slots collapse to 0 in a network game
static inline cPlayerControllerView* playerSlot(const u32& i) {
    return gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
}

// the view of a local player (as cSceneRenderer's getView)
static inline cViewer* localView(u32 index) {
    return index < gNumLocalViews ? gLocalViews[index] : 0;
}

// ---- cCameraBase ----

void cCameraBase::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cCameraBase::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cCameraBase::create(const cObjectCreateArgs* args) {
    cCameraBase* object = new (gReflectedTag, getPool()) cCameraBase;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cCameraBase::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cCameraBase, cBase)

const cClassDescriptor* cCameraBase::getClass() const {
    return &sClass;
}

const cFxString* cCameraBase::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cCameraBase, cBase)

// ---- cCamera ----

void cCamera::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cCamera::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cCamera::create(const cObjectCreateArgs* args) {
    cCamera* object = new (gReflectedTag, getPool()) cCamera;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cCamera::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cWorldObject::isKindOf(descriptor);
}

REFLECT_RESOLVE(cCamera, cWorldObject)

const cClassDescriptor* cCamera::getClass() const {
    return &sClass;
}

const cFxString* cCamera::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cCamera, cWorldObject)

extern "C" void vectorCalcHeadingAndPitch(const sVector4* direction, f32* heading, f32* pitch) {
    f32 z = direction->z;
    f32 x = direction->x;
    *heading = (f32)atan2(x, z);
    sVector2Pod flat;
    flat.x = direction->x;
    flat.y = direction->z;
    f32 squared = flat.x * flat.x + flat.y * flat.y;
    flat.x = squareRoot(squared);
    flat.y = direction->y;
    *pitch = -(f32)atan2(flat.y, flat.x);
}

cCameraBase::cCameraBase() {
    mLagFactor = gOrigin;
    mInitialLagFactor = gOrigin;
    mLagInterpolationTime = 3.0f;
    mMotionBlurInterpTime = 3.0f;
    mTargetTime = 5.0f;
    mRotFreq = 0.0f;
    mDecayFactor = 2.0f;
    mExpMagnifier = 1.0f;
    mMaxShakeRot = 0.25f;
    mMinShakeRot = 0.001f;
    mFov = 0.7853982f;
    mFovAccel = 0.1f;
    mMinHeightAboveGround = 4.5f;
    mCamFlags = 0;
    mBlurAmount = 0;
    mCameraKind = 0;
    mBlurMode = false;
    memset(mLimitsA, 0, sizeof(mLimitsA));
    memset(mLimitsB, 0, sizeof(mLimitsB));
}

int cCameraBase::getPool() {
    return 0;
}

void cCameraBase::endCreate() {
}

// the limit sets are in degrees (the fourth float of each row of the first is scaled to radians)
void cCameraBase::onLevelLoaded() {
    static sVector4 sLimitsA[4] = {
        sVector4(0.0f, 20.0f, -75.0f, 0.0f),
        sVector4(0.0f, 12.0f, -58.0f, 0.0f),
        sVector4(0.0f, 50.0f, -100.0f, 0.0f),
        sVector4(-15.0f, 15.0f, -40.0f, 0.0f),
    };
    static sVector4 sLimitsB[4] = {
        sVector4(0.0f, 0.0f, 167.0f, 0.0f),
        sVector4(0.0f, 24.0f, 167.0f, 0.0f),
        sVector4(0.0f, 25.0f, 50.0f, 0.0f),
        sVector4(0.0f, 5.0f, 167.0f, 0.0f),
    };
    mFov = clampInPlace(mFov, 0.017453292f, 2.0943952f);
    for (int i = 0; i < 4; i++) {
        psCopyVec4(&mLimitsA[i], &sLimitsA[i]);
        psCopyVec4(&mLimitsB[i], &sLimitsB[i]);
        mLimitsA[i].w = 0.017453292f * mLimitsA[i].w;
    }
}

// the id no object has
static inline s32 noObjectId() { return gNoObject[0]; }

// the lag factor is stored twice; the axis is normalised through vecLength
void cCamera::onLevelLoaded() {
    mStepState = 0;
    psCopyVec4(&mFocusOffset, &gOrigin);
    mPreviousPlacement = gIdentityMatrix;
    f32 lagLo, lagHi;
    psLoadVec4Pairs(&mBase->mLagFactor, lagLo, lagHi);
    psStoreVec4Pairs(&mLagFactor, lagLo, lagHi);
    psCopyVec4(&mInitialLagFactor, &mBase->mInitialLagFactor);
    mLagInterpolationTime = mBase->mLagInterpolationTime;
    psStoreVec4Pairs(&mCurrentLagFactor, lagLo, lagHi);
    psCopyVec4(&mShakeAngles, &gOrigin);
    psCopyVec4(&mShakeRates, &gOrigin);
    psCopyVec4(&mTargetPosition, &mBase->mLimitsB[0]);
    psCopyVec4(&mVelocity, &gOrigin);
    mpView = 0;
    mLagTimeLeft = 0.0f;
    mShakeAmount = 0.0f;
    mElapsedTime = 0.0f;
    mFov = mBase->mFov;
    mFovAccel = mBase->mFovAccel;
    mCurrentSpeed = 0.0f;
    mSpeedBoost = 0.0f;
    mTransitionStartPitch = 0.0f;
    mTransitionStartYaw = 0.0f;
    psCopyVec4(&mTransitionStartPosition, &gOrigin);
    mTransitionDuration = 0.5f;
    mTransitionTime = 0.0f;
    mTransitionDistance = 0.0f;
    mTransitionFlags = 4;
    mTravelYaw = 0.0f;
    mTravelTransition = 0.0f;
    mEaseInTime = 0.0f;
    mEaseOutTime = 0.0f;
    mTransitionLift = 0.0f;
    mSpeed = 0.0f;
    mMinLagFraction = 1.0f;
    mTurnRate = 1.0f;
    mCameraSlide = 0.0f;
    mFlags &= ~3;
    if (mCamType == 5 && mCurrentWP) {
        mFollowerA.start(mCurrentWP);
    }
    if (mTarget) {
        mTargetPosition.x = mTarget->getBody()->mTransform[3][0];
        mTargetPosition.y = mTarget->getBody()->mTransform[3][1];
        mTargetPosition.z = mTarget->getBody()->mTransform[3][2];
        mTargetPosition.w = 1.0f;
        if (mTarget->isKindOf(&cWaypoint::sClass)) {
            mFollowerB.start(reinterpret_cast<cWaypoint*>(mTarget->getBody()));
        }
    }
    sVector4 axis = psSub3(mBase->mLimitsB[0], mBase->mLimitsA[0]);
    if (axis.x || axis.y || axis.z) {
        normalizeXyzNewton(axis);
    }
    u32 screenBits = mInstanceFlags & 0x6C;
    if (!(mInstanceFlags & 2)) {
        switch (screenBits) {
        case 0:
        case 4:
            gCameraByScreen[0] = this;
            break;
        case 8:
            gCameraByScreen[1] = this;
            break;
        case 0x20:
            gCameraByScreen[2] = this;
            break;
        case 0x40:
            gCameraByScreen[3] = this;
            break;
        }
    }
    if (gGame.mIsNetworkGame) {
        mPlayer = 0;
    } else if (mInstanceFlags & 8) {
        mPlayer = 1;
    } else {
        mPlayer = 0;
    }
    if (mInstanceFlags & 2) {
        mFlags |= 4;
        mpPlayer = 0;
        mPlayerId = -1;
    } else if (mInstanceFlags & 0x10) {
        switch (screenBits) {
        case 0:
        case 4:
            mPlayerId = 0;
            break;
        case 8:
            mPlayerId = 1;
            break;
        case 0x20:
            mPlayerId = 2;
            break;
        case 0x40:
            mPlayerId = 3;
            break;
        }
        if (mTarget && mTarget->isKindOf(&cUnit::sClass)) {
            if (gGame.mIsNetworkGame) {
                armySetPlayerId(mPlayerId, static_cast<cUnit*>(mTarget)->mOwnerArmy);
                if (mPlayerId == gGame.mpSession->getLocalPlayer()) {
                    gPlayerControllers->mpPlayer[0]->mpCamera = this;
                    mpPlayer = gPlayerControllers->mpPlayer[0];
                    cObjectId id;
                    id.mValue = mTarget->mId;
                    cUnit* unit = unitGivePlayerControl(0, &id);
                    if (unit != mTarget) {
                        cameraSetTarget(this, unit, 0, 1);
                    }
                }
            } else {
                cPlayerControllerView* player = playerSlot(mPlayerId);
                mpPlayer = player;
                player->mpCamera = this;
                cObjectId id;
                id.mValue = mTarget->mId;
                cUnit* unit = unitGivePlayerControl(mPlayerId, &id);
                if (unit != mTarget) {
                    cameraSetTarget(this, unit, 0, 1);
                }
            }
        }
    }
    bool local = false;
    if (gGame.mIsNetworkGame) {
        if ((s32)(mInstanceFlags & 0x11) == 1 || ((mInstanceFlags & 0x10) && (s32)gCurrentCameraIds[0].mValue == noObjectId()
                                                  && mPlayerId == gGame.mpSession->getLocalPlayer())) {
            local = true;
        }
    } else {
        if ((s32)(mInstanceFlags & 0x11) == 1 || ((mInstanceFlags & 0x10) && (s32)gCurrentCameraIds[mPlayer].mValue == noObjectId())) {
            local = true;
        }
    }
    if (local) {
        cameraMakeCurrent(this);
        if (mInstanceFlags & 2) {
            clearChangedFlags();
        }
        updateView();
    }
}

// the unit's lag data goes to mLagFactor, mInitialLagFactor, mLagInterpolationTime and mCurrentLagFactor; mBase's when it has none
void cCamera::takeLagFrom(cWorldObject* unit) {
    if (unit) {
        if (unit->isKindOf(&cCharacter::sClass)) {
            cCharacter* character = static_cast<cCharacter*>(unit);
            const sVector4* lag = &character->getTypeData()->mLagFactor;
            psCopyVec4Twice(&mLagFactor, &mCurrentLagFactor, lag);
            psCopyVec4(&mInitialLagFactor, &character->getTypeData()->mInitialLagFactor);
            mLagInterpolationTime = character->getTypeData()->mLagInterpolationTime;
        } else if (unit->isKindOf(&cAirVehicle::sClass)) {
            sUnitTypeData* type = reinterpret_cast<sUnitTypeData*>(reinterpret_cast<cAirVehicle*>(unit)->mBase);
            psCopyVec4Twice(&mLagFactor, &mCurrentLagFactor, &type->mLagFactor);
            psCopyVec4(&mInitialLagFactor, &type->mInitialLagFactor);
            mLagInterpolationTime = type->mLagInterpolationTime;
        } else if (unit->isKindOf(&cSurfaceVehicle::sClass)) {
            cSurfaceVehicle* vehicle = static_cast<cSurfaceVehicle*>(unit);
            const sVector4Copy* lag = &vehicle->getSurfaceVehicleBase()->lagFactor;
            psCopyVec4Twice(&mLagFactor, &mCurrentLagFactor, lag);
            psCopyVec4(&mInitialLagFactor, &vehicle->getSurfaceVehicleBase()->initialLagFactor);
            mLagInterpolationTime = vehicle->getSurfaceVehicleBase()->lagInterpolationTime;
        } else if (mBase) {
            psCopyVec4Twice(&mLagFactor, &mCurrentLagFactor, &mBase->mLagFactor);
            psCopyVec4(&mInitialLagFactor, &mBase->mInitialLagFactor);
            mLagInterpolationTime = mBase->mLagInterpolationTime;
        }
    }
}

// the ring of 128 nodes, each at the origin
inline void sCameraTrail::reset() {
    mpFirst = &mNodes[0];
    mpLast = &mNodes[0];
    mTailSegmentLeft = 1.0f;
    for (u32 i = 0; i < 128; i++) {
        psCopyVec4(&mNodes[i].mPosition, &gOrigin);
        mNodes[i].mpNext = &mNodes[i + 1];
        mNodes[i].mpPrev = &mNodes[i - 1];
    }
    mNodes[0].mpPrev = &mNodes[127];
    mNodes[127].mpNext = &mNodes[0];
}

// The camera's trail at start: the ends, the two constants, then the ring.
static inline void cameraTrailStart(cCamera* camera) {
    sCameraTrail* trail = &camera->mTrail;
    trail->mpFirst = &trail->mNodes[0];
    trail->mpLast = &trail->mNodes[0];
    trail->mTailSegmentLeft = 1.0f;
    trail->mLagFraction = 0.3f;
    camera->mMaximumCameraSpeed = 2.5f;
    for (u32 i = 0; i < 128; i++) {
        psCopyVec4HiFirst(&trail->mNodes[i].mPosition, &gOrigin);
        trail->mNodes[i].mpNext = &trail->mNodes[i + 1];
        trail->mNodes[i].mpPrev = &trail->mNodes[i - 1];
    }
    trail->mNodes[0].mpPrev = &trail->mNodes[127];
    trail->mNodes[127].mpNext = &trail->mNodes[0];
}

// the first follower through a reference
cCamera::cCamera() {
    mBase = 0;
    mpView = 0;
    mPlayer = 0;
    mCamType = 0;
    mTarget = 0;
    mFocusOffset = gOrigin;
    cWaypointFollower& followerA = mFollowerA;
    followerA.mState = 0;
    followerA.reset();
    mFollowerB.mState = 0;
    mFollowerB.reset();
    mCurrentLagFactor = gOrigin;
    mTargetPosition = gOrigin;
    mVelocity = gOrigin;
    mShakeAngles = gOrigin;
    mShakeRates = gOrigin;
    mShakeAmount = 0.0f;
    mLagTimeLeft = 0.0f;
    mElapsedTime = 0.0f;
    mFov = 0.7853982f;
    mFovAccel = 0.17453292f;
    mCurrentWP = 0;
    mFlags = 0;
    mFovScale = 1.0f;
    mFollowFractionLow = 1.0f;
    mFollowFractionHigh = 1.0f;
    mFollowFractionMid = 1.0f;
    mTimeSinceFallback = 0.0f;
    mbAltChase = 0;
    mAltChaseBlend = 0.0f;
    mAltChaseTime = 0.0f;
    cameraTrailStart(this);
    mInstanceFlags = 0;
    mLodBias = -2;
    mpPlayer = 0;
    mLagFactor = gOrigin;
    mInitialLagFactor = gOrigin;
    mLagInterpolationTime = 3.0f;
    mClampHeight = 0.0f;
    mClampBlend = 0.0f;
    mClampFound = 0;
    mObstructionPull = 0.0f;
    mObstructionPullRate = 0.01f;
    mbHasLastFrame = 0;
    memset(gLocalCameras, 0, sizeof(gLocalCameras));
    memset(gCameraByScreen, 0, sizeof(gCameraByScreen));
    cCameraPoolList* list = &gCameraPoolList;
    new (list->alloc(0xC)) cCameraPoolEntry(this);
}

cCamera::~cCamera() {
    if (gViewCameraId == mId) {
        cameraDetachView(this);
    }
}

int cCamera::getPool() {
    return 0;
}

void cCamera::endCreate() {
}

extern "C" bool cameraSetTypeIfAllowed(cCamera* camera, int mode) {
    const u8 allowed[9][9] = {
        {1, 0, 1, 0, 0, 1, 1, 0, 0},
        {0, 1, 0, 0, 0, 0, 1, 1, 0},
        {1, 0, 1, 0, 0, 1, 1, 0, 0},
        {0, 0, 0, 1, 0, 0, 1, 0, 0},
        {0, 1, 0, 0, 1, 0, 1, 1, 0},
        {1, 0, 1, 0, 0, 1, 1, 0, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 0},
        {0, 1, 0, 0, 0, 0, 1, 1, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0},
    };
    if (allowed[mode][camera->mCamType]) {
        camera->mCamType = mode;
        return true;
    }
    return false;
}

void cCamera::aimAt(sVector4* point) {
    sVector4 direction = psSub3(*point, mPosition);
    matrixBuildRightUpForward(&mRight, &direction);
}

void cCamera::aimAlong(const sVector4* direction) {
    matrixBuildRightUpForward(&mRight, direction);
}

bool cCamera::updateView() {
    bool done = false;
    if (mpView) {
        mpView->mFov = mFov;
        done = true;
        sVector4* row = mPlacement;
        sVector4* position = row + 3;
        psCopyMtx44Row3(row, &mRight);
        psCopyVec4(&mpView->mPlacement[0], row);
        row++;
        psCopyVec4(&mpView->mPlacement[1], row);
        row++;
        psCopyVec4(&mpView->mPlacement[2], row);
        psCutPad(position);
        psCopyVec4(&mpView->mPlacement[3], position);
    }
    return done;
}

// clampByOd with each limit written into x in place
static inline f32 clampByOdIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

// the settings' explosion magnifier
static inline f32 expMagnifierOf(const cCamera* camera) {
    f32 magnifier = camera->mBase->mExpMagnifier;
    return magnifier;
}

extern "C" void cameraShakeFromSource(cCamera* camera, const sCameraShakeSource* source) {
    if (camera->mBase->mCamFlags & 0x800) {
        sVector4 offset;
        cPlayerControllerView* player = camera->mpPlayer;
        if (player && !(camera->mCameraSlide > kCameraSlideThreshold) && player->mpLocalUnit) {
            sVector4 delta = psSub3(source->mPosition, reinterpret_cast<cWorldObject*>(player->mpLocalUnit)->mPosition);
            psCopyVec4(&offset, &delta);
        } else {
            sVector4 delta = psSub3(source->mPosition, camera->mPosition);
            psCopyVec4(&offset, &delta);
        }
        f32 magnifier = expMagnifierOf(camera);
        f32 distanceSq = psLengthSq3(&offset);
        f32 outer = source->mOuterRadius * magnifier;
        if (distanceSq < outer * outer) {
            f32 inner = source->mInnerRadius * magnifier;
            f32 falloff = (psSqrtNewton(distanceSq) - inner) / (outer - inner);
            f32 strength = source->mStrength * (1.0f - falloff);
            f32 intensity = clampByOd(strength, 0.0f, 1.0f);
            if (intensity > 0.0f) {
                cameraAddShake(camera, intensity);
            }
        }
    }
}

// adds to the shake (intensity -1..1 scaled by the base's mMaxShakeRot) and gives the three axes new random speeds
extern "C" void cameraAddShake(cCamera* camera, f32 intensity) {
    if (camera->mBase->mCamFlags & 0x800) {
        intensity = clampByOd(intensity, -1.0f, 1.0f);
        camera->mShakeAmount += intensity * camera->mBase->mMaxShakeRot;
        f32 frequency = camera->mBase->mRotFreq;
        camera->mShakeRates.x = 0.5f * frequency + randomFloatBelow(frequency);
        camera->mShakeRates.y = 0.5f * frequency + randomFloatBelow(frequency);
        camera->mShakeRates.z = 0.5f * frequency + randomFloatBelow(frequency);
        camera->mBase->mBlurAmount = 80;
    }
}

// turns the view by the shake, decays it, and sets the motion blur and the controller rumble from it
extern "C" void cameraUpdateShake(cCamera* camera) {
    sMatrix rotation;
    matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&rotation), reinterpret_cast<const cMatrix4x4*>(viewGetPlacement(camera->mpView)));
    cCameraBase* base = cameraGetBase(camera);
    if (camera->mShakeAmount != 0.0f) {
        f32 frame = gameGetFrameTime();
        camera->mShakeAngles.x += camera->mShakeRates.x * frame;
        camera->mShakeAngles.y += camera->mShakeRates.y * frame;
        camera->mShakeAngles.z += camera->mShakeRates.z * frame;
        if (camera->mShakeAngles.x >= 6.2831855f) {
            camera->mShakeAngles.x -= 6.2831855f;
        }
        if (camera->mShakeAngles.y >= 6.2831855f) {
            camera->mShakeAngles.y -= 6.2831855f;
        }
        if (camera->mShakeAngles.z >= 6.2831855f) {
            camera->mShakeAngles.z -= 6.2831855f;
        }
        { f32 s = mathSinFloat(camera->mShakeAngles.x); matrixRotateX(&rotation, s * camera->mShakeAmount); }
        { f32 s = mathSinFloat(camera->mShakeAngles.y); matrixRotateY(&rotation, s * camera->mShakeAmount); }
        { f32 s = mathSinFloat(camera->mShakeAngles.z); matrixRotateZ(&rotation, s * camera->mShakeAmount); }
        viewSetPlacement(camera->mpView, &rotation);
        camera->mShakeAmount -= camera->mShakeAmount * cameraGetBase(camera)->mDecayFactor * gameGetFrameTime();
        base->mBlurAmount -= (u8)((f32)base->mBlurAmount * cameraGetBase(camera)->mDecayFactor * gameGetFrameTime());
        sVector4 byFrame = vec4ScaleInto(vec4ScaleInto(vec4Scale(camera->mShakeRates, 0.25f), cameraGetBase(camera)->mDecayFactor), gameGetFrameTime());
        vec3AddInPlace(&camera->mShakeRates, &byFrame);
        if ((camera->mShakeAmount < 0.0f && camera->mShakeAmount > -cameraGetBase(camera)->mMinShakeRot) ||
            (camera->mShakeAmount >= 0.0f && camera->mShakeAmount < cameraGetBase(camera)->mMinShakeRot)) {
            camera->mShakeAmount = 0.0f;
            base->mBlurAmount = 0;
        } else {
            f32 amount = floatAbs(camera->mShakeAmount);
            f32 range = cameraGetBase(camera)->mMaxShakeRot - (cameraGetBase(camera)->mMinShakeRot);
            f32 fraction = mathClamp((amount - cameraGetBase(camera)->mMinShakeRot) / range, 0.0f, 1.0f);
            u8 strength = mathFloatToU8(255.0f * fraction);
            if (camera->mpPlayer) {
                playerStartRumble(reinterpret_cast<sDriver*>(camera->mpPlayer), strength, strength, 0.0f);
            }
        }
    } else {
        base->mBlurAmount = 0;
    }
    base->mBlurMode = false;
    if (camera->mpPlayer) {
        cUnit* unit = playerGetLocalUnit(camera->mpPlayer);
        if (camera->mTransitionTime < camera->mTransitionDuration) {
            f32 speed = camera->mSpeed;
            if (unit && unitGetSpeed(unit) > camera->mSpeed) {
                speed = unitGetSpeed(unit);
            }
            speed /= 40.0f;
            mathMin(speed, 1.0f);              // result unused
            f32 blur = 0.0f;
            if (speed > 0.5f) {
                blur = 128.0f * (0.4f * (speed - 0.5f)) / 0.5f;
            }
            blur = mathMin(blur, 48.0f);
            if ((f32)base->mBlurAmount < blur) {
                base->mBlurAmount = (u8)blur;
                base->mBlurMode = false;
            }
        } else if (unit && unitGetBlurSpeed(unit) < 1.0f) {
            f32 speed = unitGetSpeed(unit);
            f32 fraction = speed / unit->getForwardSpeed();
            mathMin(fraction, 1.0f);           // result unused
            f32 blur = 0.0f;
            if (fraction > unitGetBlurSpeed(unit)) {
                blur = 128.0f * (unitGetBlurAmount(unit) * (fraction - unitGetBlurSpeed(unit))) / (1.0f - unitGetBlurSpeed(unit));
            }
            mathMin(blur, 128.0f);       // result unused
            if ((f32)base->mBlurAmount < blur) {
                base->mBlurAmount = (u8)blur;
                base->mBlurMode = true;
            }
        }
    }
    if (!camera->mpPlayer) {
        if (!gameIsFrontEnd(&gGame)) {
            controlsStopRumble(playerViewsGetFirst(), 0);
        }
    }
}

// the camera's player, read where it is used
static inline u32 playerOf(const cCamera* camera) {
    return camera->mPlayer;
}

// lets go of the player's view when the camera holds it (1), else 0
extern "C" bool cameraDetachView(cCamera* camera) {
    bool detached = true;
    cViewer* view = localView(camera->mPlayer);
    if (reinterpret_cast<cViewer*>(camera->mpView) == view) {
        gLocalCameras[playerOf(camera)] = 0;
        gCurrentCameraIds[playerOf(camera)].mValue = gNoObject[0];
        camera->mpView = 0;
        camera->mFlags &= ~1;
    } else {
        detached = false;
    }
    return detached;
}

// makes the camera the player's current one, with the player's view
extern "C" bool cameraMakeCurrent(cCamera* camera) {
    bool ok = true;
    u32 current = gCurrentCameraIds[camera->mPlayer].mValue;
    if ((s32)current != camera->mId) {
        if (gLocalCameras[camera->mPlayer]) {
            if (!cameraDetachView(gLocalCameras[camera->mPlayer])) {
                ok = false;
            }
        }
        gActiveCameraKind = (s8)camera->mBase->mCameraKind;
        gLocalCameras[camera->mPlayer] = camera;
        gCurrentCameraIds[camera->mPlayer].mValue = camera->mId;
        camera->mFlags |= 1;
        cViewer* view = localView(camera->mPlayer);
        camera->mpView = reinterpret_cast<sCameraView*>(view);
        f32 fov = camera->mBase->mFov;
        camera->mFov = fov;
        camera->mFovAccel = camera->mBase->mFovAccel;
        if (view) {
            camera->mpView->mFov = fov;
        }
        if (camera->mInstanceFlags & 2) {
            cHUD* hud = hudGetByPlayerIndex(camera->mPlayer);
            if (hud) {
                hudSetComponentsRenderEnabled(hud, 0, 2);
            }
        } else if (camera->mInstanceFlags & 0x10) {
            cHUD* hud = hudGetByPlayerIndex(camera->mPlayer);
            if (hud) {
                hudSetComponentsRenderEnabled(hud, 1, -1);
            }
        }
    }
    return ok;
}

// restarts the lag blend and takes the other camera's placement and target
extern "C" void cameraCopyPlacementFrom(cCamera* __restrict camera, cCamera* other) {
    if (camera->mBase->mCamFlags & 0x400) {
        camera->mLagTimeLeft = camera->mLagInterpolationTime;
        psCopyVec4(&camera->mCurrentLagFactor, &camera->mInitialLagFactor);
    } else {
        camera->mLagTimeLeft = 0.0f;
        psCopyVec4(&camera->mCurrentLagFactor, &camera->mLagFactor);
    }
    psCopyMtx44(&camera->mRight, &other->mRight);
    psCopyVec4(&camera->mVelocity, &other->mVelocity);
    psCopyVec4(&camera->mTargetPosition, &other->mTargetPosition);
}

// the query block worldSegmentIsClear hands the world's callbacks
struct sSegmentSweep {
  cCamera* mpOwner;
  u8 pad_04[4];
  sVector4 mSphere;               // the centre of the segment; w is half its length
  sVector4 mFrom;
  sVector4 mTo;
  u8 pad_38[4];
  u8 mHit;
  u8 mFlag;
  u8 pad_3E[2];
  sVector4 mDirection;            // to -
  f32 mLength;
  s32 mIgnoreId;
};

// what the callbacks receive for each shape: the part of an animated model the world holds (as cWorldObject's sWorldEntry)
struct sShapeEntry {
  u8 pad_00[0x20];
  cWorldObject* mpOwner;
  u32 mSolid;                     // tested as non-zero
};

// the world query callback of cameraFindClampHeight: lowers the clamp height under a destroyable object above the target
extern "C" bool cameraClampHeightQueryCallback(sVector4* sphere, void* user) {
    sShapeEntry* entry = reinterpret_cast<sShapeEntry*>(sphere);
    cCamera* camera = static_cast<cCamera*>(user);
    cWorldObject* owner = entry->mpOwner;
    if (!entry->mSolid || owner == camera->mTarget) {
        return true;
    }
    if (owner->isKindOf(&cDestroyableObject::sClass)) {
        cDestroyableObject* object = static_cast<cDestroyableObject*>(owner);
        if (object->mpChainHead) {
            f32 top = object->mBounds.mMin.y + object->mpChainHead->mPosition.y;
            if (top - camera->mTarget->mPosition.y > 5.0f) {
                camera->mClampFound = 1;
                if (top < camera->mClampHeight) {
                    camera->mClampHeight = top - 5.0f;
                }
            }
        } else {
            f32 top = object->mPosition.y + object->mpShape->mCameraClampHeight;
            if (top - camera->mTarget->mPosition.y > 1.5f) {
                camera->mClampFound = 1;
                if (top < camera->mClampHeight) {
                    camera->mClampHeight = top - 1.5f;
                }
            }
        }
    }
    return true;
}

// looks for destroyable objects over the camera's target (their camera clamp heights)
extern "C" void cameraFindClampHeight(cCamera* camera) {
    camera->mClampFound = 0;
    camera->mClampHeight = 3.402823466e+38f;
    if (camera->mTarget) {
        if (camera->mTarget->getModel()) {
            worldQuerySphere(gWorld, reinterpret_cast<sVector4*>(camera->mTarget->getModel()->mWorldEntry), 0x40000, cameraClampHeightQueryCallback, camera, 2);
        }
    }
}

// the camera's update each frame (slot 67); 0 when the camera is not one of the players' current ones
int cCamera::onUpdate() {
    psCopyMtx44(&mPreviousPlacement, &mRight);
    if (cObject::mFlags & 0x80000) {
        if (mId != (s32)gCurrentCameraIds[0].mValue && mId != (s32)gCurrentCameraIds[1].mValue) {
            return 0;
        }
    }
    cameraFindClampHeight(this);
    if (mClampFound) {
        if (mClampBlend < 1.0f) {
            mClampBlend += 0.1f;
        }
    } else if (mClampBlend > 0.0f) {
        mClampBlend -= 0.1f;
    }
    mClampBlend = clampByOdIf(mClampBlend, 0.0f, 1.0f);
    if (!mpView) {
        return 1;
    }
    if (mInstanceFlags & 0x82) {
        mpView->mLodBias = (f32)mLodBias;
    } else {
        mpView->mLodBias = 0.0f;
    }
    if (gameIsPaused() || !cCheatCodeReaderBase::sInstance->isGameRunning()) {
        if (mCamType != 6 || !cCheatCodeReaderBase::sInstance->isFreeCameraActive()) {
            return 1;
        }
    }
    switch (mCamType) {
    case 1:
        cameraUpdateChaseTarget(this);
        break;
    case 2:
        cameraUpdateLookAt(this);
        break;
    case 3:
        cameraUpdateIsometric(this);
        break;
    case 4:
        cameraUpdateCircle(this);
        break;
    case 5:
        cameraUpdateWaypoint(this);
        break;
    case 6:
        if (cCheatCodeReaderBase::sInstance->isFreeCameraActive()) {
            cameraUpdateFree(this, 1);
        }
        break;
    case 7:
        cameraUpdateTargetRelative(this);
        break;
    case 8:
        cameraUpdateType8(this);
        break;
    }
    if (mpView) {
        for (int i = 0; i < 4; i++) {
            psCopyVec4(&mpView->mPlacement[i], &mPlacement[i]);
        }
        cameraUpdateShake(this);
        if (!(mBase->mCamFlags & 0xC)) {
            mFov = mBase->mFov;
            mFovAccel = mBase->mFovAccel;
        }
        if (mCamType == 1 || mCamType == 7) {
            cameraComputeFov(this, &mFov);
        }
        cameraSelectFovAndAccel(this, &mFov, &mFovAccel);
        cameraStepViewFov(this, mFov);
        if (mBase->mCamFlags & 0x400) {
            cameraBlendLagFactor(this);
        }
        cameraUpdateScreenEffect(this);
        cameraLimitViewDistanceToWorld(this);
    }
    if (mpPlayer) {
        if (mTransitionTime >= mTransitionDuration) {
            mpPlayer->mItemDisabled[0x40] = 0;
            mpPlayer->mbTransitionLockA = 0;
            mpPlayer->mbTransitionLockB = 0;
            mpPlayer->mItemDisabled[0x1A] = 0;
        } else {
            mpPlayer->mItemDisabled[0x40] = 1;
            mpPlayer->mbTransitionLockA = 1;
            mpPlayer->mbTransitionLockB = 1;
            mpPlayer->mItemDisabled[0x1A] = 1;
        }
    }
    return 1;
}

// the field of view (the zoom one while the player zooms, else the base's) and its acceleration for the frame; nothing for instance flag 2
extern "C" void cameraSelectFovAndAccel(cCamera* camera, f32* fov, f32* accel) {
    if (camera->mInstanceFlags & 2) {
        return;
    }
    cPlayerControllerView* player = camera->mpPlayer;
    if (player && player->mActive && player->mAimTimerTarget) {
        *fov = 0.9599311f;      // 55 degrees
        *accel = 0.43633232f;
        return;
    }
    *fov = camera->mBase->mFov;
    *accel = 0.43633232f;
}
// whether a squared length is above the smallest one worth normalising
bool cameraLengthWorthNormalising(f32 lengthSq) {
    return lengthSq > 1e-7f;
}

// moves mCurrentLagFactor from mInitialLagFactor towards mLagFactor while mLagTimeLeft runs down (xyz the blend, w the lag part's: mLagFactor.w * (1 - fraction))
extern "C" void cameraBlendLagFactor(cCamera* camera) {
    f32 left = camera->mLagTimeLeft;
    if (left > 0.0f) {
        f32 fraction = left / camera->mLagInterpolationTime;
        sVector4 lag = psScale4(camera->mLagFactor, 1.0f - fraction);
        sVector4 initial = psScale4(camera->mInitialLagFactor, fraction);
        psCopyVec4(&camera->mCurrentLagFactor, &lag);
        psAddVec3(&camera->mCurrentLagFactor, &camera->mCurrentLagFactor, &initial);
        camera->mLagTimeLeft = left - gFrameTime;
    }
}

// the cheat reader's screen effect (0 none, 2 the second mode)
static inline int cheatScreenEffectOf(cCheatCodeReader* reader) { return reader->mField40; }

// gives the screen effect the cheat reader's value, else the camera's motion blur
extern "C" void cameraUpdateScreenEffect(cCamera* camera) {
    cCheatCodeReader* reader = cCheatCodeReader::sInstance;
    int cheatMode = cheatScreenEffectOf(reader);
    if (cheatMode) {
        u8 strength = reader->mField44;
        gSceneRenderer.setScreenEffect(strength, cheatMode == 2);
    } else {
        cCameraBase* base = camera->mBase;
        bool mode = base->mBlurMode;
        f32 blur = clampByOdIf((f32)base->mBlurAmount, 0.0f, 120.0f);
        f32 strength = blur / (1.0f + camera->mSpeedBoost);
        mode = camera->mSpeedBoost > 0.5f ? false : mode;
        u8 level = strength;
        gSceneRenderer.setScreenEffect(level, mode);
    }
}

// the world query callback of worldSegmentIsClear: hands each shape to worldSegmentSweepCheckShape
extern "C" bool worldSegmentSweepCallback(sVector4* sphere, void* user) {
    sSegmentSweep* sweep = static_cast<sSegmentSweep*>(user);
    if (!sphere) {
        return true;
    }
    if (!sweep) {
        return true;
    }
    return worldSegmentSweepCheckShape(sweep->mpOwner, sphere, sweep);
}

// the collide types worldSegmentIsClear queries; 0x10000 has no registered name
static const u32 kSegmentSweepMask =
    COL_SOLID | COL_BLOCKSPATHFINDING | COL_BACKGROUND | 0x10000 | COL_INFANTRY | COL_AIRCRAFT | COL_VEHICLE;

// 1 when nothing of the world blocks the segment from..to (the shapes around it, then the terrain)
extern "C" bool worldSegmentIsClear(cCamera* owner, const sVector4* from, const sVector4* to, const cObjectId* ignoreId, bool flag) {
    sSegmentSweep sweep;
    sweep.mIgnoreId = gNoObject[0];
    sweep.mHit = 0;
    sweep.mFlag = flag;
    sweep.mpOwner = owner;
    psCopyVec4(&sweep.mFrom, from);
    psCopyVec4(&sweep.mTo, to);
    if (!gWorld) {
        return false;
    }
    sVector4 area;
    sVector4 direction = psSub3Pairs(*to, *from);
    psCopyVec4(&sweep.mDirection, &direction);
    sweep.mLength = sqrtOf(psLengthSq3(&sweep.mDirection));
    sVector4 sphere = psScale4(psAdd3(*from, *to), 0.5f);
    psCopyVec4(&sweep.mSphere, &sphere);
    sweep.mSphere.w = sweep.mLength / 2.0f;
    sweep.mIgnoreId = ignoreId->mValue;
    area = sweep.mSphere;
    area.w *= 2.0f;
    worldQuerySphere(gWorld, &area, kSegmentSweepMask, worldSegmentSweepCallback, &sweep, 3);
    if (!sweep.mHit) {
        cGroundProbe probe;
        sSegment segment;
        psCopyVec4Pairs(segment.mStart, to);
        segment.mStart.y -= gCameraHeightMargin;
        psCopyVec4(&segment.mEnd, from);
        segment.mEnd.y -= gCameraHeightMargin;
        sweep.mHit = worldIntersectSegment(gWorld, &segment, &probe.mHit);
    }
    return !sweep.mHit;
}

extern "C" void vec4CopyConstruct(sVector4* out, const sVector4* in) {
    *out = *in;
}

// the vector operators' out-of-line forms with the result in a temporary
static inline sVector4 vecSub(const sVector4& a, const sVector4& b) {
    sVector4 r = vec3Sub(a, b);
    return r;
}
static inline sVector4 vecAdd(const sVector4& a, const sVector4& b) {
    sVector4 r = vec3Add(a, b);
    return r;
}
static inline sVector4 vecScale(const sVector4& v, f32 s) {
    sVector4 r = vec4Scale(v, s);
    return r;
}
static inline sVector4 vecScaleInto(const sVector4& v, f32 s) {
    sVector4 r = vec4ScaleInto(v, s);
    return r;
}
static inline void setVec(sVector4* dst, const sVector4& value) {
    vec4Copy(dst, &value);
}
static inline f32 squaredLengthOf(const sVector4& v) {
    return vec3SquaredLength(&v);
}
static inline f32 lengthOf(const sVector4& v) {
    return vec3Length(&v);
}

// one shape of the segment sweep; sets sweep->mHit when it blocks the segment. A scenery cluster or a
// character only gets marked (while sweep->mFlag is set), the others are swept by a sphere along the segment.
extern "C" bool worldSegmentSweepCheckShape(cCamera* owner, sVector4* sphere, sSegmentSweep* sweep) {
    sSphere cast;
    sphereConstruct(&cast);
    sVector4 hitOffset;
    __ct__8sVector4Fv(&hitOffset);
    if (!sphere) {
        return true;
    }
    sCollisionShape* shape = collisionShapeFromSphere(sphere);
    if (!shape || !collisionShapeGetSolid(shape)) {
        return true;
    }
    cPhysicsObject* other = shape->mpOwner;
    if (!other) {
        return true;
    }
    if (other == reinterpret_cast<cPhysicsObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&sweep->mIgnoreId)))) {
        return true;
    }
    if (other->isKindOf(sceneryClusterGetClass())) {
        u16 kind;
        sContactInfo* info = contactInfoGetLinkedInfo(shape->mSolid->mpInfo, &kind);
        if (!info) {
            info = shape->mSolid->mpInfo;
        }
        if (info) {
            sVector4 to;
            vec4CopyByFloats(&to, &sweep->mTo);
            sVector4 from;
            vec4CopyByFloats(&from, &sweep->mFrom);
            sVector4 direction = vecSub(from, to);
            vec3DivideInPlace(&direction, vec3Length(&direction));
            vec4Copy(&cast, &to);
            f32 radius = 0.75f;
            cast.w = radius;
            sBounds bounds;
            boundsCopy(&bounds, &info->mBox.mMin);
            f32 scale = vec3Length(&shape->mSolid->mTransform.mRow[0]);
            vec4ScaleInPlace(&bounds.mMin, scale);
            vec4ScaleInPlace(&bounds.mMax, scale);
            sBox axes;
            matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&axes), reinterpret_cast<const cMatrix4x4*>(&shape->mSolid->mTransform));
            vec3DivideInPlace(&axes.mAxis[0], scale);
            vec3DivideInPlace(&axes.mAxis[2], scale);
            vec3DivideInPlace(&axes.mAxis[1], scale);
            setVec(&hitOffset, vecScale(direction, radius));
            if (sweep->mFlag) {
                sceneryClusterSetCameraFadeAlpha(reinterpret_cast<cSceneryCluster*>(other), 0x80);
                sSphere marker;
                sphereConstruct(&marker);
                setVec(&marker, vecScaleInto(vecAdd(owner->mPosition, sweep->mTo), 0.5f));
                marker.w = lengthOf(vecSub(sweep->mTo, marker));
                cameraFadeSetEye(&marker);
                cameraFadeSetLookPoint(&sweep->mTo);
            }
        }
    } else if (other->isKindOf(characterGetClassDescriptor())) {
        sVector4 centre;
        vec4CopyConstruct(&centre, modelGetBoundingSphere(reinterpret_cast<cAnimatedModel*>(shape)));
        sVector4 to;
        vec4CopyByFloats(&to, &sweep->mTo);
        sVector4 from;
        vec4CopyByFloats(&from, &sweep->mFrom);
        sVector4 direction = vecSub(from, to);
        vec3DivideInPlace(&direction, vec3Length(&direction));
        vec4Copy(&cast, &to);
        cast.w = 0.5f;
        setVec(&hitOffset, vecScale(direction, 0.5f));
        if (sweep->mFlag) {
            characterSetCameraFadeAlpha(reinterpret_cast<cCharacter*>(other), 0x80);
            sSphere marker;
            sphereConstruct(&marker);
            setVec(&marker, vecScaleInto(vecAdd(owner->mPosition, sweep->mTo), 0.5f));
            marker.w = lengthOf(vecSub(sweep->mTo, marker));
            cameraFadeSetEye(&marker);
            cameraFadeSetLookPoint(&sweep->mTo);
        }
    } else {
        u16 kind;
        sContactNode* tree = collisionShapeGetTree(shape, &kind);
        if (tree) {
            sVector4 to;
            vec4CopyByFloats(&to, &sweep->mTo);
            sVector4 from;
            vec4CopyByFloats(&from, &sweep->mFrom);
            sVector4 direction = vecSub(from, to);
            f32 length = vec3Length(&direction);
            vec3DivideInPlace(&direction, length);
            vec4Copy(&cast, &to);
            f32 radius;
            if (other->isKindOf(surfaceVehicleGetClassDescriptor())) {
                radius = 1.0f;
            } else {
                radius = 0.75f;
            }
            bool pickable = false;
            if (other->isKindOf(destroyableObjectGetClass()) && (destroyableGetPickFlags(reinterpret_cast<cDestroyableObject*>(other)) & 1)) {
                pickable = true;
            }
            cast.w = radius;
            f32 reach = cast.w;
            setVec(&hitOffset, vecScale(direction, reach));
            bool done = false;
            bool found = false;
            while (!done && !found) {
                if (pickable) {
                    setVec(&cast, vecAdd(sweep->mFrom, hitOffset));
                } else {
                    setVec(&cast, vecAdd(sweep->mTo, hitOffset));
                }
                cast.w = radius;
                sVector4 hitPoint;
                __ct__8sVector4Fv(&hitPoint);
                found = cameraSphereHitsContactTree(owner, &cast, tree, &hitPoint);
                if (!found) {
                    if (reach == length) {
                        done = true;
                    } else {
                        reach += cast.w;
                        reach = (length - reach) >= 0.0f ? reach : length;
                        setVec(&hitOffset, vecScale(direction, reach));
                    }
                } else {
                    cPhysicsObject* ignored = reinterpret_cast<cPhysicsObject*>(objectFindById(reinterpret_cast<const cObjectId*>(&sweep->mIgnoreId)));
                    sCollisionShape* ignoredShape = collisionShapeIdentity(reinterpret_cast<cPhysicsObject*>(ignored->getBody())->getModel());
                    sVector4 away = vecSub(hitPoint, ignoredShape->mPosition);
                    sVector4 travel = vecSub(sweep->mTo, sweep->mFrom);
                    away.y = 0.0f;
                    away.w = 0.0f;
                    travel.y = 0.0f;
                    travel.w = 0.0f;
                    if (vec3Dot(&away, &travel) < 0.0f || pickable) {
                        sweep->mHit = 1;
                    }
                }
            }
        }
    }
    return true;
}

// ease in and out: 2t^2 for the first half, 1 - 2(1 - t)^2 for the second
static inline f32 easeInOut(f32 t) {
    if (t < 0.5f) {
        return 2.0f * t * t;
    }
    t = 1.0f - t;
    t = 2.0f * t * t;
    return 1.0f - t;
}

// from + (to - from) * ease along the shortest way round; the product is rounded before the add
static inline f32 blendAngle(cCamera* camera, const f32& from, const f32& to, f32 ease) {
    f32 turn = cameraWrapAngle(camera, to - from);
    f32 step = turn * ease;
    return from + step;
}

// The camera's pull-in share, read again for the loop test
static inline f32 pullOf(const cCamera* camera) { return camera->mObstructionPull; }

// the camera's placement from the points wanted for it: the position is lifted and pulled towards the focus
// while the world blocks the line of sight to it, then the view turns to the target at a limited rate and the
// placement rows, the position trail and the last frame's position are stored. The water hit beside the probe is
// constructed and never used.
extern "C" void cameraSetPlacement(cCamera* camera, const sVector4* unusedArg, const sVector4* wanted, const sVector4* target,
                                   const sVector4* fallback, const sVector4* altFrom, const sVector4* focus,
                                   const sVector4* altTo, cObjectIdRef ignore, f32 pitchOffset) {
    f32 pitch;
    sVector4 unused;
    __ct__8sVector4Fv(&unused);
    sVector4 pos;
    __ct__8sVector4Fv(&pos);
    vec4Copy(&pos, wanted);
    if (camera->mObstructionPull > 0.0f) {
        pos.y = 30.0f * camera->mObstructionPull + pos.y;
        f32 pull = 0.6f * camera->mObstructionPull;
        pos.x = wanted->x * (1.0f - pull) + focus->x * pull;
        pos.z = wanted->z * (1.0f - pull) + focus->z * pull;
    }
    cObjectId id;
    if (worldSegmentIsClear(camera, &pos, focus, __ct__12cObjectIdRefFPCl(&id, reinterpret_cast<const s32*>(&ignore)), true)) {
        if (cameraIsSlideAboveThreshold(camera)) {
            vec4Copy(&pos, wanted);
            camera->mFollowFractionMid = camera->mFollowFractionHigh;
            camera->mTimeSinceFallback = 3.0f;
            if (camera->mObstructionPull > 0.0f || floatAbs(camera->mObstructionPullRate) > 0.0f) {
                sVector4 raised;
                vec4CopyByFloats(&raised, wanted);
                raised.y = 30.0f * (camera->mObstructionPull - 0.02f) + raised.y;
                cObjectId id2;
                if (camera->mObstructionPull > 0.0f &&
                    worldSegmentIsClear(camera, &raised, focus, __ct__12cObjectIdRefFPCl(&id2, reinterpret_cast<const s32*>(&ignore)), false)) {
                    camera->mObstructionPullRate = camera->mObstructionPullRate - 0.0002f;
                    camera->mObstructionPullRate = mathMax(camera->mObstructionPullRate, -0.02f);
                } else {
                    camera->mObstructionPullRate *= 0.75f;
                    if (floatAbs(camera->mObstructionPullRate) < 0.0001f) {
                        camera->mObstructionPullRate = 0.0f;
                    }
                }
                camera->mObstructionPull += camera->mObstructionPullRate;
                camera->mObstructionPull = mathClamp(camera->mObstructionPull, 0.0f, 1.0f);
                pos.y = 30.0f * camera->mObstructionPull + pos.y;
                f32 pull = 0.6f * camera->mObstructionPull;
                pos.x = wanted->x * (1.0f - pull) + focus->x * pull;
                pos.z = wanted->z * (1.0f - pull) + focus->z * pull;
            }
        } else {
            camera->mObstructionPull = 0.0f;
            camera->mObstructionPullRate = 0.0f;
            cObjectId id3;
            if (camera->mFollowFractionMid != camera->mFollowFractionHigh
                && worldSegmentIsClear(camera, altFrom, altTo, __ct__12cObjectIdRefFPCl(&id3, reinterpret_cast<const s32*>(&ignore)), false)) {
                vec4Copy(&pos, altFrom);
                camera->mFollowFractionMid = camera->mFollowFractionHigh;
            } else {
                vec4Copy(&pos, wanted);
            }
        }
    } else if (cameraIsSlideAboveThreshold(camera)) {
        cObjectId id4;
        do {
            camera->mObstructionPullRate += 0.0002f;
            camera->mObstructionPullRate = mathClamp(camera->mObstructionPullRate, 0.0f, 0.02f);
            camera->mObstructionPull += camera->mObstructionPullRate;
            camera->mObstructionPull = mathMin(camera->mObstructionPull, 0.9f);
            vec4Copy(&pos, wanted);
            pos.y = 30.0f * camera->mObstructionPull + pos.y;
            f32 pull = 0.6f * camera->mObstructionPull;
            f32 keep = 1.0f - pull;
            pos.x = wanted->x * keep + focus->x * pull;
            pos.z = wanted->z * keep + focus->z * pull;
            camera->mFollowFractionMid = camera->mFollowFractionHigh;
            camera->mTimeSinceFallback = 3.0f;
        } while (!worldSegmentIsClear(camera, &pos, focus, __ct__12cObjectIdRefFPCl(&id4, reinterpret_cast<const s32*>(&ignore)), true) &&
                 pullOf(camera) < 0.9f);
    } else {
        camera->mObstructionPull = 0.0f;
        camera->mObstructionPullRate = 0.0f;
        vec4Copy(&pos, fallback);
        camera->mFollowFractionMid = camera->mFollowFractionLow;
        camera->mTimeSinceFallback = 0.0f;
    }

    sGroundProbeSpace probeSpace;
    probeSpace.construct();
    sWaterHit water;
    vec4DefaultConstruct(&water.mPosition);
    vec4Copy(&probeSpace.probe().mStart, &pos);
    probeSpace.probe().mStart.y += 500.0f;
    f32 groundHeight = probeSpace.probe().trace(0);
    f32 waterLevel = worldGetWaterLevel(worldGetInstance());
    f32 floorHeight = (groundHeight - waterLevel) >= 0.0f ? groundHeight : waterLevel;
    if (camera->mClampBlend > 0.0f && pos.y > camera->mClampHeight) {
        pos.y = camera->mClampHeight * camera->mClampBlend + pos.y * (1.0f - camera->mClampBlend);
    }
    if (pos.y < floorHeight + gCameraHeightMargin) {
        pos.y = floorHeight + gCameraHeightMargin;
    }

    // the view turns towards the target by the camera's rate (mTurnRate) of the way, limited unless the placement was just reset
    sVector4 toTarget = vec3Sub(*target, pos);
    sVector4 direction;
    vec4CopyByFloats(&direction, &toTarget);
    vec3Normalize(&direction);
    f32 currentPitch = mathAsinFloat(camera->mForward.y);
    f32 currentYaw = mathAtan2Float(camera->mForward.x, camera->mForward.z);
    pitch = mathAsinFloat(direction.y);
    f32 yaw = mathAtan2Float(direction.x, direction.z);
    pitch = pitch - pitchOffset;
    f32 pitchStep = camera->mTurnRate * (pitch - currentPitch);
    if (camera->mMinLagFraction <= 0.1f) {
        pitchStep = mathClamp(pitchStep, -0.05f, 0.05f);
    }
    pitch = currentPitch + pitchStep;
    direction.y = cameraSinFloat(pitch);
    f32 yawStep = camera->mTurnRate * (yaw - currentYaw);
    if (yawStep > 3.1415927f) {
        yawStep = yawStep - 6.2831855f;
    } else if (yawStep < -3.1415927f) {
        yawStep += 6.2831855f;
    }
    if (camera->mMinLagFraction <= 0.1f) {
        yawStep = mathClamp(yawStep, -0.15f, 0.15f);
    }
    yaw = currentYaw + yawStep;
    f32 cosPitch = mathCosFloat(pitch);
    f32 sinYaw = mathSinFloat(yaw);
    direction.x = sinYaw * cosPitch;
    cosPitch = mathCosFloat(pitch);
    f32 cosYaw = mathCosFloat(yaw);
    direction.z = cosYaw * cosPitch;
    vec3Normalize(&direction);

    if (camera->mTransitionFlags & 4) {
        camera->mTransitionStartYaw = yaw;
        camera->mTransitionStartPitch = pitch;
        vec4Copy(&camera->mTransitionStartPosition, &pos);
        camera->mTransitionDuration = 0.1f;
        camera->mTransitionTime = 0.1f;
        cameraTrailReset(&camera->mTrail);
        camera->mTransitionFlags &= ~4;
        if (camera->mpPlayer) {
            aimSetFrozen(&camera->mpPlayer->mControls, 0);
        }
        camera->mStepState = 0;
        camera->mStepCount = 0;
        camera->mStepLimit = 0;
    } else if (camera->mTransitionFlags & 8) {
        camera->mTransitionStartYaw = mathAtan2Float(camera->mForward.x, camera->mForward.z);
        camera->mTransitionStartPitch = mathAsinFloat(camera->mForward.y);
        vec4Copy(&camera->mTransitionStartPosition, &camera->mPosition);
        camera->mTransitionFlags &= ~8;
    }

    if (camera->mTransitionTime == 0.0f) {
        camera->mTransitionDistance = squaredLengthOf(vecSub(pos, camera->mTransitionStartPosition));
        if (camera->mTransitionDistance != 0.0f) {
            camera->mTransitionDistance = mathFastSqrt(camera->mTransitionDistance);
        }
        if (camera->mTransitionDistance < 20.0f) {
            camera->mTransitionLift = 0.0f;
        } else {
            f32 excess = camera->mTransitionDistance - 20.0f;
            if (excess < 200.0f) {
                camera->mTransitionLift = excess;
            } else {
                camera->mTransitionLift = 200.0f;
            }
        }
        camera->mTransitionDuration = camera->mTransitionDuration + camera->mTransitionDistance / 120.0f;
        yaw = cameraWrapAngle(camera, yaw);
        camera->mTransitionStartYaw = cameraWrapAngle(camera, camera->mTransitionStartYaw);
        f32 yawDifference = cameraWrapAngle(camera, yaw - camera->mTransitionStartYaw);
        camera->mTravelYaw = cameraAtan2Float(pos.x - camera->mTransitionStartPosition.x, pos.z - camera->mTransitionStartPosition.z);
        camera->mEaseInTime = 0.3f * floatAbs(cameraWrapAngle(camera, camera->mTravelYaw - camera->mTransitionStartYaw)) + 0.3f;
        camera->mEaseOutTime = 0.3f * floatAbs(cameraWrapAngle(camera, yaw - camera->mTravelYaw)) + 0.3f;
        camera->mTravelTransition = 0.0f;
        if (camera->mTransitionDuration < 0.3f * floatAbs(yawDifference) + 0.3f) {
            camera->mTransitionDuration = 0.3f * floatAbs(yawDifference) + 0.3f;
        } else if (camera->mTransitionDuration > 0.1f + (camera->mEaseInTime + camera->mEaseOutTime) && camera->mTransitionDistance > 20.0f &&
                   (camera->mTransitionFlags & 1)) {
            camera->mTravelTransition = 1.0f;
        }
    }
    camera->mMinLagFraction = camera->mMinLagFraction - 0.1f;
    camera->mTransitionTime = camera->mTransitionTime + gameGetFrameTime();
    if (camera->mTransitionTime >= camera->mTransitionDuration) {
        camera->mTransitionStartYaw = yaw;
        camera->mTransitionStartPitch = pitch;
        vec4Copy(&camera->mTransitionStartPosition, &pos);
    } else if (camera->mTravelTransition == 0.0f) {
        f32 ease = easeInOut(camera->mTransitionTime / camera->mTransitionDuration);
        yaw = blendAngle(camera, camera->mTransitionStartYaw, yaw, ease);
        pitch = blendAngle(camera, camera->mTransitionStartPitch, pitch, ease);
        sVector4 before;
        vec4CopyByFloats(&before, &pos);
        setVec(&pos, vecAdd(camera->mTransitionStartPosition, vecScale(vecSub(pos, camera->mTransitionStartPosition), ease)));
        if (camera->mTransitionFlags & 1) {
            pos.y = cameraLiftedHeight(camera, pos.y, ease, &pitch, &before);
        }
        camera->mMinLagFraction += 0.2f;
    } else {
        f32 ease;
        if (camera->mTransitionTime < camera->mEaseInTime) {
            ease = easeInOut(camera->mTransitionTime / camera->mEaseInTime);
            yaw = blendAngle(camera, camera->mTransitionStartYaw, camera->mTravelYaw, ease);
            // blendAngle written out for the held pitch -0.1
            f32 turn = cameraWrapAngle(camera, -0.1f - camera->mTransitionStartPitch);
            f32 step = turn * ease;
            pitch = camera->mTransitionStartPitch + step;
        } else if (camera->mTransitionTime > camera->mTransitionDuration - camera->mEaseOutTime) {
            ease = easeInOut((camera->mTransitionTime - (camera->mTransitionDuration - camera->mEaseOutTime)) / camera->mEaseOutTime);
            yaw = blendAngle(camera, camera->mTravelYaw, yaw, ease);
            f32 turn = cameraWrapAngle(camera, pitch - -0.1f);
            f32 step = turn * ease;
            pitch = -0.1f + step;
        } else {
            yaw = camera->mTravelYaw;
            pitch = -0.1f;
        }
        ease = easeInOut(camera->mTransitionTime / camera->mTransitionDuration);
        sVector4 before;
        vec4CopyByFloats(&before, &pos);
        setVec(&pos, vecAdd(camera->mTransitionStartPosition, vecScale(vecSub(pos, camera->mTransitionStartPosition), ease)));
        if (camera->mTransitionFlags & 1) {
            pos.y = cameraLiftedHeight(camera, pos.y, ease, &pitch, &before);
        }
        camera->mMinLagFraction += 0.2f;
    }

    camera->mSpeed = lengthOf(vecSub(pos, camera->mPosition));
    if (camera->mSpeed > 0.0f) {
        camera->mSpeed = mathFastSqrt(camera->mSpeed);
        camera->mSpeed = camera->mSpeed / gameGetFrameTime();
    }
    camera->mMinLagFraction = mathClamp(camera->mMinLagFraction, 0.1f, 1.0f);
    direction.y = cameraSinFloat(pitch);
    cosPitch = cameraCosFloat(pitch);
    f32 sinYaw2 = cameraSinFloat(yaw);
    direction.x = sinYaw2 * cosPitch;
    cosPitch = cameraCosFloat(pitch);
    f32 cosYaw2 = cameraCosFloat(yaw);
    direction.z = cosYaw2 * cosPitch;
    setVec(&pos, cameraTrailAddPosition(&camera->mTrail, &pos));
    vec3Normalize(&direction);
    if (camera->mbHasLastFrame) {
        setVec(&pos, vecAdd(vecScaleInto(pos, 0.75f), vecScaleInto(camera->mLastFramePosition, 0.25f)));
    }
    vec4Copy(&camera->mLastFramePosition, &pos);
    vec4Copy(&camera->mLastFrameDirection, &direction);
    camera->mbHasLastFrame = 1;
    sVector4 up;
    vec4CopyByFloats(&up, &gAxisY);
    sVector4 side;
    __ct__8sVector4Fv(&side);
    vectorCross(&up, &direction, &side);
    vectorCross(&direction, &side, &up);
    vec3Normalize(&up);
    vec3Normalize(&side);
    vec4Copy(&camera->mRight, &side);
    vec4Copy(&camera->mUp, &up);
    vec4Copy(&camera->mForward, &direction);
    vec4Copy(&camera->mPosition, &pos);
    camera->mPosition.w = 1.0f;
    camera->mRight.w = 0.0f;
    camera->mForward.w = 0.0f;
    camera->mUp.w = 0.0f;
}

// The subject's fraction of the way (cut by the camera's mSpeedBoost) clamped to mMinLagFraction .. 1.
extern "C" void cameraTakeSubjectSpeedAndLag(cCamera* camera, const sCameraSubject* subject) {
    f32 copied = subject->mMaximumCameraSpeed;
    camera->mMaximumCameraSpeed = copied;
    f32 fraction = 1.0f - subject->mLagFactor;
    fraction /= 1.0f + camera->mSpeedBoost;
    f32 x = 1.0f - fraction;
    camera->mTrail.mLagFraction = clampByNamedDifferences(x, camera->mMinLagFraction, 1.0f);
}

// the three points on the way from the subject's point to the given one, at the camera's fractions
extern "C" void cameraLerpPoints(cCamera* camera, const sCameraSubject* subject, const sVector4* point, sVector4* first,
                            sVector4* second, sVector4* third) {
    psCopyVec4Ref(first, psAdd3(subject->mCamCloseUpPos, psScale4(psSub3(*point, subject->mCamCloseUpPos), camera->mFollowFractionMid)));
    psCopyVec4Ref(second, psAdd3(subject->mCamCloseUpPos, psScale4(psSub3(*point, subject->mCamCloseUpPos), camera->mFollowFractionLow)));
    psCopyVec4Ref(third, psAdd3(subject->mCamCloseUpPos, psScale4(psSub3(*point, subject->mCamCloseUpPos), camera->mFollowFractionHigh)));
}

extern "C" void cameraOnTargetChange(cCamera* camera, int) {   // the caller passes 0, unread
    if (camera->mbAltChase) {
        camera->mAltChaseBlend = clampByOdIf(camera->mAltChaseBlend, 0.0f, 1.0f);
    }
}

// ---- the camera followers, the field of view and the contact tests ----
class cRenderParams;
extern "C" {
bool boundsIntersectSphereThroughMatrix(const void* bounds, const sVector4* point, const sMatrix* matrix, sVector4* localPoint);   // as physics_calls.h
}

// Each point is turned by the frame, then the frame's origin is added.
extern "C" void cameraSetPlacementFromFrame(cCamera* camera, const sMatrix* frame, const sMatrix* focusFrame, const sVector4* wanted,
                            const sVector4* target, const sVector4* fallback, const sVector4* altFrom,
                            const sVector4* focus, const cObjectIdRef* ignore, f32 pitchOffset) {
    sVector4 worldTarget, worldWanted, worldFallback, worldAltFrom, worldFocus, worldAltTo;
    camera->mFovScale = 1.0f;
    camera->mTimeSinceFallback += frameTime();
    psXformDirInPlace(&worldTarget, target, frame);
    psAddVec3AzPtr(&worldTarget, &worldTarget, &frame->mRow[3]);
    psXformDirInPlace(&worldWanted, wanted, frame);
    psAddVec3AzPtr(&worldWanted, &worldWanted, &frame->mRow[3]);
    psXformDirInPlace(&worldFallback, fallback, frame);
    psAddVec3AzPtr(&worldFallback, &worldFallback, &frame->mRow[3]);
    psXformDirInPlace(&worldAltFrom, altFrom, frame);
    psAddVec3AzPtr(&worldAltFrom, &worldAltFrom, &frame->mRow[3]);
    f32 focusXy = psLoadPair(focus);
    f32 focusZw = psLoadPair(&focus->z);
    psCutPad(focus);
    psXformDirInPlacePairs(&worldFocus, focusXy, focusZw, focus, frame);
    psAddVec3AzPtr(&worldFocus, &worldFocus, &frame->mRow[3]);
    psXformDirInPlace(&worldAltTo, focus, focusFrame);
    psAddVec3AzPtr(&worldAltTo, &worldAltTo, &focusFrame->mRow[3]);
    cameraSetPlacement(camera, &frame->mRow[3], &worldWanted, &worldTarget, &worldFallback, &worldAltFrom, &worldFocus,
                       &worldAltTo, *ignore, pitchOffset);
}

// a unit or a waypoint becomes the camera's target; a waypoint also starts the second follower
extern "C" void cameraSetTarget(cCamera* camera, cReflect* target, int transition, int transitionFlags) {
    if (camera->mTarget != target) {
        cameraOnTargetChange(camera, 0);
    }
    camera->mTarget = static_cast<cWorldObject*>(target);
    if (target) {
        sProbeBody* body = camera->mTarget->getBody();
        camera->mTargetPosition.x = body->mTransform[3][0];
        camera->mTargetPosition.y = body->mTransform[3][1];
        camera->mTargetPosition.z = body->mTransform[3][2];
        camera->mTargetPosition.w = 1.0f;
        if (camera->mTarget->isKindOf(&cWaypoint::sClass)) {
            camera->mFollowerB.start(reinterpret_cast<cWaypoint*>(body));
        }
        if (transition) {
            cameraStartTransition(camera, transitionFlags);
        }
    }
}

// the camera sits at the waypoint and its first follower starts there (CameraSetWaypoint)
extern "C" void cameraSetWaypoint(cCamera* camera, cReflect* waypoint) {
    cWaypoint* point = static_cast<cWaypoint*>(waypoint);
    camera->mCurrentWP = point;
    camera->mPosition.x = point->mPosition.x;
    camera->mPosition.y = waypointGetPositionY(point);
    camera->mPosition.z = camera->mCurrentWP->mPosition.z;
    camera->mPosition.w = 1.0f;
    camera->mFollowerA.start(camera->mCurrentWP);
}

// the follower's count of waypoints passed (CameraGetLastWaypointCount)
extern "C" int cameraGetWaypointCount(cCamera* camera, int first) {
    if (first) {
        return camera->mFollowerA.mSteps;
    }
    return camera->mFollowerB.mSteps;
}

// the view's field of view, when the camera settings allow it
extern "C" void cameraSetViewFov(cCamera* camera, f32 fov) {
    if (camera->mBase->mCamFlags & 8) {
        camera->mpView->mFov = fov;
    }
}

extern "C" void cameraSetFov(cCamera* camera, f32 fov) {
    if (camera->mBase->mCamFlags & 8) {
        camera->mFov = fov;
    }
}

extern "C" void cameraSetFovAccel(cCamera* camera, f32 accel) {
    if (camera->mBase->mCamFlags & 8) {
        camera->mFovAccel = accel;
    }
}

// the view's field of view moves towards the given one by the camera's rate per second
extern "C" void cameraStepViewFov(cCamera* camera, f32 fov) {
    f32 current;
    f32 accel;
    f32 difference;
    sCameraView* view = camera->mpView;
    f32 rate = gFrameTime;
    accel = camera->mFovAccel;
    current = view->mFov;
    f32 step = accel * rate;
    if (current == fov) {
        return;
    }
    difference = fov - current;
    f32 distance = __fabsf(difference);
    if (distance <= step) {
        view->mFov = fov;
        return;
    }
    if (current < fov) {
        view->mFov = current + step;
    } else {
        view->mFov = current - step;
    }
}

// the world is a square of 2 * 2048 around the origin
static const f32 kWorldEdge = 2048.0f;

// the step the view distance takes towards its limit each frame
static const f32 kDistanceStep = 50.0f;

// the 2-D vector operators of the world edge tests: each result is a local of its own, returned by value
static inline sVector2 operator*(const sVector2& v, const f32& s) {
    f32 k = s;
    sVector2 r;
    r.x = v.x * k;
    r.y = v.y * k;
    return r;
}
static inline sVector2 operator-(const sVector2& a, const sVector2& b) {
    sVector2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}
static inline void operator+=(sVector2& a, const sVector2& b) {
    a.x += b.x;
    a.y += b.y;
}

// the four edges keep the parameter and distance per edge, and the limit is taken over the four edges
extern "C" void cameraLimitViewDistanceToWorld(cCamera* camera) {
    sVector4 forwardA = camera->mForward;
    sVector4 forwardB = camera->mForward;
    f32 t[4];
    f32 distance[4];
    sVector2 rayA;
    sVector2 rayB;
    sVector2 pos;
    sVector2 hit;
    sVector2 ray;
    sVector2 diff;
    f32 halfFov = -camera->mpView->mFov / 2.0f;
    f32 x;
    f32 z;
    f32 sine = sin(halfFov);
    f32 cosine = cos(halfFov);
    x = forwardA.x;
    z = forwardA.z;
    forwardA.z = cosine * z - sine * x;
    forwardA.x = sine * z + cosine * x;
    halfFov = camera->mpView->mFov / 2.0f;
    sine = sin(halfFov);
    f32 cosineB = cos(halfFov);
    x = forwardB.x;
    z = forwardB.z;
    forwardB.z = cosineB * z - sine * x;
    forwardB.x = sine * z + cosineB * x;
    rayA.x = forwardA.x;
    rayA.y = forwardA.z;
    rayB.x = forwardB.x;
    rayB.y = forwardB.z;
    cRenderParams* params = gSceneRenderer.getRenderParams();
    f32 limit = renderParamsScaledFarClip(params);

    // the far edge in z
    pos.x = camera->mPosition.x;
    pos.y = camera->mPosition.z;
    hit.x = camera->mPosition.x;
    hit.y = camera->mPosition.z;
    distance[0] = kWorldEdge - camera->mPosition.z;
    if (camera->mForward.x > 0.0f) {
        ray = rayA;
    } else {
        ray = rayB;
    }
    t[0] = ray.y ? distance[0] / ray.y : 0.0f;
    if (t[0] >= 0.0f) {
        hit += ray * t[0];
        if (hit.x < -kWorldEdge || hit.x > kWorldEdge) {
            t[0] = 0.0f;
        } else {
            diff = hit - pos;
            distance[0] = sqrtOf(diff.x * diff.x + diff.y * diff.y);
        }
    }

    // the near edge in z
    hit.x = camera->mPosition.x;
    hit.y = camera->mPosition.z;
    distance[1] = -kWorldEdge - camera->mPosition.z;
    if (camera->mForward.x < 0.0f) {
        ray = rayA;
    } else {
        ray = rayB;
    }
    if (!ray.y) {
        t[1] = 0.0f;
    } else {
        t[1] = distance[1] / ray.y;
    }
    if (t[1] >= 0.0f) {
        distance[1] = -distance[1];
        hit += ray * t[1];
        if (hit.x < -kWorldEdge || hit.x > kWorldEdge) {
            t[1] = 0.0f;
        } else {
            diff = hit - pos;
            distance[1] = sqrtOf(diff.x * diff.x + diff.y * diff.y);
        }
    }

    // the near edge in x
    hit.x = camera->mPosition.x;
    hit.y = camera->mPosition.z;
    distance[2] = -kWorldEdge - camera->mPosition.x;
    if (camera->mForward.z > 0.0f) {
        ray = rayA;
    } else {
        ray = rayB;
    }
    if (!ray.x) {
        t[2] = 0.0f;
    } else {
        t[2] = distance[2] / ray.x;
    }
    if (t[2] >= 0.0f) {
        distance[2] = -distance[2];
        hit += ray * t[2];
        if (hit.y < -kWorldEdge || hit.y > kWorldEdge) {
            t[2] = 0.0f;
        } else {
            diff = hit - pos;
            distance[2] = sqrtOf(diff.x * diff.x + diff.y * diff.y);
        }
    }

    // the far edge in x
    hit.x = camera->mPosition.x;
    hit.y = camera->mPosition.z;
    distance[3] = kWorldEdge - camera->mPosition.x;
    if (camera->mForward.z < 0.0f) {
        ray = rayA;
    } else {
        ray = rayB;
    }
    if (!ray.x) {
        t[3] = 0.0f;
    } else {
        t[3] = distance[3] / ray.x;
    }
    if (t[3] >= 0.0f) {
        hit += ray * t[3];
        if (hit.y < -kWorldEdge || hit.y > kWorldEdge) {
            t[3] = 0.0f;
        } else {
            diff = hit - pos;
            distance[3] = sqrtOf(diff.x * diff.x + diff.y * diff.y);
        }
    }

    for (int i = 0; i < 4; i++) {
        if (t[i] > 0.0f) {
            limit = minByDifference(limit, distance[i]);
        }
    }
    f32 far = renderParamsScaledFarClip(params);
    f32 farLessNear = far - renderParamsScaledFogDistance(params);
    f32 farLessTop = far - renderParamsScaledAlphaDistance(params);
    if (limit < far) {
        f32 step = far - limit;
        if (kDistanceStep - step < 0.0f) {
            step = kDistanceStep;
        }
        if (camera->mpView->mDistance != limit) {
            camera->mpView->mDistance -= step;
            if (camera->mpView->mDistance < limit) {
                camera->mpView->mDistance = limit;
            }
            camera->mpView->mFogStart = camera->mpView->mDistance - farLessNear;
            camera->mpView->mAlphaFadeStart = camera->mpView->mDistance - farLessTop;
        }
    } else if (camera->mpView->mDistance != far) {
        camera->mpView->mDistance += kDistanceStep;
        if (camera->mpView->mDistance > far) {
            camera->mpView->mDistance = far;
        }
        camera->mpView->mFogStart = camera->mpView->mDistance - farLessNear;
        camera->mpView->mAlphaFadeStart = camera->mpView->mDistance - farLessTop;
    }
}

// the offset from one point to another, xy kept as a pair
static inline sVector4 offsetTo(const sVector4& to, const sVector4& from) {
    return psSub3XyStoredPairs(to, from);
}

extern "C" void cameraStartStep(cCamera* camera, f32 scale, cWorldObject* target, int restart) {
    if (camera->mStepState == 0 || restart != 0) {
        camera->mStepState = 2;
        int steps = cameraStepsToTarget(camera, target);
        camera->mStepLimit = static_cast<int>(scale * static_cast<f32>(steps));
        camera->mStepCount = 0;
        psCopyMtx44(camera->mSavedPlacement, &camera->mRight);
        vectorCalcHeadingAndPitch(&camera->mSavedPlacement[2], &camera->mSavedYaw, &camera->mSavedPitch);
        aimSetFrozen(&camera->mpPlayer->mControls, 1);
    }
}

extern "C" void cameraComputeFov(cCamera* camera, f32* fov) {
    cPlayerControllerView* player = camera->mpPlayer;
    u8 storedAim = 0;
    bool controlSet = false;
    if (player) {
        u8 blocked = player->mItemDisabled[60];
        storedAim = player->mbLookModifierHeld;
        controlSet = (blocked ? 0.0f : player->mLookModifierInput) != 0.0f;
    }
    if (storedAim && !controlSet) {
        *fov = 0.88f * camera->mBase->mFov;
        return;
    }
    *fov = camera->mFovScale * camera->mBase->mFov;
}

extern "C" int cameraStepsToTarget(cCamera* camera, cWorldObject* target) {
    sVector4 cameraPosition = camera->mPosition;
    cUnitPartB4* part = target->getCameraData();
    sVector4Copy* local = part->getCamPos();
    sProbeBody* body = target->getBody();
    sVector4 world;
    psXformPoint(&world, local, body->mTransform);
    cameraPosition.w = 0.0f;
    world.w = 0.0f;
    sVector4 offset = offsetTo(world, cameraPosition);
    int distance = static_cast<int>(sqrtOf(psLengthSq3(&offset)));
    return (distance > 15 ? distance : 15) / 15;
}

// distance to the nearest camera of the players; the camera goes to `found`; those without a view are
// skipped when `needView` is set
extern "C" f32 cameraNearestDistance(const sVector4* position, cCamera** found, int needView) {
    f32 nearest = 100000000.0f;
    cCamera* camera;
    u32 count = gNumLocalViews;
    u8 i;
    cCamera* nearestCamera = 0;
    for (i = 0; i < count; i++) {
        camera = gLocalCameras[i];
        if (camera && (!needView || camera->mpView)) {
            sVector4 offset = psSub3(*position, camera->mPosition);
            f32 squared = psLengthSq3(&offset);
            if (squared < nearest) {
                nearest = squared;
                nearestCamera = camera;
            }
        }
    }
    if (found) {
        *found = nearestCamera;
    }
    return psSqrtNewton(nearest);
}

// the player's camera nearest to the position; with one local player that one, none found: the camera
// registered under gCurrentCameraIds
extern "C" cCamera* cameraFindNearestToPosition(const sVector4* position, int needView) {
    f32 nearest = 100000000.0f;
    cCamera* camera;
    u32 count = gNumLocalViews;
    u8 i;
    cCamera* nearestCamera = 0;
    if (count == 1) {
        return cameraOfLocalPlayer(0);
    }
    for (i = 0; i < count; i++) {
        camera = cameraOfLocalPlayer(i);
        if (camera && (!needView || camera->mpView)) {
            sVector4 offset = psSub3(*position, camera->mPosition);
            f32 squared = psLengthSq3(&offset);
            if (squared < nearest) {
                nearest = squared;
                nearestCamera = camera;
            }
        }
    }
    if (!nearestCamera) {
        cObjectHeader* found = cReflectionManager::get().findObject(gCurrentCameraIds[0]);
        nearestCamera = found ? static_cast<cCamera*>(found) : 0;
    }
    return nearestCamera;
}

extern "C" bool cameraSphereHitsBox(cCamera* owner, sSphere* sphere, const void* shape, const sMatrix* matrix, sVector4* hit) {
    if (hit) {
        bool inside = boundsIntersectSphereThroughMatrix(shape, sphere, matrix, hit);
        if (inside) {
            psXformPoint(hit, hit, matrix);
        }
        return inside;
    }
    sVector4 local;
    return boundsIntersectSphereThroughMatrix(shape, sphere, matrix, &local);
}

extern "C" bool cameraSphereHitsCapsule(cCamera* owner, sSphere* sphere, const sBounds* box, const sMatrix* matrix, sVector4* hit) {
    sCapsule capsule;
    collisionBoxPlacedCapsule(box, matrix, &capsule);
    if (hit) {
        return capsuleIntersectSphere(&capsule, sphere, hit);
    }
    sVector4 local;
    return capsuleIntersectSphere(&capsule, sphere, &local);
}

// whether the sphere hits the other sphere; the hit takes the sphere's centre and the distance between them
extern "C" bool cameraSphereHitsSphere(cCamera* owner, sSphere* __restrict sphere, const sSphere* other, const sMatrix* matrix, sVector4* hit) {
    sVector4 centre;
    psCopyVec4(&centre, &psAdd3(*reinterpret_cast<const sVector4*>(other), matrix->mRow[3]));
    centre.w = other->w;
    f32 reach = sphere->w + other->w;
    f32 squared = distanceSq(sphere, &centre);
    reach *= reach;
    bool inside = squared < reach;
    if (hit && inside) {
        psCopyVec4(hit, sphere);
        sVector4 toCentre = psSub3StoreBetween(centre, *hit, &hit->w, 0.0f);
        toCentre.w = 0.0f;
        f32 along = 0.5f * (sphere->w - other->w + psSqrtNewton(squared));
        psAddVec3(hit, hit, &scaled(toCentre, along));
    }
    return inside;
}

extern "C" bool cameraSphereHitsContactTree(cCamera* owner, sSphere* sphere, sContactNode* node, sVector4* hit) {
    bool found = false;
    if (node->mpSecond) {
        found = cameraSphereHitsContactTree(owner, sphere, node->mpSecond, hit);
    }
    while (node && !found) {
        sContactInfo* info = node->mpInfo;
        switch (info->mKind) {
        case 0x96:
            found = cameraSphereHitsSphere(owner, sphere, reinterpret_cast<const sSphere*>(reinterpret_cast<const u8*>(info) + 0x40), &node->mTransform, hit);
            break;
        case 0x97:
            found = cameraSphereHitsCapsule(owner, sphere, &info->mBox, &node->mTransform, hit);
            break;
        case 0x1F:
        case 1:
        default:
            if (info->mQueryFlags & 1) {
                found = false;
            } else {
                found = cameraSphereHitsBox(owner, sphere, &info->mBox, &node->mTransform, hit);
            }
            break;
        }
        node = node->mpFirst;
    }
    return found;
}

// a transition starts: a running one cut short sets bit 8, bits 4 and 8 stay, the flags are added and the 0.3 s timer restarts
extern "C" void cameraStartTransition(cCamera* camera, int flags) {
    if (camera->mTransitionTime < camera->mTransitionDuration) {
        camera->mTransitionFlags |= 8;
    }
    camera->mTransitionDuration = 0.3f;
    camera->mTransitionTime = 0.0f;
    camera->mTransitionFlags = (camera->mTransitionFlags & 0xC) | flags;
}

// clears the hit: the normal is reset and the colours copied one by one
static inline void probeHitReset(cProbeHit* hit, sVector4* normal) {
    psCopyVec4Pairs(hit->mPosition, &gOrigin);
    hit->mPosition.y = -1.0f;
    psCutPad(hit);
    psCopyVec4Pairs(*normal, &gAxisY);
    hit->mCellX = 0;
    hit->mCellZ = 0;
    hit->mColour[0] = gProbeColour[0];
    hit->mColour[1] = gProbeColour[1];
    hit->mColour[2] = gProbeColour[2];
    hit->mColour[3] = gProbeColour[3];
    hit->mpObject = 0;
    hit->mMask = 15;
    hit->mFlags = 0;
}

// the hit's default construction
static inline void probeHitInit(cProbeHit* hit, sVector4* normal) { probeHitReset(hit, normal); }

// x at most hi, clampByOd's upper half (vec_ops.h)
static inline f32 clampHighByOd(f32 x, f32 hi) {
    f32 r;
    f32 d = hi - x;
    if (d >= 0.0f) {
        r = x;
    } else {
        r = hi;
    }
    return r;
}

// the height of a lifted camera on its way from mTransitionStartPosition to the previous position: the lift peaks halfway
// (blend 0.5) and tilts the pitch; the ground under the camera and the terrain under the point a little further on
// raise it, and mTransitionLift grows with what they add
extern "C" f32 cameraLiftedHeight(cCamera* camera, f32 height, f32 blend, f32* pitch, sVector4* previous) {
    f32 fromMiddle = blend - 0.5f;
    f32 square = fromMiddle * fromMiddle;
    f32 lift = (0.25f - square) * camera->mTransitionLift;
    height += lift;
    *pitch -= 0.5f * lift / 200.0f;
    f32 ground = objectProbeGroundHeight(camera) + gCameraHeightMargin;
    if (height < ground) {
        camera->mTransitionLift += ground - height;
        height = ground;
    }
    blend += 0.03f;
    cProbeHit hit(cProbeHit::kUnset);
    sVector4* normal = &hit.mNormal;
    probeHitInit(&hit, normal);
    f32 ahead = clampHighByOd(blend, 1.0f);
    sVector4 point = psAdd3(camera->mTransitionStartPosition, scaled(psSub3(*previous, camera->mTransitionStartPosition), ahead));
    sVector2Pod xz;
    xz.x = point.x;
    xz.y = point.z;
    probeHitReset(&hit, normal);
    worldProbeTerrainAt(gWorldInstance, &xz.x, &hit);
    if (!(hit.mFlags & 0x10)) {
        f32 terrain = hit.mPosition.y;
        if (height < terrain) {
            camera->mTransitionLift += terrain - height;
            height = terrain;
        }
    }
    return height;
}

// turns the placement about its x axis by the tilt still to go, at most -0.25 per call; a negative tilt halves
extern "C" void cameraApplyTilt(cCamera*, sMatrix* placement, f32* tilt) {
    f32 angle = *tilt;
    if (angle < -0.5f) {
        angle = -0.25f;
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateX(placement, sine, cosine);
        *tilt += 0.25f;
    } else if (angle < 0.0f) {
        angle = 0.5f * angle;
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateX(placement, sine, cosine);
        *tilt *= 0.5f;
    } else if (angle > 0.0f) {
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateX(placement, sine, cosine);
        *tilt = 0.0f;
    }
}

// clampByOdIf on the variable itself
static inline void clampRefByOd(f32& x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
}

// 0 <= low <= mid <= high <= 1, each stored as it is settled
static inline void cameraLimitFollowFractions(cCamera* camera, f32& mid, f32& low, f32& high) {
    clampRefByOd(mid, 0.0f, 1.0f);
    camera->mFollowFractionMid = mid;
    clampRefByOd(high, camera->mFollowFractionMid, 1.0f);
    camera->mFollowFractionHigh = high;
    clampRefByOd(low, 0.0f, camera->mFollowFractionMid);
    camera->mFollowFractionLow = low;
}

static inline void cameraSetFollowFractions(cCamera* camera, f32 mid, f32 low, f32 high) {
    cameraLimitFollowFractions(camera, mid, low, high);
}

// the follow fractions restart from mProbeBlocked and move by the frame time (mDamageFlashColour up once mTimeSinceFallback reached 3 s,
// mFollowFractionLow down, faster while mCameraSlide is not above kCameraSlideThreshold), then 0 <= mFollowFractionLow <= mProbeBlocked <= mDamageFlashColour <= 1
extern "C" void cameraUpdateFollowFractions(cCamera* camera) {
    camera->mFollowFractionLow = camera->mFollowFractionHigh = camera->mFollowFractionMid;
    if (camera->mCameraSlide > kCameraSlideThreshold) {
        if (camera->mTimeSinceFallback >= 3.0f) {
            camera->mFollowFractionHigh += 0.5f * frameTime();
        }
        camera->mFollowFractionLow -= 0.5f * frameTime();
    } else {
        if (camera->mTimeSinceFallback >= 3.0f) {
            camera->mFollowFractionHigh += 0.5f * frameTime();
        }
        camera->mFollowFractionLow -= 3.0f * frameTime();
    }
    cameraSetFollowFractions(camera, camera->mFollowFractionMid, camera->mFollowFractionLow, camera->mFollowFractionHigh);
}

// counts the frames of a step (started by cameraStartStep); at mStepLimit the player's aim is let go
extern "C" void cameraUpdateStep(cCamera* camera) {
    switch (camera->mStepState) {
    case 0:
        break;
    case 2:
        camera->mStepState = 1;
    case 1:
        camera->mStepCount++;
        if (camera->mStepCount >= camera->mStepLimit) {
            aimSetFrozen(&camera->mpPlayer->mControls, 0);
            camera->mStepState = 0;
            camera->mpPlayer->mLastTransferTime = gGameTime;
        }
        break;
    }
}

// a by the camera's weight mCameraSlide * (1 - mClampBlend), plus b by the rest
extern "C" sVector4 cameraBlendByWeight(cCamera* camera, const sVector4* a, const sVector4* b) {
    f32 weight = camera->mCameraSlide * (1.0f - camera->mClampBlend);
    return psAdd3(scaled(*a, weight), scaled(*b, 1.0f - weight));
}

// ---- small helpers the code above calls (defined after their callers, so called, not inlined) ----

extern "C" bool cameraIsStepping(cCamera* camera) {
    return camera->mStepState != 0;
}

cObjectRef::cObjectRef() {
    mValue = gNoObject[0];
}

extern "C" f32 mathAsinFloat(f32 x) {
    return asin(x);
}

// cMath::FastSqrt (fastSqrt.h is the inline copy other units use)
extern "C" f32 mathFastSqrt(f32 x) {
    f32 estimate;
    f32 square;
    f32 half = 0.5f;
    f32 three = 3.0f;
    if (x <= 1.24726e-37f) {
        return 0.0f;
    }
    estimate = rsqrtEstimate(x);
    square = estimate * estimate;
    estimate = (three - square * x) * (estimate * half);
    return x * (estimate >= 0.0f ? estimate : x);
}

extern "C" u8 mathFloatToU8(f32 x) {
    return (u8)x;
}

// v.xyz / divisor, zero for a divisor not above 1e-6
extern "C" void vec3DivideInPlace(sVector4* v, f32 divisor) {
    if (divisor > 1e-6f) {
        f32 inverse = 1.0f / divisor;
        v->x *= inverse;
        v->y *= inverse;
        v->z *= inverse;
    } else {
        v->x = v->y = v->z = 0.0f;
    }
}

// the two corners of a box
extern "C" void boundsCopy(sBounds* dst, const sVector4* src) {
    dst->mMin = src[0];
    dst->mMax = src[1];
}

// out = a x b, w from a
extern "C" sVector4* vectorCross(const sVector4* a, const sVector4* b, sVector4* out) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
    out->w = a->w;
    return out;
}

// an empty constructor: cameraSetPlacement's unused water hit, other units' water hits and vectors
extern "C" void vec4DefaultConstruct(sVector4*) {
}

extern "C" cCameraBase* cameraGetBase(cCamera* camera) {
    return camera->mBase;
}

extern "C" bool cameraIsSlideAboveThreshold(cCamera* camera) {
    return camera->mCameraSlide > kCameraSlideThreshold;
}

// wraps an angle into [-pi, pi]
extern "C" f32 cameraWrapAngle(cCamera*, f32 angle) {
    if (angle > 3.14159274f) {
        angle -= 6.28318548f;
    }
    if (angle < -3.14159274f) {
        angle += 6.28318548f;
    }
    return angle;
}

// the update key (slot 69): a type mask, not an address
int cCamera::getUpdateKey() {
    return 0x90000000;
}

extern "C" void characterSetCameraFadeAlpha(cCharacter* character, u8 value) {
    character->mCameraFadeAlpha = value;
}

extern "C" void viewSetPlacement(sCameraView* view, const sMatrix* placement) {
    psCopyMtx44(view->mPlacement, placement);
}

extern "C" sMatrix* viewGetPlacement(sCameraView* view) {
    return reinterpret_cast<sMatrix*>(view->mPlacement);
}

extern "C" cUnit* playerGetLocalUnit(cPlayerControllerView* player) {
    return reinterpret_cast<cUnit*>(player->mpLocalUnit);
}

// a turn about z: sin / cos applied to the matrix rows
extern "C" void matrixRotateZ(register sMatrix* matrix, f32 angle) {
    register f32 sine, cosine, axy, bxy, bzw, azw;
    sine = sin(angle);
    cosine = cos(angle);
    register f32* ax = (f32*)matrix;
    register f32* az = (f32*)matrix + 2;
    register f32* bx = (f32*)matrix + 4;
    register f32* bz = (f32*)matrix + 6;
    PS_LOAD_PAIR_INTO(axy, ax);
    PS_LOAD_PAIR_INTO(azw, az);
    PS_LOAD_PAIR_INTO(bxy, bx);
    PS_LOAD_PAIR_INTO(bzw, bz);
    psTurnRowsZ(matrix, sine, cosine, axy, azw, bxy, bzw);
}

extern "C" f32 unitGetSpeed(cUnit* unit) {
    return unit->mSpeed;
}

extern "C" f32 unitGetBlurSpeed(cUnit* unit) {
    return unit->getInfo()->mBlurSpeed;
}

extern "C" f32 unitGetBlurAmount(cUnit* unit) {
    return unit->getInfo()->mBlurAmount;
}

extern "C" int gameIsFrontEnd(cGame* game) {
    return game->mbFrontend;
}

extern "C" void* playerViewsGetFirst() {
    return gPlayerViews[0];
}

extern "C" sContactNode* collisionShapeGetSolid(sCollisionShape* shape) {
    return shape->mSolid;
}

extern "C" sCollisionShape* collisionShapeIdentity(sCollisionShape* shape) {
    return shape;
}

extern "C" const cClassDescriptor* destroyableObjectGetClass() {
    return &cDestroyableObject::sClass;
}

// the cheat reader base's slot 8
bool cCheatCodeReaderBase::isFreeCameraActive() {
    return false;
}

// the probe's end at the origin
static inline void resetEnd(cGroundProbe* probe) {
    psCopyVec4(&probe->mEnd, &gOrigin);
}

// cGroundProbe's constructor out of line, the hit's constructor (mask 15) first; mObjectId is stored before mEnd's
// copy and again after it. Called by the large functions that build their probe in a sGroundProbeSpace
extern "C" void groundProbeConstruct(cGroundProbe* probe) {
    psCopyVec4(&probe->mHit.mPosition, &gOrigin);
    probe->mHit.mPosition.y = -1.0f;
    psCopyVec4(&probe->mHit.mNormal, &gAxisY);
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
    resetEnd(probe);
    probe->mEnd.y = -1.0f;
    probe->mObjectId = gNoObject[0];
    probe->mScale = 1.0f;
    probe->mFlag = 0;
    probe->mpOwner = 0;
    probe->mSurface = -1;
    psCopyVec4(&probe->mStart, &gOrigin);
    probe->mStart.y = -1.0f;
    psCopyVec4(&probe->mAim, &gAxisY);
}

extern "C" const cClassDescriptor* sceneryClusterGetClass() {
    return &cSceneryCluster::sClass;
}

extern "C" void sceneryClusterSetCameraFadeAlpha(cSceneryCluster* cluster, u8 value) {
    cluster->mFadeAlpha[1] = value;
}

// a sphere: psCopyVec4HiFirst
extern "C" void cameraFadeSetEye(const sVector4* sphere) {
    psCopyVec4HiFirst(&gCameraFadeEye, sphere);
}

extern "C" void cameraFadeSetLookPoint(const sVector4* point) {
    psCopyVec4(&gCameraFadeLookPoint, point);
}

extern "C" f32 worldGetWaterLevel(cWorld* world) {
    return world->mWaterLevel;
}

extern "C" cWorld* worldGetInstance() {
    return gWorldInstance;
}

extern "C" f32 cameraSinFloat(f32 angle) {
    return sin(angle);
}

extern "C" f32 cameraAtan2Float(f32 y, f32 x) {
    return atan2(y, x);
}

extern "C" f32 cameraCosFloat(f32 angle) {
    return cos(angle);
}

extern "C" void cameraTrailReset(sCameraTrail* trail) {
    trail->reset();
}

// the position joins the trail; gives the trail's point (cameraTrailPointBehind), kept in mPointBehind
extern "C" sVector4 cameraTrailAddPosition(sCameraTrail* trail, const sVector4* position) {
    cameraTrailPushPosition(trail, position);
    sVector4 point = cameraTrailPointBehind(trail);
    vec4Copy(&trail->mPointBehind, &point);
    sVector4 result;
    vec4CopyByFloats(&result, &trail->mPointBehind);
    return result;
}

// the position becomes the trail's head: in place while the trail holds one node or mLagFraction is not above 0, else
// in the next node once it moved more than 0.001 from the head
extern "C" void cameraTrailPushPosition(sCameraTrail* trail, const sVector4* position) {
    if (trail->mpFirst == trail->mpLast) {
        trail->mpFirst = trail->mpFirst->mpNext;
        psCopyVec4(trail->mpFirst, position);
        psCopyVec4(trail->mpLast, position);
    } else if (trail->mLagFraction > 0.0f) {
        sVector4 delta = psSub3(*position, trail->mpFirst->mPosition);
        if (sqrtOf(psLengthSq3(&delta)) > 0.001f) {
            trail->mpFirst = trail->mpFirst->mpNext;
            psCopyVec4(trail->mpFirst, position);
        }
    } else {
        psCopyVec4(trail->mpFirst, position);
    }
}

// the trail's length from its tail to its head; the tail's segment counts by the part of it not yet used (mTailSegmentLeft). The
// ends of the last segment go to the caller's from / to
static inline f32 trailLength(sCameraTrail* trail, sVector4& from, sVector4& to) {
    if (trail->mpFirst == trail->mpLast) {
        return 0.0f;
    }
    f32 total = 0.0f;
    f32 fraction = trail->mTailSegmentLeft;
    sCameraTrailNode* first = trail->mpFirst;
    for (sCameraTrailNode* node = trail->mpLast; node != first; node = node->mpNext) {
        psCopyVec4(&from, node);
        psCopyVec4(&to, node->mpNext);
        sVector4 delta;
        psCopyVec4(&delta, &psSub3(to, from));
        f32 segment = vecLength(&delta);
        segment *= fraction;
        total += segment;
        fraction = 1.0f;
    }
    return total;
}

// the point mLagFraction of the trail's length behind its head; the tail moves up to it (nodes passed are dropped,
// mTailSegmentLeft keeps the part of the tail's segment left)
extern "C" sVector4 cameraTrailPointBehind(sCameraTrail* trail) {
    f32 left;
    sVector4 to;
    sVector4 from;
    sVector4 lengthTo;
    sVector4 lengthFrom;
    sVector4 point;
    sVector4 delta;
    sVector4 direction;
    sVector4 origin = gOrigin;   // stored, never read
    if (trail->mpFirst == trail->mpLast) {
        return trail->mpFirst->mPosition;
    }
    f32 behind = trailLength(trail, lengthFrom, lengthTo);
    behind *= trail->mLagFraction;
    psCopyVec4(&from, trail->mpLast);
    psCopyVec4(&to, trail->mpFirst);
    while (behind > 0.0001f && trail->mpLast != trail->mpFirst) {
        if (trail->mpFirst == trail->mpLast) {
            return trail->mpFirst->mPosition;
        }
        sCameraTrailNode* next = trail->mpLast->mpNext;
        psCopyVec4(&from, trail->mpLast);
        psCopyVec4(&to, next);
        psCopyVec4(&delta, &psSub3(to, from));
        f32 segment = sqrtOf(psLengthSq3(&delta));
        left = segment * trail->mTailSegmentLeft;
        psCopyVec4(&direction, &delta);
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 0.000001f) {
            f32 scale = 1.0f / length;
            direction.x *= scale;
            direction.y *= scale;
            direction.z *= scale;
        } else {
            direction.z = 0.0f;
            direction.y = 0.0f;
            direction.x = 0.0f;
        }
        if (behind < left) {
            psCopyVec4(&point, &psSub3(to, scaled(direction, left)));
            trail->mTailSegmentLeft -= behind / segment;
            return psAdd3(point, psScale4(direction, behind));
        }
        trail->mTailSegmentLeft = 1.0f;
        behind -= left;
        trail->mpLast = trail->mpLast->mpNext;
    }
    if (behind < 0.0f) {
        trail->mTailSegmentLeft = 1.0f;
        psCopyVec4(&point, &psSub3(to, scaled(direction, behind)));
        return point;
    }
    return to;
}
