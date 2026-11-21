// cWaterVehiclePhysicsBase: the movement parameters of a boat or submarine; and cWaterVehiclePhysics, the physics controller
// made from them, which floats the vehicle's actor on four points and drives it with an engine, a rudder and a keel.
#include "game/cWaterVehiclePhysicsBase.h"
#include "game/cWaterVehiclePhysics.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/cProbeHit.h"
#include "game/ReflectClass.h"
#include "game/ReflectObject.h"
#include "game/cMemTag.h"
#include "game/cReflectionManager.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cPropertyGroupEnd.h"
#include "game/physics_scene_calls.h"
#include "game/physics_calls.h"
#include "game/kuju_ps.h"
#include "game/cNodeHierarchy.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/atan2_call.h"
#include "game/cGroundProbe.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cWaterVehicleController.h"
#include "game/cGroundVehicleController.h"
#include "game/cCamera.h"
#include "game/cCutsceneSkip.h"
#include "game/cDestroyableObject.h"
#include "game/cDistanceFade.h"
#include "game/cameraUpdate.h"
#include "game/cPlayerAim.h"
#include "game/sPhysicsScene.h"
#include "game/cWeapon.h"

typedef cWaterVehiclePhysicsBase cWaterPhysics;

extern sPhysicsScene* gPhysicsScene;             // the physics scene
extern void* gGameFrame;
class cUnit;
struct sWeaponPlayer;
class cNodeHierarchy;
extern "C" cWorld* getWorld();
extern "C" {
cNodeHierarchy* modelGetResource(cAnimatedModel* model);                    // cDestroyableObject
sVector4* probeHitGetNormal(cProbeHit* hit);                                // cExplosion
}

// The controller's unit is a water vehicle (cWaterVehicle::onLevelLoaded makes it)
static inline cWaterVehicle* waterVehicleOf(cPhysicsObject* unit) {
    return reinterpret_cast<cWaterVehicle*>(unit);
}

void cWaterPhysics::registerProperty(cPropertyDef* property) {
    sClass.addProperty(property);
}

void cWaterPhysics::save(cWriter* writer) {
    if (!skipsSave()) {
        writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);
        writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);
        writeProperties(this, writer);
        writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);
    }
}

cReflect* cWaterPhysics::create(const cObjectCreateArgs* args) {
    cWaterPhysics* object = new (gReflectedTag, getPool()) cWaterPhysics;
    cObjectId id = args->mId;
    cReflectionManager::get().addObject(object, id);
    endCreate();
    return object;
}

bool cWaterPhysics::isKindOf(const cClassDescriptor* descriptor) const {
    if (&sClass == descriptor) {
        return true;
    }
    return cSurfaceVehiclePhysicsBase::isKindOf(descriptor);
}

REFLECT_RESOLVE(cWaterVehiclePhysicsBase, cSurfaceVehiclePhysicsBase)

const cClassDescriptor* cWaterPhysics::getClass() const {
    return &sClass;
}

const cFxString* cWaterPhysics::getClassName() const {
    return &sClassName;
}

REFLECT_PROPERTIES(cWaterVehiclePhysicsBase, cSurfaceVehiclePhysicsBase)

cWaterPhysics::cWaterVehiclePhysicsBase() {
    mBobRollAmount = 0.04f;
    mBobPitchAmount = 0.015f;
    mBobVelocityFactor = 1.0f;
    mBobSpeed = 1.0f;
    mTestWaterPhysAttribute = 0.666f;
    mGlobalForceFactor = 0.0f;
    mBuoyancyFloatWidth = 2.0f;
    mBuoyancyFloatDepth = -1.75f;
    mBuoyancyForceDepth = -1.75f;
    mBuoyancyForce = 0.2f;
    mEnginePower = 1.0f;
    mReversingModifier = 0.5f;
    mRudderForceVelocity = 0.12f;
    mRudderForceAtRest = 1.0f;
    mKeelForceAmount = 1.0f;
    mAngularResistanceFactor = 1.0f;
    mGroundFriction = 0.2f;
    mAntiBeachingFactor = 0.5f;
    mBeachingSpeed = 3.0f;
    mSpeedLift = 0.0f;
    mWaterResistanceForce = 1.0f;
    mWaterResistanceHeight = -0.5f;
    mWaterResistance4PointMix = 1.0f;
    mBuoyancyFloatForwardsLength = 6.0f;
    mBuoyancyFloatBackwardsLength = 5.0f;
    mBuoyancyForcePosHeight = -0.8f;
    mRudderPosHeight = -0.3f;
    mRudderForcePosHeight = -2.0f;
    mKeelForcePosHeight = 1.6f;
    mKeelForcePosLength = -1.5f;
    mWaterResistanceVerticalMul = 2.0f;
}

void cWaterPhysics::onLevelLoaded() {
    cSurfaceVehiclePhysicsBase::onLevelLoaded();
}

cWaterVehiclePhysics::cWaterVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle) : cSurfaceVehiclePhysics(params, handle) {
    mAgroundFloatCount = 0;
    mProbeMask |= 0xFF;
}

cWaterVehiclePhysics::~cWaterVehiclePhysics() {
}

// no actor while the movement controller is idle or mBeachState is set
void cWaterVehiclePhysics::updateState() {
    cWaterVehicle* unit = waterVehicleOf(mpUnit);
    if (unit->getSurfaceController()->mGoal.mMode == 0 || unit->mBeachState != 0) {
        mState = 0;
    } else {
        cSurfaceVehiclePhysics::updateState();
    }
}

int cWaterVehicle::getBeachState() {
    return mBeachState;
}

// builds the actor where the unit is, once the scene holds its ground; the float points start there
void cWaterVehiclePhysics::createActor() {
    if (mpHandle) {
        return;
    }
    sPhysicsScene* scene = gPhysicsScene;
    sMatrix* transform = reinterpret_cast<sMatrix*>(&mpUnit->mRight);
    psCopyVec4(&mFloatPoints[0], &transform->mRow[3]);
    psCopyVec4(&mFloatPoints[1], &transform->mRow[3]);
    psCopyVec4(&mFloatPoints[2], &transform->mRow[3]);
    psCopyVec4(&mFloatPoints[3], &transform->mRow[3]);
    if (!physicsSceneEnsureHeightCells(scene, gWorld, gGameFrame, transform->mRow[3].x, transform->mRow[3].y, transform->mRow[3].z)) {
        return;
    }
    if (!(transform->mRow[3].y > 0.0f)) {
        return;
    }
    const sRigidBody* body = mpParams->mPhysicsParams;
    sWaterActorDesc desc;
    desc.mChassisMass = body->mChassisMass;
    desc.mTurretMass = body->mTurretMass;
    desc.mBarrelMass = body->mBarrelMass;
    psCopyVec4(&desc.mCMOffset, &body->mCMOffset);
    psCopyVec4(&desc.mInertiaBox, &body->mInertiaBox);
    desc.mFriction = body->mFriction;
    desc.mLongSlip = body->mLongSlip;
    desc.mLatSlip = body->mLatSlip;
    desc.mTeam = mpUnit->mTeam;
    desc.mHandle = mHandle;
    desc.mGroundFriction = static_cast<cWaterPhysics*>(mpParams)->mGroundFriction;
    desc.mGlobalForceFactor = static_cast<cWaterPhysics*>(mpParams)->mGlobalForceFactor;
    desc.mUseGeomInertia = body->mUseGeomInertia;
    desc.mSolverAccuracy = body->mSolverAccuracy;
    desc.mRevision = mpParams->mPhysicsParams->mRevision;
    sUnitStats* stats = mpUnit->getSurfaceVehicleBase();
    mpHandle = physicsSceneAddPlainHandle(scene, (cAnimatedModel*)mpUnit->getModel(), stats->mPhysicsParam,
                                          reinterpret_cast<sActorDesc*>(&desc));
    if (!mpHandle) {
        return;
    }
    physicsSceneEndItemsOfOwner(gPhysicsScene, this);
    mHandle = physHandleGetRecordKind(mpHandle);
    f32 b = reinterpret_cast<cWaterVehicle*>(mpUnit)->mBarrelAimAngle;
    mpHandle->setPoseFromMatrix((const cMatrix4x4*)transform, reinterpret_cast<cWaterVehicle*>(mpUnit)->mSteerInput, b);
    setHeadingTarget(mpUnit->mAngles.y);
    setTurretTarget(mpUnit->mAngles.y);
    mFlag1C = mpHandle->enable();
    mpHandle->setVelocity(&mpUnit->mVec248);
    mpHandle->mbCacheHeightCells = mpUnit->getGroupType() == 8;
    if (!mFlag1C) {
        mpHandle = 0;
    }
}

void cWaterVehiclePhysics::release() {
    mFlag1C = 0;
    if (mpHandle != 0) {
        mpHandle->disable();
        mpHandle = 0;
    }
}

static f32 sProbeReachSlow = 1.33f;                     // how far out the beaching probes reach at low speed
static f32 sProbeReachFast = 2.5f;                      // and above a speed of 1
static f32 sGroundClearance = 2.0f;                     // ground closer than this under a probe beaches the boat

// the class's name, type list, descriptor and "Default" group, then its property definitions
REFLECT_STATICS(cWaterVehiclePhysicsBase, cSurfaceVehiclePhysicsBase, cWaterVehiclePhysicsBase::create,
                cTypeLink("cSurfaceVehiclePhysicsBase"))

REFLECT_REGISTRAR(cWaterVehiclePhysicsBaseRegistrar, sWaterVehiclePhysicsBaseRegistrar)

#define DESCRIPTION(text) cFxStringBuf(text)
#define WATER_PROPERTY(Member) \
    REFLECT_PROPERTY(cSFloatPropertyDef, cWaterVehiclePhysicsBase, "sFloat", Member, 1, sizeof(f32))
#define WATER_PROPERTY_NAMED(Name, Member)                                                                  \
    static cSFloatPropertyDef s_##Name("sFloat", #Name, cWaterVehiclePhysicsBase::registerProperty,          \
                                       offsetof(cWaterVehiclePhysicsBase, Member), 1, sizeof(f32))

inline cWaterVehiclePhysicsBaseRegistrar::cWaterVehiclePhysicsBaseRegistrar() {
    static cPropertyGroup sWaterVehicle(cFxString("WaterVehicle"), DESCRIPTION("Water Vehicle"),
                                        &cWaterVehiclePhysicsBase::sClass);
    WATER_PROPERTY_NAMED(mBobRollAmount, mBobRollAmount);
    WATER_PROPERTY_NAMED(mBobPitchAmount, mBobPitchAmount);
    WATER_PROPERTY_NAMED(mBobVelocityFactor, mBobVelocityFactor);
    WATER_PROPERTY_NAMED(mBobSpeed, mBobSpeed);
    static cPropertyGroupEnd sWaterVehicleEnd;
    static cPropertyGroup sSimplePhysics(cFxString("SimplePhysics"), DESCRIPTION("Simple Physics"),
                                         &cWaterVehiclePhysicsBase::sClass);
    WATER_PROPERTY(mGlobalForceFactor);
    WATER_PROPERTY(mBuoyancyFloatWidth);
    WATER_PROPERTY(mBuoyancyFloatDepth);
    WATER_PROPERTY(mBuoyancyForceDepth);
    WATER_PROPERTY(mBuoyancyForce);
    WATER_PROPERTY(mEnginePower);
    WATER_PROPERTY(mReversingModifier);
    WATER_PROPERTY(mRudderForceVelocity);
    WATER_PROPERTY(mRudderForceAtRest);
    WATER_PROPERTY(mKeelForceAmount);
    WATER_PROPERTY(mAngularResistanceFactor);
    WATER_PROPERTY(mGroundFriction);
    WATER_PROPERTY(mAntiBeachingFactor);
    WATER_PROPERTY(mBeachingSpeed);
    static cPropertyGroupEnd sSimplePhysicsEnd;
    static cPropertyGroup sAdvancedPhysics(cFxString("AdvancedPhysics"), DESCRIPTION("Advanced Physics"),
                                           &cWaterVehiclePhysicsBase::sClass);
    WATER_PROPERTY(mSpeedLift);
    WATER_PROPERTY(mWaterResistanceForce);
    WATER_PROPERTY(mWaterResistanceHeight);
    WATER_PROPERTY(mWaterResistance4PointMix);
    WATER_PROPERTY(mBuoyancyFloatForwardsLength);
    WATER_PROPERTY(mBuoyancyFloatBackwardsLength);
    WATER_PROPERTY(mBuoyancyForcePosHeight);
    WATER_PROPERTY(mRudderPosHeight);
    WATER_PROPERTY(mRudderForcePosHeight);
    WATER_PROPERTY(mKeelForcePosHeight);
    WATER_PROPERTY(mKeelForcePosLength);
    WATER_PROPERTY(mWaterResistanceVerticalMul);
    static cPropertyGroupEnd sAdvancedPhysicsEnd;
    WATER_PROPERTY(mTestWaterPhysAttribute);
}

// The water parameters of a controller (physicsGetParams, out of line in cWaterVehicleController)
#define waterParamsOf(physics) static_cast<cWaterPhysics*>(physicsGetParams(physics))

extern "C" void probeHitInit(cProbeHit* hit);                           // cExplosion: cProbeHit's out-of-line constructor

// a cProbeHit's room for its out-of-line constructor
struct sProbeHitRoom {
    u32 mWords[sizeof(cProbeHit) / 4];
};

// vec4Make is sVector4's out-of-line constructor; makeAtRef takes y by reference
static inline const sVector4& makeAtRef(f32 x, const f32& y, f32 z, f32 w, const sVector4& space = sVector4()) {
    return *((sVector4* (*)(const sVector4*, f32, f32, f32, f32))vec4Make)(&space, x, y, z, w);
}

static inline const sVector4& makeAt(f32 x, f32 y, f32 z, f32 w, const sVector4& space = sVector4()) {
    return *((sVector4* (*)(const sVector4*, f32, f32, f32, f32))vec4Make)(&space, x, y, z, w);
}

// makeAt with z by reference
static inline const sVector4& makeAtZRef(f32 x, f32 y, const f32& z, f32 w, const sVector4& space = sVector4()) {
    return *((sVector4* (*)(const sVector4*, f32, f32, f32, f32))vec4Make)(&space, x, y, z, w);
}

// floats the actor on four points (buoyancy where each is under the waves, the water's resistance), pushes it
// off a beach, drives the engine and the rudder, keeps it from sliding sideways (keel) and rights it when it tips over
void cWaterVehiclePhysics::driveActor(f32 dt, f32 turretRate, f32 barrelRate, const sRigidBody* body) {
    f32 deadZone;
    f32 y;
    sMatrix turretPose;
    __ct__10cMatrix4x4Fv(&turretPose);
    mTotalMass = body->mChassisMass + body->mTurretMass + body->mBarrelMass;
    if (mResetRotation) {
        physHandleResetRotation(mpHandle);
    }
    f32 yawChange = -mYaw;
    mYaw = physGetBodyAYaw(mpHandle);
    yawChange += mYaw;
    f32 yawRate = angleWrapPi(yawChange);
    yawRate *= driverGetFrameRate();
    if (mpHandle->hasTurret()) {
        physGetBodyBPose(mpHandle, reinterpret_cast<sPose*>(&turretPose));
    } else {
        physGetBodyAPoseOrIdentity(mpHandle, reinterpret_cast<sPose*>(&turretPose));
    }
    sMatrix chassisPose;
    __ct__10cMatrix4x4Fv(&chassisPose);
    physGetBodyAPoseOrIdentity(mpHandle, reinterpret_cast<sPose*>(&chassisPose));

    // the rudder: the heading error, damped by the yaw rate
    f32 steer;
    if (turretPose.mRow[1].y > 0.0f) {
        steer = mathClamp(angleWrapPi(mHeadingTarget - mYaw), -1.0f, 1.0f);
        deadZone = 0.2f * floatAbs(yawRate);
        if (floatAbs(steer) < deadZone) {
            steer = 0.0f;
        } else {
            steer -= 0.2f * yawRate;
        }
    } else {
        steer = 0.0f;
    }
    if (mAuthority < 1.0f) {
        if (mAuthority > 0.0f) {
            steer *= mAuthority;
        } else {
            steer = 0.0f;
        }
    }
    mpUnit->getDriveInput();
    f32 massScale = 4.0f * mTotalMass;

    // turret and barrel motors
    f32 turretDrive;
    if (turretPose.mRow[1].y > 0.0f) {
        mTurretTarget = angleWrapPi(mTurretTarget);
        f32 aim = angleWrapPi(mTurretTarget - 0.12f * yawRate);
        aim = angleWrapPi(aim - mathAtan2Float(turretPose.mRow[2].x, turretPose.mRow[2].z));
        turretDrive = mathClamp(4.0f * aim * turretPose.mRow[1].y, -turretRate, turretRate);
    } else {
        turretDrive = 0.0f;
    }
    physDriveMotorB(mpHandle, turretDrive);
    if (mpHandle->hasBarrel() || mpHandle->hasTurret()) {
        f32 elevation = 0.0f;
        if (mpHandle->hasBarrel()) {
            physHandleGetBodyCPitch(mpHandle);
            elevation = physGetMotorCValue(mpHandle);
        }
        f32 barrelDrive = mathClamp(angleWrapPi(mBarrelTarget - elevation), -barrelRate, barrelRate);
        if (elevation > 0.7853982f) {
            barrelDrive = mathMax(barrelDrive - (elevation - 0.7853982f), -barrelRate);
        } else if (elevation < -0.39269909f) {
            barrelDrive = mathMin(barrelDrive + (-0.39269909f - elevation), barrelRate);
        }
        physDriveMotorC(mpHandle, barrelDrive);
    }

    // how deep the floats sit: a submarine's sink with its dive
    cWaterVehicle* unit = reinterpret_cast<cWaterVehicle*>(mpUnit);
    f32 submerged = unit->getSubmerged();
    f32 floatDepth;
    if (submerged != 0.0f) {
        floatDepth = submerged * (unit->getBase()->getDiveDepth() + modelGetResource((cAnimatedModel*)mpUnit->getModel())->mMax.y)
                     + waterParamsOf(unit->getPhysics())->mBuoyancyFloatDepth;
    } else {
        floatDepth = waterParamsOf(unit->getPhysics())->mBuoyancyFloatDepth;
    }

    // the four float points (left and right, front and back of the centre of mass) in the actor's frame, the points
    // the buoyancy pushes and the points the water resists
    sVector4 enginePoint;
    __ct__8sVector4Fv(&enginePoint);
    sVector4 floats[4];
    __ct__8sVector4Fv(&floats[0]);
    __ct__8sVector4Fv(&floats[1]);
    __ct__8sVector4Fv(&floats[2]);
    __ct__8sVector4Fv(&floats[3]);
    sVector4 centre;
    vec4CopyByFloats(&centre, (const sVector4*)&surfaceVehiclePhysicsGetParams(physicsGetParams(this))->mCMOffset);
    {
        f32 z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        assignVector(&floats[0], makeAt(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, floatDepth, z, 0.0f));
    }
    {
        f32 z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        assignVector(&floats[1], makeAt(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, floatDepth, z, 0.0f));
    }
    {
        f32 z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        assignVector(&floats[2], makeAt(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, floatDepth, z, 0.0f));
    }
    {
        f32 z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        assignVector(&floats[3], makeAt(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, floatDepth, z, 0.0f));
    }
    sVector4 buoyancyPoints[4];                         // computed, not used
    __ct__8sVector4Fv(&buoyancyPoints[0]);
    __ct__8sVector4Fv(&buoyancyPoints[1]);
    __ct__8sVector4Fv(&buoyancyPoints[2]);
    __ct__8sVector4Fv(&buoyancyPoints[3]);
    {
        f32 z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        assignVector(&buoyancyPoints[0], makeAtRef(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, waterParamsOf(this)->mBuoyancyForceDepth, z, 0.0f));
    }
    {
        f32 z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        assignVector(&buoyancyPoints[1], makeAtRef(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, waterParamsOf(this)->mBuoyancyForceDepth, z, 0.0f));
    }
    {
        f32 z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        assignVector(&buoyancyPoints[2], makeAtRef(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, waterParamsOf(this)->mBuoyancyForceDepth, z, 0.0f));
    }
    {
        f32 z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        assignVector(&buoyancyPoints[3], makeAtRef(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, waterParamsOf(this)->mBuoyancyForceDepth, z, 0.0f));
    }
    sVector4 spare;                                     // constructed, never used
    __ct__8sVector4Fv(&spare);
    sVector4 resistPoints[4];
    __ct__8sVector4Fv(&resistPoints[0]);
    __ct__8sVector4Fv(&resistPoints[1]);
    __ct__8sVector4Fv(&resistPoints[2]);
    __ct__8sVector4Fv(&resistPoints[3]);
    {
        f32 z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        y = -waterParamsOf(this)->mWaterResistanceHeight;
        assignVector(&resistPoints[0], makeAt(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, y, z, 0.0f));
    }
    {
        f32 y, z;
        z = centre.z + waterParamsOf(this)->mBuoyancyFloatForwardsLength;
        y = -waterParamsOf(this)->mWaterResistanceHeight;
        assignVector(&resistPoints[1], makeAt(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, y, z, 0.0f));
    }
    {
        f32 y, z;
        z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        y = -waterParamsOf(this)->mWaterResistanceHeight;
        assignVector(&resistPoints[2], makeAt(centre.x + waterParamsOf(this)->mBuoyancyFloatWidth, y, z, 0.0f));
    }
    {
        f32 y, z;
        z = centre.z - waterParamsOf(this)->mBuoyancyFloatBackwardsLength;
        y = -waterParamsOf(this)->mWaterResistanceHeight;
        assignVector(&resistPoints[3], makeAt(centre.x - waterParamsOf(this)->mBuoyancyFloatWidth, y, z, 0.0f));
    }

    // the waves' clock: a tenth more each game frame
    f32 lift = 0.1f;
    static f32 sWaveTime;
    static void* sLastFrame = currentGameFrame();
    if (sLastFrame != currentGameFrame()) {
        sWaveTime += 0.1f;
        sLastFrame = currentGameFrame();
    }

    // the water flows against the actor's velocity (the vertical part weighted)
    f32 waterHeight[4];
    sVector4 velocity;
    vec4CopyByFloats(&velocity, physHandleGetVelocity(mpHandle));
    assignVector(&velocity, vectorNegate3(velocity));
    f32 speedSq = vec3SquaredLength(&velocity);
    sVector4 flow;
    vec4CopyByFloats(&flow, &velocity);
    flow.y *= waterParamsOf(this)->mWaterResistanceVerticalMul;
    vec3Normalize(&flow);

    mAgroundFloatCount = 0;
    sVector4 worldFloats[4];
    __ct__8sVector4Fv(&worldFloats[0]);
    __ct__8sVector4Fv(&worldFloats[1]);
    __ct__8sVector4Fv(&worldFloats[2]);
    __ct__8sVector4Fv(&worldFloats[3]);
    sVector4 worldResist[4];
    __ct__8sVector4Fv(&worldResist[0]);
    __ct__8sVector4Fv(&worldResist[1]);
    __ct__8sVector4Fv(&worldResist[2]);
    __ct__8sVector4Fv(&worldResist[3]);
    bool beached = false;
    sVector4 probes[4];
    __ct__8sVector4Fv(&probes[0]);
    __ct__8sVector4Fv(&probes[1]);
    __ct__8sVector4Fv(&probes[2]);
    __ct__8sVector4Fv(&probes[3]);
    f32 bob = 0.125f * cameraSinFloat(10.0f * (0.2f * sWaveTime)) + 0.875f;
    u32 i;
    bool probeBeach = false;
    if (waterParamsOf(this)->mAntiBeachingFactor > 0.0f && unit->getBeachState() != 1) {
        probeBeach = true;
    }
    f32 depth[4];
    f32 clearance[4];
    f32 probeNormalY[4];
    for (i = 0; i < 4; i++) {
        sVector4& world = worldFloats[i];
        matrixTransformPoint(&floats[i], &chassisPose, &world);
        sVector4& resist = worldResist[i];
        matrixTransformPoint(&resistPoints[i], &chassisPose, &resist);
        f32 bottom = modelGetResource((cAnimatedModel*)reinterpret_cast<cPhysicsObject*>(unit)->getModel())->mMin.y;
        sMatrix* pose = objectGetMatrix(unit);
        f32 keel = pose->mRow[3].y + bottom;
        // the wave height at the float
        waterHeight[i] = worldGetWaterLevel(getWorld());
        waterHeight[i] += 1.25f * waterParamsOf(this)->mBobPitchAmount * cameraCosFloat(sWaveTime * (0.006f * (0.2f * world.x)))
                          + 1.25f * waterParamsOf(this)->mBobRollAmount * cameraSinFloat(sWaveTime * (0.793f * (0.015f * (0.2f * world.z))));
        f32 ground = terrainHeightBelow(&world, 0);
        if (ground > worldGetInstance()->getSeabedHeight() + 0.001f && (ground > waterHeight[i] || ground > keel)) {
            // aground
            depth[i] = -1.0f;
            mAgroundFloatCount++;
            vec4Copy((sVector4*)&mFloatMoves[i], &gOrigin);
            vec4Copy((sVector4*)&mFloatPoints[i], &world);
        } else {
            assignVector((sVector4*)&mFloatMoves[i], vec3Sub(world, *(sVector4*)&mFloatPoints[i]));
            mFloatMoves[i].y = 0.0f;
            vec4Copy((sVector4*)&mFloatPoints[i], &world);
            depth[i] = waterHeight[i] - world.y;
            f32 shallow = mathMin(depth[i], 4.0f);
            shallow *= shallow;
            f32 immersion = shallow;
            immersion *= 0.25f;
            if (depth[i] > 0.0f) {
                f32 speed = vec3SquaredLength(&velocity);
                f32 liftScale = 1e-4f * waterParamsOf(this)->mSpeedLift;
                f32 speedLift = liftScale * speed;
                f32 force = waterParamsOf(this)->mBuoyancyForce;
                lift += immersion;
                f32 buoyancy = mathMin(immersion * (massScale / 2180.0f * force) + speedLift,
                                       5.0f);
                mpHandle->applyForceAtPoint(&world, &gAxisY, buoyancy);
                f32 resistance = waterParamsOf(this)->mWaterResistanceForce;
                if (!unitGetPlayer((cUnit*)unit)) {
                    // a computer's boat that is not turning
                    if (fabsf(unit->getSurfaceController()->getSpeed()) < 0.1f) {
                        resistance = (resistance >= 12.0f) ? resistance : 12.0f;
                    }
                }
                mpHandle->applyForceAtPoint(&resist, &flow,
                    immersion * ((0.00055f * (resistance * speedSq) + 0.01f) *
                                 (massScale / 2180.0f * waterParamsOf(this)->mWaterResistance4PointMix)));
                vec4Copy((sVector4*)&mFloatMoves[i], &gOrigin);
                vec4Copy((sVector4*)&mFloatPoints[i], &world);
            }
        }
        if (probeBeach) {
            sVector4& probe = probes[i];
            // the ground a little further out than the float
            sVector4 reach;
            vec4CopyByFloats(&reach, &floats[i]);
            if (speedSq > 1.0f) {
                reach.x *= sProbeReachFast;
                reach.z *= sProbeReachFast;
            } else {
                reach.x *= sProbeReachSlow;
                reach.z *= sProbeReachSlow;
            }
            matrixTransformPoint(&reach, &chassisPose, &probe);
            sProbeHitRoom hitRoom;
            probeHitInit(reinterpret_cast<cProbeHit*>(&hitRoom));
            reinterpret_cast<cProbeHit*>(&hitRoom)->setMask(3);
            probe.y = terrainHeightBelow(&probe, reinterpret_cast<cProbeHit*>(&hitRoom));
            probeNormalY[i] = probeHitGetNormal(reinterpret_cast<cProbeHit*>(&hitRoom))->y;
            if (probe.y <= worldGetInstance()->getSeabedHeight() || probe.y < worldGetWaterLevel(getWorld()) - 5.0f) {
                probe.y = 0.0f;
            }
            clearance[i] = 1.25f * waterParamsOf(this)->mBobRollAmount * cameraSinFloat(sWaveTime * (0.793f * (0.015f * (0.2f * probe.z))))
                           + (1.25f * waterParamsOf(this)->mBobPitchAmount * cameraCosFloat(sWaveTime * (0.006f * (0.2f * probe.x)))
                              + worldGetWaterLevel(getWorld()))
                           - probe.y;
            if (clearance[i] < sGroundClearance) {
                beached = true;
            }
        }
    }
    if (!beached && unit->getBeachState() == 2) {
        unit->setBeachState(0);
    }
    if (beached && mAgroundFloatCount < 4 && unit->getBeachState() == 0) {
        // push off the beach, away from the shallow probes
        sVector4 push;
        vec4CopyByFloats(&push, &gOrigin);
        for (u32 i = 0; i < 4; i++) {
            vec3AddInPlace(&push, &vec4ScaleInto(vec3Sub(probes[i], chassisPose.mRow[3]), clearance[i]));
        }
        push.y = 0.0f;
        vec3Normalize(&push);
        cWaterPhysics* params = waterParamsOf(this);
        f32 strength = (0.1f + params->mWaterResistanceForce) * (params->mAntiBeachingFactor * (massScale / 2180.0f));
        mpHandle->applyForceAtPoint(&vec3Add(chassisPose.mRow[3], *(const sVector4*)&surfaceVehiclePhysicsGetParams(physicsGetParams(this))->mCMOffset),
                                    &push, strength * bob);
    }

    // the movement controller's push
    sVector4 push;
    vec4CopyByFloats(&push, waterVehicleGetPush((cWaterVehicleController*)unit->getWaterController()));
    f32 pushLength = vec3Length(&push);
    if (pushLength > 0.0f) {
        vec3DivideInPlace(&push, pushLength);
        f32 force = pushLength * massScale;
        force *= 0.01f;
        mpHandle->applyForce(&push, force);
    }

    // the water resists the spin
    sVector4 spin;
    vec4CopyByFloats(&spin, mpHandle->getVec120());
    cWaterPhysics* params = waterParamsOf(this);
    assignVector(&spin, vec4ScaleInto(vec4ScaleInto(vec4ScaleInto(vec4Scale(spin, -(massScale / 2180.0f)),
                                                                  params->mAngularResistanceFactor),
                                                    1000.0f),
                                      lift));
    // and drags the hull below the centre
    sVector4 hull;
    __ct__8sVector4Fv(&hull);
    matrixTransformPoint(&makeAt(0.0f, -0.35f, 0.0f, 0.0f), &chassisPose, &hull);
    f32 mix = waterParamsOf(this)->mWaterResistance4PointMix;
    f32 hullMix = 1.0f - mix;                           // the four points take mix, the hull the rest
    f32 hullShare = massScale / 2180.0f * hullMix;
    mpHandle->applyForceAtPoint(&hull, &flow, lift * ((0.00055f * speedSq + 0.01f) * hullShare));
    mpHandle->applyTorque(&spin);

    // engine and rudder, while the stern is in the water and the boat upright
    f32 drive = mpUnit->getDriveInput();
    matrixTransformPoint(&makeAt(0.0f, waterParamsOf(this)->mBuoyancyForcePosHeight,
                                   -waterParamsOf(this)->mBuoyancyFloatBackwardsLength, 0.0f), &chassisPose, &enginePoint);
    sVector4 rudderPoint;
    __ct__8sVector4Fv(&rudderPoint);
    matrixTransformPoint(&makeAt(0.0f, waterParamsOf(this)->mRudderPosHeight,
                                   -waterParamsOf(this)->mBuoyancyFloatBackwardsLength, 0.0f), &chassisPose, &rudderPoint);
    sVector4 rudderForcePoint;
    __ct__8sVector4Fv(&rudderForcePoint);
    matrixTransformPoint(&makeAt(0.0f, waterParamsOf(this)->mRudderForcePosHeight,
                                   -waterParamsOf(this)->mBuoyancyFloatBackwardsLength, 0.0f), &chassisPose, &rudderForcePoint);
    sVector4 keelPoint;
    __ct__8sVector4Fv(&keelPoint);
    matrixTransformPoint(&makeAtZRef(0.0f, waterParamsOf(this)->mKeelForcePosHeight,
                                   waterParamsOf(this)->mKeelForcePosLength, 0.0f), &chassisPose, &keelPoint);
    if (rudderForcePoint.y < 0.5f * (waterHeight[2] + waterHeight[3]) && chassisPose.mRow[1].y > 0.9f) {
        f32 thrust = drive * (massScale / 2180.0f * waterParamsOf(this)->mEnginePower);
        if (drive < 0.0f) {
            thrust *= waterParamsOf(this)->mReversingModifier;
        }
        mpHandle->applyForceAtPoint(&enginePoint, &chassisPose.mRow[2], thrust);
        f32 rudder = speedSq;
        rudder *= 0.01f;
        rudder += waterParamsOf(this)->mRudderForceAtRest;
        f32 velocityForce = waterParamsOf(this)->mRudderForceVelocity;
        f32 share = massScale / 2180.0f * velocityForce;
        f32 force = -steer * share;
        mpHandle->applyForceAtPoint(&rudderPoint, &chassisPose.mRow[0], force * rudder);
    }

    // the keel against sliding sideways (the velocity in the actor's frame)
    sVector4 localVelocity;
    __ct__8sVector4Fv(&localVelocity);
    sMatrix inverse;
    __ct__10cMatrix4x4Fv(&inverse);
    matrixInvertRigid(&inverse, &chassisPose);
    matrixTransformDirection(&velocity, &inverse, &localVelocity);
    f32 side = localVelocity.x;
    if (unitGetPlayer((cUnit*)unit)) {
        f32 keelForce = waterParamsOf(this)->mKeelForceAmount;
        mpHandle->applyForceAtPoint(&keelPoint, &chassisPose.mRow[0], side * (lift * (0.0075f * (massScale / 2180.0f * keelForce))));
    } else {
        f32 keelForce = 10.0f * waterParamsOf(this)->mKeelForceAmount;
        mpHandle->applyForce(&chassisPose.mRow[0], side * (lift * (0.0075f * (massScale / 2180.0f * keelForce))));
    }

    // tipping: the righting authority runs down while the boat leans, and a negative one twists it back
    sVector4 righting;
    __ct__8sVector4Fv(&righting);
    sVector4 tiltRate;
    __ct__8sVector4Fv(&tiltRate);
    tiltRate.x = chassisPose.mRow[2].y - mPrevTilt.x;
    tiltRate.y = steer - mPrevTilt.y;
    tiltRate.z = chassisPose.mRow[0].y - mPrevTilt.z;
    tiltRate.w = 0.0f;
    vec4ScaleInPlace(&tiltRate, driverGetFrameRate());
    if (chassisPose.mRow[1].y < 0.97f) {
        mAuthority -= gameGetFrameTime();
        mAuthority = mathClamp(mAuthority, -16.0f, 0.0f);
    } else {
        mAuthority += gameGetFrameTime();
        mAuthority = mathClamp(mAuthority, -2.0f, 1.0f);
    }
    if (mAuthority < 0.0f) {
        righting.x = chassisPose.mRow[2].y * (massScale * (12.0f * mAuthority));
        righting.y = 0.0f;
        righting.z = chassisPose.mRow[0].y * (massScale * (12.0f * -mAuthority));
        righting.w = 0.0f;
        if (!((cPlainPhysHandle*)mpHandle)->getByteE00()) {
            mpHandle->applyLocalTorque(&righting);
        }
    }
    mPrevTilt.x = chassisPose.mRow[2].y;
    mPrevTilt.y = steer;
    mPrevTilt.z = chassisPose.mRow[0].y;

    // the recoil of a shot fired since the last step
    if ((mpHandle->hasBarrel() || mpHandle->hasTurret()) && mFlag64) {
        f32 recoil = 1.0f;
        if (((cPlainPhysHandle*)mpHandle)->getByteE00()) {
            recoil = 0.15f;
        }
        mpHandle->applyFireImpulse(2.0f * recoil * body->mFireImpulse);
        mFlag64 = 0;
    }
}

int cPhysHandle::hasTurret() {
    return mpSet->mCountB != 0;
}

int cPhysHandle::hasBarrel() {
    return mpSet->mCountC != 0;
}

sVector4* cPhysHandle::getVec120() {
    return &mAngularVelocity;
}

f32 cPhysicsObject::getDriveInput() {
    return reinterpret_cast<cSurfaceVehicle*>(this)->mThrottle;
}

f32 cWaterVehicle::getSubmerged() {
    return mSubmerged;
}

cSurfaceVehiclePhysics* cWaterVehicle::getPhysics() {
    return mpPhysics;
}

f32 cWaterVehicleBase::getDiveDepth() {
    return mDiveDepth;
}

cWaterVehicleBase* cWaterVehicle::getBase() {
    return mBase;
}

// the inverse of a rigid matrix: the rotation transposed (w 0), the translation turned back
void matrixInvertRigid(sMatrix* inverse, const sMatrix* m) {
    inverse->mRow[0].x = m->mRow[0].x;
    inverse->mRow[0].y = m->mRow[1].x;
    inverse->mRow[0].z = m->mRow[2].x;
    inverse->mRow[0].w = 0.0f;
    inverse->mRow[1].x = m->mRow[0].y;
    inverse->mRow[1].y = m->mRow[1].y;
    inverse->mRow[1].z = m->mRow[2].y;
    inverse->mRow[1].w = 0.0f;
    inverse->mRow[2].x = m->mRow[0].z;
    inverse->mRow[2].y = m->mRow[1].z;
    inverse->mRow[2].z = m->mRow[2].z;
    inverse->mRow[2].w = 0.0f;
    psXformDir(&inverse->mRow[3], &m->mRow[3], inverse);
    inverse->mRow[3].x = -inverse->mRow[3].x;
    inverse->mRow[3].y = -inverse->mRow[3].y;
    inverse->mRow[3].z = -inverse->mRow[3].z;
}

f32 cWorld::getSeabedHeight() {
    return mSeabedHeight;
}

// the height of the ground under a point
f32 terrainHeightBelow(const sVector4* point, cProbeHit* hit) {
    return getTerrainHeight(hit, point->x, point->z);
}

void cProbeHit::setMask(u8 mask) {
    mMask = mask;
}

void cWaterVehicle::setBeachState(u32 value) {
    mBeachState = value;
}

int cPlainPhysHandle::getByteE00() {
    return mbGroundContact;
}

// the base destructor, defined inline here so cWaterVehiclePhysicsBase's implicit destructor inlines it
inline cSurfaceVehiclePhysicsBase::~cSurfaceVehiclePhysicsBase() {
}
