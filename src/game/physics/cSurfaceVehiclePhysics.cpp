// Vehicle physics: the physics parameter classes (material, global parameters, surface vehicle and rigid-body
// parameters), the collision and movement code that uses them, and their reflection.
#include "game/cObject.h"
#include "game/cPhysicsMaterial.h"
#include "game/cPhysicsGlobalParams.h"
#include "game/cPhysicsGlobalParamSet.h"
#include "game/cPhysicsEngine.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cPhysicsObject.h"
#include "game/cBuildingImp.h"
#include "game/cUnit.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/physics_calls.h"
#include "game/cCamera.h"
#include "game/collision_tests.h"
#include "game/cCharacter.h"
#include "game/cSceneryCluster.h"
#include "game/cWaterVehicle.h"
#include "game/cWorld.h"
#include "game/cProbeHit.h"
#include "game/cGroundProbe.h"
#include "game/cGroundVehicle.h"
#include "game/cClassDescriptor.h"
#include "game/cSurfaceVehicle.h"
#include "game/net/cNetObjectMessage.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSInt32PropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cRunOverWarningMessage.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"
#include "MSL/cmath"
#include "game/cPickup.h"
#include "game/cAnimatedModel.h"
#include "game/scalar_ops.h"
#include "game/cPlayerAim.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cJoint.h"
#include "game/cModelInstance.h"
#include "game/cSurfaceVehicleSounds.h"
#include "game/cVehiclePhysHandle.h"
#include "game/cameraUpdate.h"
#include "game/net/cAirVehicleControlOrder.h"
#include "game/net/cSurfaceVehicleControlOrder.h"
#include "game/sPhysicsScene.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"

extern sPlayerManager* gPlayerControllers;  // player manager
extern sPhysicsScene* gPhysicsScene;  // physics scene
extern f32 gFrameTime;              // fixed time step (1/60)
extern f32 gFrameRate;              // physics steps per second (60)
extern u8 gTargetFps;               // physics substep count

// Keeps the loaded values in range: the slope limit is stored as its cosine.
// the unit's members through its real class (in the European version they move with cUnit)
static inline cSurfaceVehicle* surfaceOf(cPhysicsObject* unit) {
    return reinterpret_cast<cSurfaceVehicle*>(unit);
}

static inline f32 clampf(f32 value, f32 low, f32 high) {
    if (value > high) {
        value = high;
    }
    if (value - low < 0.0f) {
        value = low;
    }
    return value;
}

// The set that was loaded last is the one the game uses.
extern cPhysicsGlobalParamSet* gPhysicsGlobalParamSet;  // defined after the registrars

extern f32 gGravity;              // default gravity

// slots[i] through its byte offset
template <class T> static inline T& slotAt(T* slots, int i) {
    return *(T*)((u8*)slots + i * sizeof(T));
}

// The scene moved by i slots, then its first slot
static inline sEngineSlot& sceneSlot(sPhysicsScene* scene, int i) {
    return ((sPhysicsScene*)((u8*)scene + i * sizeof(sEngineSlot)))->mSlots[0];
}

static inline void setFromSet(cPhysicsEngine* engine, cPhysicsGlobalParamSet* set, int i) {
    sEngineParams params(9.81f, 0.001f, 0.0f);
    slotAt(set->mpEngineParams, i)->fillSceneTable(&params.mGravity);
    engine->setParams(params);
}

static inline void applyEngineParams(cPhysicsEngine* engine, cPhysicsGlobalParamSet* set, int i) {
    if (set) {
        setFromSet(engine, set, i);
    } else {
        sEngineParams params(gGravity, 0.01f, 1.0f / (0.5f * (f32)gTargetFps));
        engine->setParams(params);
    }
    engine->applyParams();
}

// value clamped into [lo, hi] through both differences, in place on a local copy
static inline void clampRef(f32& value, f32 lo, f32 hi) {
    f32 x = value;
    f32 d = 0.0f;
    d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    value = x;
}
// clampRef with the differences in two variables
static inline void clampRefSplit(f32& value, f32 lo, f32 hi) {
    f32 x = value;
    f32 over = 0.0f;
    f32 under = lo;
    over = hi - x;
    if (over < 0.0f) {
        x = hi;
    }
    under = x - under;
    if (under < 0.0f) {
        x = lo;
    }
    value = x;
}

// Length with the guard of the inline square root.
static inline f32 lengthOf(const sVector4& v) {
    return fastSqrt(psLengthSq3(&v));
}

// |a| + |b|.
static inline f32 absSum(f32 a, f32 b) { return __fabsf(b) + absf(a); }

// Inline helpers of the vector library.
static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    if (d < 0.0f) {
        a = b;
    }
    return a;
}

static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    if (d < 0.0f) {
        a = b;
    }
    return a;
}

// minf with the difference left in the caller's d
static inline f32 minfWithDifference(f32 a, f32 b, f32& d) {
    d = b - a;
    if (d < 0.0f) {
        a = b;
    }
    return a;
}

// xyz divided by a scalar; zero when the divisor is tiny (w kept).
static inline sVector4 dividedBy(const sVector4& v, f32 divisor) {
    sVector4 result(0.0f, 0.0f, 0.0f, v.w);
    if (divisor > 1e-6f) {
        f32 inverse = 1.0f / divisor;
        result.x = v.x * inverse;
        result.y = v.y * inverse;
        result.z = v.z * inverse;
    }
    return result;
}

// xyz divided by the length already computed; zero when it is tiny (w kept).
static inline sVector4 directionOf(const sVector4& v, f32 length) {
    sVector4 result;
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        result.x = v.x * inverse;
        result.y = v.y * inverse;
        result.z = v.z * inverse;
    } else {
        result.x = result.y = result.z = 0.0f;
    }
    result.w = v.w;
    return result;
}

// v seen from the frame of a matrix
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sMatrix inverse;
    invertRigid(inverse.mRow, frame.mRow);
    psXformDirWAfterHigh(out, &v, &inverse);
}

// invertRigid with the rows' w zeroed in one chained statement
static inline void invertRigidZeroW(sVector4* inverse, const sVector4* m) {
    inverse[0].x = m[0].x;
    inverse[0].y = m[1].x;
    inverse[0].z = m[2].x;
    inverse[1].x = m[0].y;
    inverse[1].y = m[1].y;
    inverse[1].z = m[2].y;
    inverse[2].x = m[0].z;
    inverse[2].y = m[1].z;
    inverse[2].z = m[2].z;
    inverse[0].w = inverse[1].w = inverse[2].w = 0.0f;
    psXformDirWAfterHigh(&inverse[3], &m[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
}

// toFrameOf for getCornerImpulse's normal
static inline void normalToFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sMatrix inverse;
    invertRigidZeroW(inverse.mRow, frame.mRow);
    psXformDirWAfterHighZLast(out, &v, &inverse);
}

// toFrameOf with psXformDir3 (w left to the caller)
static inline void dir3ToFrameOf(sVector4* out, const sVector4* v, const sMatrix* frame) {
    sMatrix inverse;
    invertRigid(inverse.mRow, frame->mRow);
    psXformDir3(out, v, &inverse);
}

// Cross product a x b into out (w of a)
static inline void crossInto(sVector4* out, const sVector4& a, const sVector4& b) {
    out->x = a.y * b.z - a.z * b.y;
    out->y = a.z * b.x - a.x * b.z;
    out->z = a.x * b.y - a.y * b.x;
    out->w = a.w;
}

// A contact of one corner of the unit's bounding box with the ground (probeCorners).
struct sCornerHit {
  sVector4 mForce;                   // the ground normal scaled by the contact impulse
  sVector4 mOffset;                  // the corner relative to the box centre (local)
  u8 mHit;
  f32 mDepth;                        // how far the corner is below the ground
};

static inline sVector4 turnedBy(const sVector4& v, const sMatrix& m) {
    sVector4 t;
    psXformDir(&t, &v, &m);
    return t;
}

extern "C" const cClassDescriptor* surfaceVehicleGetClassDescriptor();  // &cSurfaceVehicle::sClass

// Singletons the controller code reads.
extern void* gGameFrame;

extern "C" const cClassDescriptor* characterGetClassDescriptor();    // &cCharacter::sClass
extern "C" sVector4* modelGetBoundingSphere(sCollisionShape* shape);
extern "C" sShapeBody* modelGetResource(sCollisionShape* shape);     // shape->mpBody
extern "C" u32 modelGetShapeFlags(sCollisionShape* shape);           // shape->mFlags
class cMatrix4x4;
extern sU8Color kColourByteRed;                                        // the debug colours of the run-over test
extern sU8Color kColourByteGreen;

// Room for a sContact that contactRecordConstruct constructs
struct sContactSpace {
    u32 mWords[sizeof(sContact) / 4];
    sContact* construct() {
        sContact* contact = reinterpret_cast<sContact*>(this);
        contactRecordConstruct(contact);
        return contact;
    }
};

extern f32 gGameTime;

// The unit the physics drives, read through a const object
static inline cPhysicsObject* unitOf(const cSurfaceVehiclePhysics* physics) { return physics->mpUnit; }

// the transform through a getter
static inline sMatrix* transformOf(cPhysicsObject* unit) { return reinterpret_cast<sMatrix*>(&unit->mRight); }

// clampByOd with its two differences in two variables
static inline f32 clampByOd2(f32 x, f32 lo, f32 hi) {
    f32 d;
    f32 e;
    f32 r;
    d = hi - x;
    if (d >= 0.0f) {
        r = x;
    } else {
        r = hi;
    }
    e = r - lo;
    if (e < 0.0f) {
        r = lo;
    }
    return r;
}

// the probe's aim in its untyped space
static inline sVector4* aimIn(sGroundProbeSpace* space) {
    return reinterpret_cast<sVector4*>(&space->mWords[4]);
}

// cPhysicsMaterial reflection
REFLECT_REGISTER_PROPERTY(cPhysicsMaterial)
REFLECT_SAVE(cPhysicsMaterial)
REFLECT_CREATE(cPhysicsMaterial)
REFLECT_ISKINDOF(cPhysicsMaterial, cEntity)

REFLECT_RESOLVE(cPhysicsMaterial, cEntity)
REFLECT_GET_CLASS(cPhysicsMaterial)
REFLECT_PROPERTIES(cPhysicsMaterial, cEntity)

// cPhysicsGlobalParams reflection
REFLECT_REGISTER_PROPERTY(cPhysicsGlobalParams)
REFLECT_SAVE(cPhysicsGlobalParams)
REFLECT_CREATE(cPhysicsGlobalParams)
REFLECT_ISKINDOF(cPhysicsGlobalParams, cEntity)

REFLECT_RESOLVE(cPhysicsGlobalParams, cEntity)
REFLECT_GET_CLASS(cPhysicsGlobalParams)
REFLECT_PROPERTIES(cPhysicsGlobalParams, cEntity)

// cPhysicsGlobalParamSet reflection
REFLECT_REGISTER_PROPERTY(cPhysicsGlobalParamSet)
REFLECT_SAVE(cPhysicsGlobalParamSet)
REFLECT_CREATE(cPhysicsGlobalParamSet)
REFLECT_ISKINDOF(cPhysicsGlobalParamSet, cEntity)

REFLECT_RESOLVE(cPhysicsGlobalParamSet, cEntity)
REFLECT_GET_CLASS(cPhysicsGlobalParamSet)
REFLECT_PROPERTIES(cPhysicsGlobalParamSet, cEntity)

// cSurfaceVehiclePhysicsBase reflection
REFLECT_SUPER_RESOLVE(cSurfaceVehiclePhysicsBase)

REFLECT_REGISTER_PROPERTY(cSurfaceVehiclePhysicsBase)
REFLECT_SUPER_PROPERTIES(cSurfaceVehiclePhysicsBase)
REFLECT_SAVE(cSurfaceVehiclePhysicsBase)
REFLECT_CREATE(cSurfaceVehiclePhysicsBase)
REFLECT_ISKINDOF(cSurfaceVehiclePhysicsBase, cEntity)

REFLECT_RESOLVE(cSurfaceVehiclePhysicsBase, cEntity)
REFLECT_GET_CLASS(cSurfaceVehiclePhysicsBase)
REFLECT_PROPERTIES(cSurfaceVehiclePhysicsBase, cEntity)

// cReflectedPhysicsParams reflection
REFLECT_REGISTER_PROPERTY(cReflectedPhysicsParams)
REFLECT_SAVE(cReflectedPhysicsParams)
REFLECT_CREATE(cReflectedPhysicsParams)
REFLECT_ISKINDOF(cReflectedPhysicsParams, cEntity)

REFLECT_RESOLVE(cReflectedPhysicsParams, cEntity)
REFLECT_GET_CLASS(cReflectedPhysicsParams)
REFLECT_PROPERTIES(cReflectedPhysicsParams, cEntity)

cReflectedPhysicsParams::cReflectedPhysicsParams() {
    mRevision = 0;
    mMaterialIndex = -1;
    mTurnRate = 1.0f;
    mSmallAngleTurnRate = 0.0f;
    mSmallAngle = 0.0f;
    mTurnDamp = 0.1f;
    mTurretMass = 50.0f;
    mChassisMass = 250.0f;
    mBarrelMass = 10.0f;
    mWheelMass = 5.0f;
    mTurnSpeedDeductionGradient = 0.5f;
    mTurnGenMiniumAngle = 0.03f;
    mUseGeomInertia = 0;
    mInertiaBox.x = 2.0f;
    mInertiaBox.y = 1.0f;
    mInertiaBox.z = 3.0f;
    mInertiaBox.w = 0.0f;
    mCMOffset.x = 0.0f;
    mCMOffset.y = 0.5f;
    mCMOffset.z = 0.0f;
    mCMOffset.w = 0.0f;
    mSteeringMode = 0;
    mMaxTotalTorque = 1.0f;
    mSuspensionSpringStiffness = 10.0f;
    mSuspensionSpringDamping = 5.0f;
    mSuspensionSpringTravel = 0.0f;
    mSuspensionStopBounce = 0.75f;
    mFriction = 3.0f;
    mLongSlip = 0.0f;
    mLatSlip = 1.0f;
    mEnableRighting = 0;
    mRightingForce = 0.0f;
    mAntiRoll = 0.0f;
    mAntiPitch = 0.0f;
    mFireImpulse = 2.0f;
    mBlastForceModifier = 1.0f;
    mSolverAccuracy = 4;
    mSideSlideGripFactor = 0.05f;
    mTrackLinkSize = 0.42f;
    mTrackThickness = 0.2f;
}

int cReflectedPhysicsParams::getPool() {
    return 0;
}

void cReflectedPhysicsParams::endCreate() {}
// keeps the loaded values in range
void cReflectedPhysicsParams::onLevelLoaded() {
    clampRef(mTurnRate, 0.0f, 4.0f);
    clampRef(mTurretMass, 1.0f, 600.0f);
    clampRefSplit(mChassisMass, 1.0f, 3000.0f);
    clampRefSplit(mBarrelMass, 1.0f, 150.0f);
    clampRefSplit(mWheelMass, 1.0f, 60.0f);
    clampRefSplit(mMaxTotalTorque, 0.0f, 4.0f);
    clampRefSplit(mFriction, 0.0f, 100.0f);
    clampRefSplit(mLongSlip, 0.0f, 10.0f);
    clampRefSplit(mLatSlip, 0.0f, 10.0f);
    clampRefSplit(mRightingForce, 0.0f, 100.0f);
    clampRefSplit(mAntiRoll, 0.0f, 100.0f);
    clampRefSplit(mAntiPitch, 0.0f, 100.0f);
    clampRefSplit(mFireImpulse, 0.0f, 200.0f);
    clampRefSplit(mTrackLinkSize, 0.0f, 1.0f);
    clampRefSplit(mTrackThickness, 0.0f, 1.0f);
    clampRefSplit(mBlastForceModifier, 0.0f, 10.0f);
    f32 limit = 10.0f;
    if (mInertiaBox.x > limit || mInertiaBox.x < -limit || mInertiaBox.y > limit || mInertiaBox.y < -limit
        || mInertiaBox.z > limit || mInertiaBox.z < -limit) {
        mInertiaBox.x = 4.0f;
        mInertiaBox.y = 2.0f;
        mInertiaBox.z = 6.0f;
        mInertiaBox.w = 0.0f;
    }
    if (mCMOffset.x > limit || mCMOffset.x < -limit || mCMOffset.y > limit || mCMOffset.y < -limit
        || mCMOffset.z > limit || mCMOffset.z < -limit) {
        mCMOffset.x = 0.0f;
        mCMOffset.y = 1.0f;
        mCMOffset.z = 0.0f;
        mCMOffset.w = 0.0f;
    }
    mRevision++;
}

void cReflectedPhysicsParams::onPropertyChanged(const cFxString& name, int index) {
    mRevision++;
}

cSurfaceVehiclePhysicsBase::cSurfaceVehiclePhysicsBase() {
    collisionMass = 25.0f;
    buoyancy = 0.0f;
    driveAccln = 16.0f;
    brakingAccln = 1.66f;
    maxSlope = 0.0f;
    attackSpeed = 25.0f;
    reverseSpeed = 5.0f;
    swimSpeed = 1.66f;
    patrolSpeed = 10.0f;
    velDamping = 0.00083f;
    lateralVelDamping = 0.01666f;
    speedBleedFactor = 0.6f;
    maxTurnRate = 1.04719f;
    turnAccln = 0.0349f;
    turnDamping = 0.1f;
    minSpeedToTurn = 0.0f;
    maxAngleWithGround = 0.78539f;
    maxRoll = 0.0f;
    maxRollRate = 0.0f;
    Drag = 0.15f;
    AngDrag = 3.0f;
    BrakeCoeff = 1.0f;
    MomentOfInertia = 300.0f;
    controlEngineScale = 0.0f;
    controlEngineDamping = 0.0f;
    controlEngineError = 0.0f;
    mBlockedSphereScale = 1.2f;
    mPhysicsParams = 0;
}

int cSurfaceVehiclePhysicsBase::getPool() {
    return 0;
}

void cSurfaceVehiclePhysicsBase::endCreate() {}

void cSurfaceVehiclePhysicsBase::onLevelLoaded() {
    buoyancy = clampInPlace(buoyancy, 0.0f, 1.0f);
    maxSlope = clampInPlace(maxSlope, 0.17453292f, 1.5707964f);    // 10 to 90 degrees
    maxSlope = cos(maxSlope);
    if (MomentOfInertia <= 0.0f) {
        MomentOfInertia = 10.0f;
    }
    BrakeCoeff = clampInPlace(BrakeCoeff, 0.0f, 1.0f);
}

cSurfaceVehiclePhysics::cSurfaceVehiclePhysics(cSurfaceVehiclePhysicsBase* params, int handle) {
    mFlagA8 = 0;
    mpParams = params;
    mState = 0;
    mFlag1C = 0;
    mpHandle = 0;
    psCopyVec4(&mPrevAngles, &gOrigin);
    psCopyVec4(&mPrevVelocity, &gOrigin);
    psCopyVec4(&mPrevSpin, &gOrigin);
    psCopyVec4(&mPrevTilt, &gOrigin);
    mAuthority = 0.0f;
    mFlag64 = 0;
    mResetRotation = 0.0f;
    mYaw = 0.0f;
    mTrackSpeedA = 0.0f;
    mTrackSpeedB = 0.0f;
    mTargetSpeedA = 0.0f;
    mTargetSpeedB = 0.0f;
    mWheelAngle = 0.0f;
    mTotalMass = params->mPhysicsParams->mChassisMass + params->mPhysicsParams->mTurretMass +
                 params->mPhysicsParams->mBarrelMass;
    mTorqueA = params->mPhysicsParams->mMaxTotalTorque / 2.0f;
    mTorqueB = params->mPhysicsParams->mMaxTotalTorque / 2.0f;
    mHasSteering = params->mPhysicsParams->mSteeringMode != 0;
    mHeadingTarget = 0.0f;
    mTurretTarget = 0.0f;
    mBarrelTarget = -0.2f;
    mFlag9C = 0;
    mFlag9D = 0;
    mFlagB0 = 0;
    mFlagB1 = 0;
    mFireRecoilTimer = 0.0f;
    mHandle = handle;
}

// Flag helpers of the unit classes (mFlags5F4).
void cPhysicsObject::clearFlags5F4(u32 mask) {
    surfaceOf(this)->mFlags5F4 &= ~mask;
}

u32 cPhysicsObject::getFlags5F4() {
    return surfaceOf(this)->mFlags5F4;
}

cSurfaceVehiclePhysics::~cSurfaceVehiclePhysics() {}

cSurfaceVehiclePhysicsBase* cSurfaceVehiclePhysics::getParams() {
    return mpParams;
}

void cSurfaceVehiclePhysics::attach(cPhysicsObject* unit) {
    mpUnit = unit;
    mFlagA8 = 1;
    mpHandle = 0;
    mFlag1C = 0;
    mState = 0;
}

// A random tumble: the unit is thrown up and spun, as when it is hit by a big blast.
void cSurfaceVehiclePhysics::tumble() {
    sVector4 spin = mpUnit->mAngularVelocity;
    f32 sideways = 10.0f + randomFloatBelow(10.0f);
    f32 forward = 20.0f + randomFloatBelow(10.0f);
    sVector4 impulse(forward, 0.0f, sideways, 1.0f);
    spin.z = 1.0471976f + randomFloatBelow(0.5235988f);
    spin.x = 0.7f * spin.z + randomFloatBelow(0.3f * spin.z);
    spin.y = 0.2f * spin.z + randomFloatBelow(0.2f * spin.z);
    spin.z = -spin.z;
    if (mpUnit->getSurfaceController()->mSteer364 < 0.0f) {
        impulse.x = -impulse.x;
        spin.z = -spin.z;
    }
    if (mpUnit->getSurfaceController()->mSteer368 < 0.0f) {
        impulse.z = -impulse.z;
    }
    if (impulse.x * impulse.z > 0.0f) {
        spin.y = -spin.y;
    }
    psCopyVec4HiFirst(&mpUnit->mLocalVelocity, &impulse);
    unitSetAngularVelocity(mpUnit, &spin);
    sTransform* transform = mpUnit->getBody();
    sVector4 velocity;
    psXformDir3(&velocity, &mpUnit->mLocalVelocity, &transform->mMatrix);
    velocity.w = mpUnit->mLocalVelocity.w;
    velocity.y += 20.0f + randomFloatBelow(10.0f);
    unitSetVelocity(mpUnit, &velocity);
    surfaceOf(mpUnit)->mFlags5F4 |= 0x08000000;
}

// Tests the eight corners of the unit's bounding box against the ground: every corner under the ground gets a push
// out (its impulse along the ground normal), and the unit is lifted by the deepest one. Returns the corners that
// touch or are within 2 units above the ground.
// The velocity is taken into the unit's frame.
u32 cSurfaceVehiclePhysics::probeCorners() {
    int j;
    int i;
    int touching;
    int near;
    cGroundProbe probe;
    sTransform* transform = mpUnit->getBody();
    sCollisionShape* shape = mpUnit->mpShape;
    if (shape && shape->mSolid && shape->mSolid->mpInfo) {
        sContactInfo* box = shape->mSolid->mpInfo;
        sVector4 centre;
        psCopyVec4(&centre, &psScale4(psAdd3(box->mBox.mMin, box->mBox.mMax), 0.5f));
        const sVector4* velocity = mpUnit->getVelocity();
        sVector4 corner;
        sVector4 world;
        sVector4 offset;
        sVector4 localVelocity;                                               // the unit's velocity in its own frame
        toFrameOf(&localVelocity, *velocity, transform->mMatrix);
        psCopyVec4(&mpUnit->mLocalVelocity, &localVelocity);
        sCornerHit corners[8];
        touching = 0;
        near = 0;
        for (i = 0; i < 8; i++) {
            corners[i].mHit = 0;
            corner.x = (i & 1) ? box->mBox.mMin.x : box->mBox.mMax.x;
            corner.y = (i & 2) ? box->mBox.mMin.y : box->mBox.mMax.y;
            corner.z = (i & 4) ? box->mBox.mMin.z : box->mBox.mMax.z;
            psXformPoint(&world, &corner, &transform->mMatrix);
            psCopyVec4(&probe.mStart, &world);
            probe.trace(reinterpret_cast<cWorldObject*>(mpUnit));       // the unit is a cWorldObject
            probe.mStart.y = maxByDifference(probe.mStart.y, 0.0f);
            if (world.y <= probe.mStart.y) {
                psCopyVec4Pairs(offset, &psSub3(corner, centre));
                f32 impulse = getCornerImpulse(&probe.mAim, &offset);
                corners[i].mHit = 1;
                f32 depth;
                psCopyVec4(&corners[i].mForce, &psScale4Difference(probe.mAim, impulse, &probe.mStart.y, &world.y, depth));
                psCopyVec4HiSplit(&corners[i].mOffset, &offset);
                corners[i].mDepth = depth;
                touching++;
            } else if (world.y < probe.mStart.y + 2.0f) {
                near++;
            }
        }
        f32 deepest = 0.0f;
        for (j = 0; j < 8; j++) {
            sCornerHit& hit = corners[j];
            if (hit.mHit) {
                applyCornerImpulse(&hit.mForce, &hit.mOffset);
                if (hit.mDepth > deepest) {
                    deepest = hit.mDepth;
                }
            }
        }
        if (deepest > 0.0f) {
            transform->mMatrix.mRow[3].y += deepest;
        }
        return touching + near;
    }
    return 0;
}

// Adds a (symmetric) product of two vectors, scaled down, to the unit's spin.
void cSurfaceVehiclePhysics::addAngularImpulse(sVector4* a, sVector4* b) {
    sVector4 product;
    product.x = (f32)-(f64)(a->y * b->z) - a->z * b->y;
    product.y = a->z * b->x;
    product.y += a->x * b->z;
    product.z = a->x * b->y + a->y * b->x;
    f32 divisor = 10000.0f;
    sVector4 kept;
    sVector4 scaled;
    if (divisor > 1e-6f) {
        f32 inverse = 1.0f / divisor;
        scaled.x = product.x * inverse;
        scaled.y = product.y * inverse;
        scaled.z = product.z * inverse;
    } else {
        scaled.x = scaled.y = scaled.z = 0.0f;
    }
    scaled.w = product.w;
    psCopyVec4(&kept, &scaled);
    sVector4 spin = psAdd3(mpUnit->mAngularVelocity, scaled);
    unitSetAngularVelocity(mpUnit, &spin);
}

// The impulse that stops a box corner of the unit from sinking along the ground normal: the closing speed of the corner
// (the unit's velocity plus its spin about the corner offset, in the unit's frame), with restitution 0.5, over the
// inverse mass plus the rotational term. Zero when the corner is moving away.
f32 cSurfaceVehiclePhysics::getCornerImpulse(const sVector4* normal, const sVector4* offset) {
    f32 closing;
    f32 impulse = 0.0f;
    sVector4 localNormal;
    sVector4 lever;
    sVector4 torque;
    normalToFrameOf(&localNormal, *normal, mpUnit->getBody()->mMatrix);
    cPhysicsObject* unit = mpUnit;
    crossInto(&torque, unit->mAngularVelocity, *offset);
    sVector4 cornerVelocity = psAdd3SplitA(unit->mLocalVelocity, torque);
    closing = -psDot3(&cornerVelocity, &localNormal);
    if (closing > 0.0f) {
        crossInto(&torque, *offset, localNormal);
        f32 divisor = 10000.0f;
        if (divisor > 1e-6f) {
            f32 scale = 1.0f / divisor;
            torque.x *= scale;
            torque.y *= scale;
            torque.z *= scale;
        } else {
            torque.x = torque.y = torque.z = 0.0f;
        }
        crossInto(&lever, torque, *offset);
        f32 mass = maxf(getTotalMass(), 100.0f);
        f32 d;
        mass = minfWithDifference(mass, 10.0f, d);  // at least 100, then at most 10: the mass is always 10
        f32 rotational = psDot3BzEarly(&localNormal, &lever);
        impulse = (1.5f * closing) / (1.0f / mass + rotational);
    }
    return impulse;
}

// Flight of a tumbling unit (thrown by tumble(), flag 0x08000000): gravity and the move while it is in the air, the
// corner contacts with the ground, friction and spin damping while it touches, and the turn about the centre of its
// bounding box. It lies still (flag 0x20000000) once it is touching with three corners and barely moving; the timer
// stops the unit when it runs out.
void cSurfaceVehiclePhysics::updateTumble() {
    sCollisionShape* shape = mpUnit->mpShape;
    if (shape && shape->mSolid && shape->mSolid->mpInfo) {
        sVector4 centre;
        __ct__8sVector4Fv(&centre);
        sVector4 centreBefore;
        __ct__8sVector4Fv(&centreBefore);
        sVector4 centreAfter;
        __ct__8sVector4Fv(&centreAfter);
        u32 contacts = 0;
        sGroundProbeSpace probeSpace;
        probeSpace.construct();
        sVector4 falling;
        sVector4 velocity;
        reinterpret_cast<cGroundProbe*>(&probeSpace)->trace(reinterpret_cast<cWorldObject*>(mpUnit));       // the unit is a cWorldObject
        if (reinterpret_cast<cGroundProbe*>(&probeSpace)->mStart.y < 0.0f) {
            mpUnit->clearFlags5F4(0x04000000);
            return;
        }
        if ((mpUnit->getFlags5F4() & 0x20000000) == 0) {
            vec4CopyByFloats(&falling, mpUnit->getVec248());
            falling.y += physicsGetGravityStep();
            unitSetVelocity(mpUnit, &falling);
            f32 step = gameGetFrameTime();
            sVector4 move = vec4ScaleInto(*mpUnit->getVelocity(), step);
            vec3AddInPlace(&objectGetMatrix(mpUnit->getBody())->mRow[3], &move);
            contacts = probeCorners();
            unitSetSpeed(mpUnit, vec3Length(mpUnit->getVelocity()));
            if (contacts > 2) {
                if (vec3SquaredLength(unitGetAngularVelocity(mpUnit)) < 0.004363323f) {         // barely turning
                    sVector4 down = vectorNegate3(reinterpret_cast<cGroundProbe*>(&probeSpace)->mAim);
                    f32 speedDown = vec3Dot(mpUnit->getVelocity(), &down);
                    if (speedDown > 0.0f) {
                        if (unitGetSpeed(mpUnit) - speedDown < 0.5f) {        // moving along the ground only
                            unitSetFlagBits(mpUnit, 0x20000000);
                            unitSetVelocity(mpUnit, &gOrigin);
                            unitSetAngularVelocity(mpUnit, &gOrigin);
                        }
                    }
                }
            }
        }
        f32 spinSpeed = vec3Length(unitGetAngularVelocity(mpUnit));
        if (spinSpeed > 6.2831855f) {                 // at most one turn per second
            sVector4 limited = vec4ScaleInto(*unitGetAngularVelocity(mpUnit), 6.2831855f / spinSpeed);
            unitSetAngularVelocity(mpUnit, &limited);
        }
        vec4CopyByFloats(&velocity, mpUnit->getVec248());
        if (contacts != 0) {
            // every contact damps the spin and the velocity a little
            sVector4 damped = vec4ScaleInto(*unitGetAngularVelocity(mpUnit), 0.98f - 0.01f * contacts);
            unitSetAngularVelocity(mpUnit, &damped);
            vec4ScaleInPlace(&velocity, 0.96f - 0.01f * contacts);
            f32 intoGround = vec3Dot(aimIn(&probeSpace), &velocity);
            sVector4 normalPart = vec4Scale(*(aimIn(&probeSpace)), intoGround);
            vec3SubInPlace(&velocity, &normalPart);
            f32 slide = vec3Length(&velocity);
            f32 friction = 40.0f * gameGetFrameTime();
            if (friction >= slide) {
                vec4Copy(&velocity, &gOrigin);
            } else {
                vec4ScaleInPlace(&velocity, 1.0f - friction / slide);
            }
            intoGround = mathMin(intoGround, 120.0f);
            if (contacts > 2) {
                intoGround = mathMax(intoGround, 0.0f);
            }
            sVector4 kept = vec4Scale(*(aimIn(&probeSpace)), intoGround);
            vec3AddInPlace(&velocity, &kept);
        } else {
            vec4ScaleInPlace(&velocity, 0.98f);
        }
        unitSetVelocity(mpUnit, &velocity);
        // turn about the centre of the bounding box
        sBounds* box = &mpUnit->mpShape->mSolid->mpInfo->mBox;
        vec4Copy(&centre, &vec4ScaleInto(vec3Add(box->mMin, box->mMax), 0.5f));
        matrixTransformDirection(&centre, objectGetMatrix(mpUnit->getBody()), &centreBefore);
        matrixRotateY(objectGetMatrix(mpUnit->getBody()), unitGetAngularVelocity(mpUnit)->y * gameGetFrameTime());
        matrixRotateX(objectGetMatrix(mpUnit->getBody()), unitGetAngularVelocity(mpUnit)->x * gameGetFrameTime());
        matrixRotateZ(objectGetMatrix(mpUnit->getBody()), unitGetAngularVelocity(mpUnit)->z * gameGetFrameTime());
        matrixTransformDirection(&centre, objectGetMatrix(mpUnit->getBody()), &centreAfter);
        vec3SubInPlace(&objectGetMatrix(mpUnit->getBody())->mRow[3], &vec3Sub(centreAfter, centreBefore));
        objectGetMatrix(mpUnit->getBody())->mRow[3].w = 1.0f;
        unitSetSpeed(mpUnit, vec3Length(mpUnit->getVelocity()));
    }
    reinterpret_cast<cSurfaceVehicle*>(mpUnit)->mWreckTimer -= gameGetFrameTime();
    if (reinterpret_cast<cSurfaceVehicle*>(mpUnit)->mWreckTimer < 0.0f) {
        steerSettleAfterTumble(mpUnit->getSurfaceController());
    }
}

// Applies a push at a box corner: the world force changes the velocity (by force / mass), and its local form turns the unit.
void cSurfaceVehiclePhysics::applyCornerImpulse(sVector4* force, sVector4* offset) {
    sVector4 torque;
    sVector4 push = *force;
    sVector4 arm = *offset;
    // forces and offsets below 0.01 count as zero
    float absPushX = absf(push.x);
    if (absPushX < 0.01f) {
        push.x = 0.0f;
    }
    if (absf(push.y) < 0.01f) {
        push.y = 0.0f;
    }
    if (absf(push.z) < 0.01f) {
        push.z = 0.0f;
    }
    if (absf(arm.x) < 0.01f) {
        arm.x = 0.0f;
    }
    if (absf(arm.y) < 0.01f) {
        arm.y = 0.0f;
    }
    if (absf(arm.z) < 0.01f) {
        arm.z = 0.0f;
    }
    f32 d;
    f32 mass = maxByDifference(getTotalMass(), 100.0f);
    mass = minfWithDifference(mass, 10.0f, d);  // at least 100, then at most 10: the mass is always 10
    sVector4 velocity = psAdd3(mpUnit->mVec248, psScale4XyFirst(push, 1.0f / mass));
    unitSetVelocity(mpUnit, &velocity);
    dir3ToFrameOf(&torque, &push, &mpUnit->getBody()->mMatrix);
    torque.w = push.w;
    f32 divisor = 4.0f;
    if (divisor > 1e-6f) {
        f32 scale = 1.0f / divisor;
        torque.x *= scale;
        torque.y *= scale;
        torque.z *= scale;
    } else {
        torque.x = torque.y = torque.z = 0.0f;
    }
    addAngularImpulse(&torque, &arm);
}

// The vehicle is bumped: push along `normal`, stronger the faster the unit closes in on `velocity` (5 .. 500).
void cSurfaceVehiclePhysics::applyBump(const sVector4* normal, const sVector4* velocity, f32 strength) {
    f32 size;
    sVector4 direction;
    sVector4 lifted;
    sVector4 relative = psSub3(*mpUnit->getVelocity(), *velocity);
    psCopyVec4(&direction, &relative);
    f32 speed = lengthOf(direction);
    direction.w = speed;
    if (speed > 0.0f) {
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
    }
    f32 alignment = psDot3(&direction, normal) - 1.1f;
    f32 alignmentSq = alignment * alignment;
    f32 magnitude = alignmentSq * speed;
    f32 sign = magnitude >= 0.0f ? 1.0f : -1.0f;
    size = absf(magnitude);
    if (size < 5.0f) {
        magnitude = 5.0f * sign;
    } else if (size > 500.0f) {
        magnitude = 500.0f * sign;
    }
    sVector4 delta = psScale4XyFirst(*normal, magnitude * strength);
    psCopyVec4(&lifted, &delta);
    lifted.w = 1.0f;
    f32 dt = gFrameTime;
    sVector4 newVelocity = psAdd3(mpUnit->mVec248, psScale4(lifted, dt));
    unitSetVelocity(mpUnit, &newVelocity);
}

// An impact at `point`: the other body's mass share pushes the unit away from the point.
void cSurfaceVehiclePhysics::receiveImpulse(const sVector4* point, f32 mass, const sVector4* velocity) {
    if ((surfaceOf(mpUnit)->mFlags5F4 & 0x01000000) == 0) {
        const sVector4& centre = mpUnit->mpShape->mSphere;
        sVector4 direction;
        sVector4 offset = psSub3(centre, *point);
        psCopyVec4(&direction, &offset);
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
        if ((mpUnit->mFlags2EC & 0x180) == 0) {
            applyBump(&direction, velocity, mass / (mass + getParams()->collisionMass));
        }
    }
}

cPhysicsObject* cSurfaceVehiclePhysics::getUnit() {
    return mpUnit;
}

// Class descriptors the collision code tests against.

cClassDescriptor* getGroundVehicleClass() {
    return &cGroundVehicle::sClass;
}

cClassDescriptor* getWaterVehicleClass() {
    return &cWaterVehicle::sClass;
}

cPhysHandle* cSurfaceVehiclePhysics::getField18() {
    return mpHandle;
}

cClassDescriptor* pickupClassDescriptor() {
    return &cPickup::sClass;
}

int cPhysicsObject::getControllerFlag() {
    return getPhysicsController()->mFlag1C;
}

// Pushes the unit: its velocity changes by direction * scale / collision mass for one time step.
void cSurfaceVehiclePhysics::applyForce(int, int, f32 scale, const sVector4* direction) {
    if ((mpUnit->mFlags2EC & 0x180) == 0) {
        sVector4 velocity;
        f32 mass = getParams()->collisionMass;
        sVector4 acceleration;
        sVector4 change = directionOf(psScale4XyFirst(*direction, scale), mass);
        psCopyVec4(&acceleration, &change);
        psCopyVec4Pairs(velocity, &mpUnit->mVec248);
        addVec3To(&velocity, psScale4(acceleration, gFrameTime));
        unitSetVelocity(unitOf(this), &velocity);
    }
}

// The blast of an explosion pushes the physics body (scaled by the vehicle's blast force modifier).
void cSurfaceVehiclePhysics::applyBlast(const sVector4* blast, f32 strength) {
    if (mFlag1C) {
        cSurfaceVehiclePhysicsBase* params = getParams();
        mpHandle->applyForce(blast, strength * params->mPhysicsParams->mBlastForceModifier);
    }
}

// Called for a shape the unit touches: hurts what it rams, reports the contact; false when it blocks.
bool shapeHitCallback(cPhysicsObject* target, cPhysicsObject* unit) {
    cCollisionComponent* component = target->getRenderable();
    if (target->isKindOf(&cCharacter::sClass)) {
        return false;
    }
    if (component != 0) {
        sCollisionShape* shape = component->getShape();
        if (shape != 0) {
            u32 flags = shape->mFlags;
            if ((flags & 0x01000000) && objectIsLive(reinterpret_cast<cObject*>(target)) && target->isCrushableBy(unit)) {
                unit->getPhysicsController()->applyImpactDamage(unit, target, 7, 30, 50);
            }
            if (flags & 8) {
                return false;
            }
            if (target->getMaterial() != 0) {
                surfaceVehiclePlayCollisionImpact(unit, target, &unit->mRight);
            }
        }
    }
    return true;
}

// Called by the world for every shape that touches the unit's sphere: true goes on, false stops with mBlocked set.
bool hitCallback(sVector4* hitSphere, void* user) {
    cSurfaceVehiclePhysics* controller = static_cast<cSurfaceVehiclePhysics*>(user);
    cPhysicsObject* unit = controller->mpUnit;
    sCollisionShape* hitShape = reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(hitSphere) - 0x50);   // the engine passes shape->mSphere
    sCollisionShape* shape = unit->mpShape;
    if (shape == hitShape) {
        return true;
    }
    cPhysicsObject* other = hitShape->mpOwner;
    if (!objectIsLive(reinterpret_cast<cObject*>(other)) && other->decaysWhenDead()) {
        return true;
    }
    sUnitOwnerData* ownerData = unit->getMoveController();
    if (other->mId == ownerData->mOwnerIdE8) {
        return true;
    }
    // a shape starts with its world matrix
    if (boundsAreBoxesIntersecting(&shape->mpBody->mBounds, reinterpret_cast<const sMatrix*>(shape), &hitShape->mpBody->mBounds,
                    reinterpret_cast<const sMatrix*>(hitShape))) {
        int hit;
        if (unitGetActions(unit)->mpObject && unitGetActions(unit)->mpObject->getKind() == 0x2F) {
            hit = 1;
        } else {
            sContact contact;
            hit = collisionShapeVsShape(shape, &contact, hitShape, other->isKindOf(&cSceneryCluster::sClass));
        }
        controller->mBlocked = hit;
        return hit == 0;
    }
    return true;
}

sContactNode* cPhysicsObject::getField138() {
    return mField138;
}

void* currentGameFrame() {
    return gGameFrame;
}

// Hands every body of a contact tree (a node and the nodes below it) to the physics engine as a push from the
// vehicle `other`. Flag 0x10 limits it to the bodies of a few kinds; flag 4 makes the push kind 2.
void walkContactTree(int engine, sContactNode* node, sContactNode* skip, u32 flags, cSurfaceVehiclePhysics* other, f32 strength) {
    if (!node) {
        return;
    }
    sContactInfo* info = node->mpInfo;
    if (info) {
        u32 recurse = flags & 0x10;
        if (recurse) {
            u16 kind = info->mKind;
            if (kind != 1 && kind != 0x96 && kind != 0x97 && kind != 0x1F) {
                return;
            }
        }
        if (node != skip) {
            int pushKind = 1;
            if (info->mKind == 0x97 || (flags & 4)) {
                pushKind = 2;
            } else if (info->mKind == 0x96) {
                pushKind = 0;
            }
            f32 scale = gGameTime;
            f32 mass = info->mSphereRadius;
            sMatrix* xf = &node->mTransform;
            physicsSceneAcquireShapeItem(gPhysicsScene, engine, &info->mBox, xf, pushKind, flags, xf, other,
                        scale, strength, mass, 1.0f);
        }
        if (recurse && node->mpSecond) {
            walkContactTree(engine, node->mpSecond, skip, flags, other, 1.0e-4f);
        }
    } else if (node->mpFirst) {
        walkContactTree(engine, node->mpFirst, skip, flags, other, 1.0e-4f);
    }
}

static u8 sKeepNearPlayer = 1;
static f32 sLinearLimit = 10.0f;                    // speed change that starts the impact effect
static f32 sAngularLimit = 3.1415927f;
static f32 sRightingScale = 0.05f;                  // strength of the push that rights a tipped unit
static f32 sMinTrackSpeed = 0.18f;                  // a slower track command is dropped

// Decides whether the unit has a physics actor (mState 1) or not (0): off when it is dead, hidden or driven by a
// script, on while it is close to the local player (within 70, off again beyond 80; half those when no viewport
// shows it), or while its driver is idle.
void cSurfaceVehiclePhysics::updateState() {
    f32 kEnterDistance = 70.0f;
    f32 kLeaveMargin = 10.0f;
    int hasSolid = 0;
    cPhysicsObject* unit = mpUnit;
    if (unit->mpShape && unit->mpShape->mSolid && unit->mpShape->mSolid->mpInfo) {
        hasSolid = 1;
    }
    if (!unit->canMoveLocally() ||
        (unitGetActions(mpUnit)->mpObject && unitGetActions(mpUnit)->mpObject->getKind() == 0x2F)) {
        mState = 0;
        return;
    }
    cSurfaceVehiclePhysicsBase* def = mpUnit->getCurrentPhysicsBase();
    if (!def->mPhysicsParams || !objectIsLive(reinterpret_cast<cObject*>(mpUnit)) || !hasSolid || def->mPhysicsParams->mEnableRighting != 0) {
        mState = 0;
        return;
    }
    unit = mpUnit;
    if (unit->mpDriver) {
        if (mState == 1u) {
            return;
        }
        if (isBlocked()) {
            return;
        }
        if (mpUnit->mpDriver->mOutOfBoundsState != 0) {
            return;
        }
        mState = 1;
        return;
    }
    if (unit->mPosition.y < 0.0f) {
        mState = 0;
        return;
    }
    f32 distance = cameraNearestDistance(&unit->mPosition, 0, 0);
    cPhysicsObject* player = gPlayerControllers->mpPlayers->mpUnit;
    if (player && sKeepNearPlayer) {
        sVector4 toPlayer = psSub3(player->mPosition, mpUnit->mPosition);
        f32 playerDistance = lengthOf(toPlayer);
        if (playerDistance < distance) {
            distance = playerDistance;
        }
    }
    int shown = 1;
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        shown = 0;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        shown = 0;
    }
    if (shown) {
        distance *= 0.5f;
    }
    if (mState == 1u) {
        if (distance >= kEnterDistance + kLeaveMargin) {
            mState = 0;
        }
    } else if (distance <= kEnterDistance) {
        if (!isBlocked()) {
            mState = 1;
        }
    }
}

sPlayerManager* getPlayerManager() {
    return gPlayerControllers;
}

// Per-frame update from the unit: advances the state machine, makes sure the physics actor exists and hands the
// movement parameters and the surrounding shapes to the controller.
void cSurfaceVehiclePhysics::update() {
    updateState();
    if (mState < 1u) {
        release();
        return;
    }
    cPhysicsObject* unit = mpUnit;
    if (unit->mField2F8 == 0) {
        return;
    }
    if (unit->mFlag2E8 & 1) {
        return;
    }
    createActor();
    if (mpHandle && mFlag1C) {
        sCollisionShape* shape = mpUnit->mpShape;
        sVector4 sphere = shape->mSphere;
        sphere.w += 1.5f;
        u32 mask = 0x817001C8;     // shape-group bits 31, 24, 22, 21, 20, 8, 7, 6, 3 (as isBlocked's)
        worldQuerySphere(gWorld, &sphere, mask, contactCallback, this, 3);
        sUnitTuning** tuning = unitSelectWeapon(mpUnit, 1);
        f32 scaleA;
        f32 scaleB;
        if (tuning) {
            scaleA = (*tuning)->TurretSlewRate;
            scaleB = (*tuning)->BarrelSlewRate;
        } else {
            scaleA = 1.0f;
            scaleB = scaleA;
        }
        driveActor(gFrameTime, scaleA, scaleB, getParams()->mPhysicsParams);   // null stays null
    }
}

// Per-frame sync of the unit with its physics actor: takes over the actor's pose, velocity and spin, turns the actor's
// contacts (with other vehicles, objects and the ground) into damage, rumble and impact effects, and starts the
// effects of the frame's change of velocity.
void cSurfaceVehiclePhysics::updateFromActor() {
    bool sameOwner;
    sMatrix pose;
    sVector4 spin;
    if (mpHandle && mFlag1C) {
        __ct__10cMatrix4x4Fv(&pose);
        physicsHandleGetPoseMatrix(mpHandle, &pose);
        f32 level = mpUnit->getMoveController()->getWaterHeight();
        if (level > 0.0f && pose.mRow[3].y < level + 1.0f && pose.mRow[3].y > level - 1.0f) {
            mpHandle->setInWater(1);
        } else {
            mpHandle->setInWater(0);
        }
        mpHandle->updateBodyState();
        __ct__8sVector4Fv(&spin);
        unitSetVelocity(mpUnit, physHandleGetVelocity(mpHandle));
        unitSetRotationAngles(mpUnit, physHandleGetRotationAngles(mpHandle));
        vec4Copy(&spin, &vec4ScaleInto(vec3Sub(*unitGetRotationAngles(mpUnit), *(const sVector4*)&mPrevAngles),
                                       driverGetFrameRate()));
        unitSetAngularVelocity(mpUnit, &spin);
        vec4Copy((sVector4*)&mPrevAngles, unitGetRotationAngles(mpUnit));
        physicsHandleGetPoseMatrix(mpHandle, &pose);
        matrixCopy(objectGetMatrix(mpUnit), &pose);
        unitSetSpeed(mpUnit, vec3Length(physHandleGetVelocity(mpHandle)));
        mFlagB0 = mpHandle->getByte3A8();
        mFlagB1 = mpHandle->getByte3A9();
        mpHandle->doNothing(0);
    }
    // the change of velocity and spin since the last frame
    sVector4 deltaVelocity = vec3Sub(*mpUnit->getVec248(), *(const sVector4*)&mPrevVelocity);
    deltaVelocity.w = 1.0f;
    sVector4 deltaSpin = vec3Sub(*unitGetAngularVelocity(mpUnit), *(const sVector4*)&mPrevSpin);
    if (mpHandle) {
        int count = mpHandle->getContactCount();
        sHandleContact* contact = mpHandle->getContacts();
        f32 closing;
        for (int i = 0; i < count; contact++, i++) {
            if (contact->mType == 4 || contact->mType == 5) {
                // contact with another vehicle: its approach speed along the contact normal
                cPhysHandle* other = contact->mpOther;
                sameOwner = false;
                if (other && other->getTeam() == mpHandle->getTeam()) {
                    sameOwner = true;
                }
                f32 otherSpeed = vec3Dot(&contact->mNormal, physHandleGetVelocity(other));
                closing = otherSpeed - vec3Dot(&contact->mNormal, mpUnit->getVec248());
                if (closing < 0.0f) {
                    closing = 0.0f;
                }
                f32 otherMass = other->getFloat430() * other->getMass();
                f32 ownMass = mpHandle->getFloat434() * mpHandle->getMass();
                closing *= (2.0f * otherMass) / ownMass;
                if (closing >= 1.0f) {
                    if (sameOwner) {
                        unitStartPlayerRumble(mpUnit, closing);
                    } else {
                        mpUnit->takeDamage(mpUnit, 11, (int)closing, 0, 1.0f);
                    }
                }
                if (unitIsCommandedByLocalPlayer(getPlayerManager(), mpUnit) || mpUnit->getTeam() != other->getTeam()) {
                    if (other != mpHandle) {
                        surfaceVehiclePlayImpactAtMatrix(mpUnit, 2, objectGetMatrix(mpUnit), 0);
                    }
                }
            } else if (contact->mType == 2 || contact->mType == 3) {
                closing = vec3Dot(&contact->mNormal, &deltaVelocity);
                if (closing < 0.0f) {
                    closing = 0.0f;
                }
                f32 ownMass = mpHandle->getFloat434() * mpHandle->getMass();
                f32 scale = 2.5f;
                closing *= scale / ownMass;
                if (closing >= 1.0f) {
                    mpUnit->takeDamage(mpUnit, 11, (int)closing, 0, 1.0f);
                }
            } else if (contact->mType == 1) {
                closing = vec3Dot(&contact->mNormal, &deltaVelocity);
                if (closing < 0.0f) {
                    closing = 0.0f;
                }
                f32 ownMass = mpHandle->getFloat434() * mpHandle->getMass();
                f32 scale = 2.5f;
                closing *= scale / ownMass;
                if (closing > 25.0f) {
                    mpUnit->takeDamage(mpUnit, 11, (int)closing, 0, 1.0f);
                } else if (closing > 5.0f) {
                    unitStartPlayerRumble(mpUnit, closing);
                }
            }
        }
        mpHandle->clearContacts();
    }
    vec4Copy((sVector4*)&mPrevVelocity, mpUnit->getVec248());
    vec4Copy((sVector4*)&mPrevSpin, unitGetAngularVelocity(mpUnit));
    // the effects follow the size of the change
    deltaVelocity.y *= 0.5f;
    vec4ScaleInPlace(&deltaVelocity, driverGetFrameRate());
    deltaVelocity.w = 1.0f;
    f32 velocityChange = vec3SquaredLength(&deltaVelocity);
    if (mpUnit->getField624()) {
        if (velocityChange > 100.0f) {
            f32 effectStrength = mathFastSqrt(velocityChange) / 100.0f;
            surfaceSoundPlaySpring(mpUnit->getField624(), effectStrength, &objectGetMatrix(mpUnit)->mRow[3]);
        }
        mFireRecoilTimer -= gameGetFrameTime();
        if (mFireRecoilTimer > 0.0f) {
            vec4ScaleInPlace(&deltaSpin, driverGetFrameRate());
            f32 spinChange = vec3SquaredLength(&deltaSpin);
            if (velocityChange > sLinearLimit * sLinearLimit || spinChange > sAngularLimit * sAngularLimit) {
                f32 linear = mathFastSqrt(velocityChange) / sLinearLimit;
                f32 angular = mathFastSqrt(sAngularLimit) / sLinearLimit;
                f32 level = mathMax(linear, angular);
                surfaceSoundPlayRattle(mpUnit->getField624(), level, &objectGetMatrix(mpUnit)->mRow[3]);
            }
        }
    }
}

f32 sUnitOwnerData::getWaterHeight() {
    if (mOwnerIdE8 != gNoObject[0]) {
        return mWaterHeight;
    }
    return -1.0f;
}

// Called by the world for every shape that touches the unit's enlarged sphere (update): a ground vehicle runs characters
// over; a hit on another vehicle or a destroyable object damages it; the solid the unit touches is pushed into the
// physics engine (as a box or as the bodies of its contact tree). Always true: the query goes on.
bool contactCallback(sVector4* hitSphere, void* user) {
    cSurfaceVehiclePhysics* controller = static_cast<cSurfaceVehiclePhysics*>(user);
    f32 scale = 1.0f;
    u32 flags = 0;
    int engine;
    sPhysicsScene* scene;
    cSurfaceVehiclePhysics* otherController = 0;
    sCollisionShape* hitShape = collisionShapeFromSphere(hitSphere);
    cPhysicsObject* other = hitShape->mpOwner;
    cPhysicsObject* unit = controller->getUnit();
    int isGround = unit->isKindOf(getGroundVehicleClass());
    int isWater = unit->isKindOf(getWaterVehicleClass());
    if (!objectIsLive(reinterpret_cast<cObject*>(other)) && other->decaysWhenDead()) {
        return true;
    }
    if (isGround && other->isKindOf(characterGetClassDescriptor())) {
        // a character in the way: run over when its position lies inside the vehicle's box
        if (((cVehiclePhysHandle*)controller->mpHandle)->isTipped() == 0 && other->getFlag2E8() == 0) {
            other->getMass();
            sBounds* bounds = &modelGetResource(unit->getModel())->mBounds;
            const sVector4* position = modelGetBoundingSphere(other->getModel());
            sVector4 local;
            vec4CopyByFloats(&local, &gOrigin);
            sU8Color colour;
            colourU8DefaultConstruct(&colour);
            if (boundsIntersectSphereThroughMatrix(bounds, position, objectGetMatrix(unit), &local)) {
                colourCopyU8(&colour, &kColourByteRed);
                surfaceVehicleRunOver(unit, other);
            } else {
                colourCopyU8(&colour, &kColourByteGreen);
            }
        }
        return true;
    }
    engine = physHandleGetRecordKind(controller->getField18());
    if (other->isKindOf(pickupClassDescriptor())) {
        physicsObjectSendNearMessage(unit, other);
        return true;
    }
    if (other->isKindOf(surfaceVehicleGetClassDescriptor())) {
        if (other->getControllerFlag()) {
            return true;
        }
        otherController = other->getPhysicsController();
    }
    if (other->isCrushableBy(unit)) {
        if (other->isKindOf(destroyableObjectGetClass())) {
            if (destroyableGetShape(reinterpret_cast<cDestroyableObject*>(other))->ObjFlags & 0x200) {
                flags |= 8;
                scale = mathMax(other->getImpactWeight(), 1.0f);
                scale *= physicsSceneGetEngineHeadY(engine);
            }
        }
        sContactSpace contactSpace;
        contactSpace.construct();
        sCollisionShape* otherShape = other->getModel();
        if (collisionShapeVsShape(unit->getModel(), reinterpret_cast<sContact*>(&contactSpace), otherShape, 0) && objectIsLive(reinterpret_cast<cObject*>(other))) {
            unit->getPhysicsController()->applyImpactDamage(unit, other, 7, 30, 50);
        }
    }
    sTransform* otherTransform = other->getBody();
    scene = getPhysicsScene();
    physicsSceneSetCallback(scene, shapeHitCallback, other, unit);
    if (otherTransform) {
        if (isGround && (modelGetShapeFlags(hitShape) & 8)) {
            flags |= 1;
        }
        if (isWater && !(modelGetShapeFlags(hitShape) & 8)) {
            flags |= 2;
        }
        sContactNode* solid = collisionShapeGetSolid(hitShape);
        if (!solid) {
            return true;
        }
        if (other->isKindOf(sceneryClusterGetClass())) {
            // scenery: its solid goes to the engine, as a box when it is not a plain body
            sShapeBody* body = modelGetResource(collisionShapeFromSphere(hitSphere));
            if (body) {
                u16 kind;
                sContactInfo* info = hitShape->mSolid->mpInfo;
                if (info) {
                    info = contactInfoGetLinkedInfo(info, &kind);
                }
                if (info && (kind == 0x97 || kind == 0x96 || kind == 1)) {
                    sBounds box;
                    boundsCopy(&box, &info->mBox.mMin);
                    sMatrix matrix;
                    matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&matrix),
                               reinterpret_cast<const cMatrix4x4*>(&collisionShapeGetSolid(collisionShapeFromSphere(hitSphere))->mTransform));
                    f32 size = vec3Length(&matrix.mRow[0]);
                    f32 strength = size * info->mSphereRadius;
                    sVector4 offset;
                    vec4CopyByFloats(&offset, &info->mOffset);
                    matrixTransformDirection(&offset, &matrix, &offset);
                    vec4ScaleInPlace(&box.mMin, size);
                    vec4ScaleInPlace(&box.mMax, size);
                    vec3DivideInPlace(&matrix.mRow[0], size);
                    vec3DivideInPlace(&matrix.mRow[2], size);
                    vec3DivideInPlace(&matrix.mRow[1], size);
                    vec3AddInPlace(&matrix.mRow[3], &offset);
                    int pushKind = 2;
                    if (info->mKind == 0x96) {
                        pushKind = 0;
                    } else if (info->mKind == 1) {
                        pushKind = 1;
                    }
                    sContactNode* solidNode = collisionShapeGetSolid(collisionShapeFromSphere(hitSphere));
                    physicsSceneAcquireShapeItem(scene, engine, &box, &matrix, pushKind, flags, &solidNode->mTransform, 0, gameGetTimeSeconds(), scale,
                                strength, size);
                    flags |= 0x10;
                }
            }
            if (!(flags & 0x10)) {
                sBounds box;
                boundsCopy(&box, &body->mpInfo->mBox.mMin);
                sMatrix matrix;
                matrixCopyByFloats(reinterpret_cast<cMatrix4x4*>(&matrix),
                               reinterpret_cast<const cMatrix4x4*>(&collisionShapeGetSolid(collisionShapeFromSphere(hitSphere))->mTransform));
                f32 size = vec3Length(&matrix.mRow[0]);
                vec4ScaleInPlace(&box.mMin, size);
                vec4ScaleInPlace(&box.mMax, size);
                vec3DivideInPlace(&matrix.mRow[0], size);
                vec3DivideInPlace(&matrix.mRow[2], size);
                vec3DivideInPlace(&matrix.mRow[1], size);
                sContactNode* solidNode = collisionShapeGetSolid(collisionShapeFromSphere(hitSphere));
                physicsSceneAcquireShapeItem(scene, engine, &box, &matrix, 1, flags, &solidNode->mTransform, 0, gameGetTimeSeconds(), scale, 0.0f, 1.0f);
            }
        } else {
            // anything else: the contact tree of its collision shape, or of the solid when that has a body that takes part
            u16 kindOfShape;
            if (collisionShapeGetTree(other->getRenderable()->getShape(), &kindOfShape)) {
                u16 kind;
                sContactNode* found = contactNodeFindFirstJoint(solid, &kind);
                if (found) {
                    flags |= 0x10;
                    solid = found;
                }
            }
            if (solid) {
                sContactNode* skip = 0;
                if (other->isKindOf(destroyableObjectGetClass())) {
                    // its model plays an animation
                    if (reinterpret_cast<cModelInstance*>(other->getModel())->getAnimatedModel()) {
                        flags |= 0x20;
                    }
                    if (flags & 1) {
                        if (other->mpParentB4) {
                            skip = other->getField138();
                            flags = 0x10;
                            sPhysicsScene* heightScene = getPhysicsScene();
                            physicsSceneFindHeightForMatrix(heightScene, currentGameFrame(), objectGetMatrix(other->mpParentB4), other->mDataB8);
                        } else {
                            flags = 0x13;
                        }
                    }
                }
                walkContactTree(engine, solid, skip, flags, otherController, scale);
            }
        }
    }
    return true;
}

// Accessors of the physics handle.
bool cVehiclePhysHandle::isTipped() {
    return mTipped;
}

u32 cPhysicsObject::getFlag2E8() {
    return mFlag2E8 & 1;
}

sPhysicsScene* getPhysicsScene() {
    return gPhysicsScene;
}

void cPhysHandle::setInWater(u8 value) {
    mInWater = value;
}

u8 cPhysHandle::getByte3A8() {
    return mbTerrainContact;
}

u8 cPhysHandle::getByte3A9() {
    return mbObjectContact;
}

int cPhysHandle::getContactCount() {
    return mContactCount;
}

sHandleContact* cPhysHandle::getContacts() {
    return mContacts;
}

unsigned int cPhysHandle::getTeam() {
    return mTeam;
}

f32 cPhysHandle::getFloat430() {
    return mPushScale;
}

f32 cPhysHandle::getMass() {
    return mMass;
}

f32 cPhysHandle::getFloat434() {
    return mPushResistance;
}

int cPhysicsObject::getTeam() {
    return mTeam;
}

void cPhysHandle::clearContacts() {
    mContactCount = 0;
}

int cPhysicsObject::getField624() {
    return reinterpret_cast<int>(surfaceOf(this)->mpSound);
}

// Frees the physics body.
void cSurfaceVehiclePhysics::release() {
    mFlag1C = 0;
    if (mpHandle != 0) {
        mpHandle->disable();
        mpHandle = 0;
        physicsSceneEndItemsOfOwner(gPhysicsScene, this);
    }
}

// Builds the physics actor of the unit from its rigid-body parameters, once the physics scene accepts one at its position.
void cSurfaceVehiclePhysics::createActor() {
    cPhysicsObject* unit = mpUnit;
    if (!surfaceOf(unit)->mpAttachPoints) {
        return;
    }
    if (mpHandle) {
        return;
    }
    sMatrix* transform = transformOf(unit);
    sPhysicsScene* scene = gPhysicsScene;
    if (!physicsSceneEnsureHeightCells(scene, gWorld, gGameFrame, transform->mRow[3].x, transform->mRow[3].y, transform->mRow[3].z)) {
        return;
    }
    if (!(transform->mRow[3].y > 0.0f)) {
        return;
    }
    sWheelSlot* slot = reinterpret_cast<sVehiclePart*>(surfaceOf(mpUnit)->mpAttachPoints)->mSlots;
    for (int i = 0; i < 12; i++) {
        if (slot[i].mpBody) {
            psCopyVec4(&slot[i].mpBody->mTransform, &slot[i].mLocal);
        }
    }
    sRigidBody* body = mpUnit->getCurrentPhysicsBase()->mPhysicsParams;
    sActorDesc desc;
    desc.mChassisMass = body->mChassisMass;
    desc.mTurretMass = body->mTurretMass;
    desc.mBarrelMass = body->mBarrelMass;
    desc.mWheelMass = body->mWheelMass;
    desc.mHasSteering = body->mSteeringMode != 0;
    desc.mSuspensionStiffness = body->mSuspensionSpringStiffness;
    desc.mSuspensionDamping = body->mSuspensionSpringDamping;
    desc.mSuspensionTravel = body->mSuspensionSpringTravel;
    desc.mSuspensionStopBounce = body->mSuspensionStopBounce;
    desc.mTrackThickness = body->mTrackThickness;
    psCopyVec4(&desc.mCMOffset, &body->mCMOffset);
    psCopyVec4(&desc.mInertiaBox, &body->mInertiaBox);
    desc.mFriction = body->mFriction;
    desc.mLongSlip = body->mLongSlip;
    desc.mLatSlip = body->mLatSlip;
    desc.mHandle = mHandle;
    desc.mStat90 = mpUnit->getSurfaceVehicleBase()->mRammingStrength;
    desc.mStat94 = mpUnit->getSurfaceVehicleBase()->mRammingResistance;
    desc.mTeam = mpUnit->mTeam;
    desc.mRevision = mpUnit->getCurrentPhysicsBase()->mPhysicsParams->mRevision;
    desc.mUseGeomInertia = body->mUseGeomInertia;
    desc.mMaterial = mpUnit->getCurrentPhysicsBase()->mPhysicsParams->mMaterialIndex;
    desc.mSolverAccuracy = body->mSolverAccuracy;
    desc.mSideSlideGrip = body->mSideSlideGripFactor;
    if (mpUnit->getCurrentPhysicsBase()->mPhysicsParams->mMaterialIndex == -1) {
        int material = physicsSceneAddMaterial(scene, &desc);
        mpUnit->getCurrentPhysicsBase()->mPhysicsParams->mMaterialIndex = material;
        desc.mMaterial = material;
    }
    sUnitStats* stats = mpUnit->getSurfaceVehicleBase();
    mpHandle = physicsSceneAddVehicle(scene, (cAnimatedModel*)mpUnit->getModel(), stats->mPhysicsParam, &desc);   // the world reads it as the model
    if (!mpHandle) {
        return;
    }
    if (!mFlag1C) {
        if (mpUnit->isKindOf(&cGroundVehicle::sClass)) {
            steerLiftOutOfGround(mpUnit->getSteeringState());
        }
    }
    physicsSceneEndItemsOfOwner(gPhysicsScene, this);
    mHandle = physHandleGetRecordKind(mpHandle);
    f32 b = surfaceOf(mpUnit)->mBarrelAimAngle;
    f32 a = surfaceOf(mpUnit)->mSteerInput;
    mpHandle->setPoseFromMatrix((const cMatrix4x4*)transform, a, b);
    setHeadingTarget(mpUnit->mAngles.y);
    setTurretTarget(mpUnit->mAngles.y);
    mFlag1C = mpHandle->enable();
    mpHandle->setVelocity(&mpUnit->mVec248);
    if (mFlag1C) {
        mpHandle->mVelocityBlend = 1.0f;
    } else {
        mpHandle = 0;
    }
}

// Steps the physics actor of the vehicle: steers and drives the tracks (or the wheels), rights a tipped unit, keeps a
// flying or flipped unit from tumbling, and aims the turret and barrel motors at their targets.
#pragma opt_lifetimes off
void cSurfaceVehiclePhysics::driveActor(f32 dt, f32 turretRate, f32 barrelRate, const sRigidBody* body) {
    f32 drive;
    f32 yawRate;
    bool nearlyStopped = false;
    bool reversing = false;
    bool accelerating = false;
    if (mResetRotation) {
        physHandleResetRotation(mpHandle);
    }
    // the chassis yaw and its rate
    yawRate = -mYaw;
    mYaw = physGetBodyAYaw(mpHandle);
    yawRate += mYaw;
    yawRate = angleWrapPi(yawRate);
    yawRate *= gFrameRate;
    sPose turretPose;
    sPose chassisPose;
    if (mpHandle->mpSet->mCountB) {
        physGetBodyBPose(mpHandle, &turretPose);
    } else {
        physGetBodyAPoseOrIdentity(mpHandle, &turretPose);
    }
    cVehiclePhysHandle* handle = (cVehiclePhysHandle*)mpHandle;
    physVehicleAverageSideSums(handle, &mTrackSpeedA);
    if (mTrackSpeedB < 0.0f && mTrackSpeedA < 0.0f) {
        reversing = true;
    }
    if (absSum(mTrackSpeedA, mTrackSpeedB) < 0.3f) {
        nearlyStopped = true;
    }
    physGetBodyAPoseOrIdentity(mpHandle, &chassisPose);
    // no ground or water contact, or upside down: the tracks have no grip
    bool freeFlight = (handle->mbGrounded == 0 && mpHandle->mInWater == 0) || chassisPose.mRow[1].y < 0.0f;
    // steering input: the heading error, damped by the yaw rate
    f32 steer;
    if (turretPose.mRow[1].y > 0.0f) {
        steer = mHeadingTarget - mYaw;
        steer = angleWrapPi(steer) - yawRate * body->mTurnDamp;
        f32 wanted = maxByDifference(minf(steer, 1.0f), -1.0f);
        if (freeFlight) {
            steer = wanted;
            steer *= 0.1f;
        } else if (absf(wanted) < 0.05f || absf(wanted) < 0.2f * absf(yawRate)) {
            steer = 0.0f;
        } else {
            steer = wanted - 0.2f * yawRate;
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
    f32 massScale = 4.0f * mTotalMass;
    cPhysicsObject* unit = mpUnit;
    drive = surfaceOf(unit)->mThrottle;
    bool tilted = false;
    if (!freeFlight && !handle->mbAllWheelsInContact && mpHandle->mbTerrainContact && chassisPose.mRow[1].y < 0.9f) {
        tilted = true;
    }
    if (!handle->mbAllWheelsInContact && !freeFlight && tilted && absf(chassisPose.mRow[2].y) > 0.25f) {
        // tipped on its nose or tail: push along the flattened heading to right it
        sVector4 direction = unit->mForward;
        f32 sign = (direction.y <= 0.0f) ? 1.0f : -1.0f;
        f32 upright = 1.0f - absf(direction.y);
        direction.y = 0.0f;
        f32 length = psSqrtNewton(psLengthSq3(&direction));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
        mpHandle->applyForce(&psScale4(direction, sign), sRightingScale * (massScale * upright));
    }
    handle->mTipped = tilted;
    if (body->mSteeringMode == 0) {
        // tracks: the steering input becomes a speed difference between the two sides
        if (nearlyStopped) {
            steer = (absf(steer) - body->mTurnGenMiniumAngle >= 0.0f) ? steer : 0.0f;
        }
        f32 turnRate;
        if (body->mSmallAngle > 0.0f && body->mSmallAngleTurnRate > body->mTurnRate) {
            turnRate = body->mSmallAngleTurnRate +
                       (body->mTurnRate - body->mSmallAngleTurnRate) * (f32)std::fabs(steer) / body->mSmallAngle;
            clampMinInPlace(turnRate, body->mTurnRate);
            (void)turnRate;
        } else {
            turnRate = body->mTurnRate;
        }
        steer *= turnRate;
        clampMaxInPlace(steer, 1.0f);
        clampMinInPlace(steer, -1.0f);
        f32 turnFactor = 1.0f - body->mTurnSpeedDeductionGradient * absf(steer);
        f32 slowdown = maxByDifference(turnFactor, 0.0f);
        f32 throttle = drive * slowdown;
        f32 forward;
        f32 topSpeed;
        if (throttle > 0.0f) {
            topSpeed = mpParams->attackSpeed;
        } else {
            topSpeed = mpParams->reverseSpeed;
        }
        forward = throttle * topSpeed;
        mTargetSpeedA = steer * topSpeed + forward;
        mTargetSpeedB = forward - steer * topSpeed;
        if (mTrackSpeedA + mTrackSpeedB > 0.0f) {
            if (mTargetSpeedA + mTargetSpeedB > mTrackSpeedA + mTrackSpeedB) {
                accelerating = true;
            }
        } else if (mTargetSpeedA + mTargetSpeedB < mTrackSpeedA + mTrackSpeedB) {
            accelerating = true;
        }
        if (mFlag9D) {
            if (accelerating != reversing) {
                mTorqueA = 0.5f * (body->mMaxTotalTorque * (1.0f + steer));
                mTorqueB = 0.5f * (body->mMaxTotalTorque * (1.0f - steer));
            } else {
                mTorqueA = 0.5f * (body->mMaxTotalTorque * (1.0f - steer));
                mTorqueB = 0.5f * (body->mMaxTotalTorque * (1.0f + steer));
            }
        } else {
            mTorqueA = 0.5f * body->mMaxTotalTorque;
            mTorqueB = mTorqueA;
        }
    } else {
        // wheels: one speed for both sides, the steering input turns the wheels
        if (nearlyStopped) {
            steer = 0.0f;
        }
        f32 turnFactor = 1.0f - body->mTurnSpeedDeductionGradient * absf(steer);
        f32 slowdown = maxByDifference(turnFactor, 0.0f);
        f32 throttle = drive * slowdown;
        if (throttle > 0.0f) {
            mTargetSpeedB = mpParams->attackSpeed * throttle;
        } else {
            mTargetSpeedB = mpParams->reverseSpeed * throttle;
        }
        mTargetSpeedA = mTargetSpeedB;
        if (mTargetSpeedB != mTrackSpeedB) {
            accelerating = true;
        }
        if (reversing) {
            mWheelAngle = clampByOd2(body->mTurnRate * (-steer * absf(steer)), -0.8f, 0.8f);
        } else {
            mWheelAngle = clampByOd2(steer * body->mTurnRate, -0.8f, 0.8f);
        }
        f32 maxTorque = body->mMaxTotalTorque;
        f32 driveInput = surfaceOf(mpUnit)->mThrottle;
        mTorqueB = 0.5f * (maxTorque * driveInput);
        mTorqueA = mTorqueB;
    }
    if (!accelerating) {
        f32 factor = (1.0f - mpParams->BrakeCoeff) * absf(steer) + mpParams->BrakeCoeff;
        mTorqueA *= factor;
        mTorqueB *= factor;
    }
    if (absf(mTargetSpeedA) < sMinTrackSpeed) {
        mTargetSpeedA = 0.0f;
        mTorqueA = body->mMaxTotalTorque;
    }
    if (absf(mTargetSpeedB) < sMinTrackSpeed) {
        mTargetSpeedB = 0.0f;
        mTorqueB = body->mMaxTotalTorque;
    }
    physVehicleApplyCommand(handle, (const sTrackCommand*)&mTrackSpeedA, mpHandle->mInWater);
    // turret: follow the heading target at most turretRate
    f32 turretCommand;
    if (turretPose.mRow[1].y > 0.0f) {
        mTurretTarget = angleWrapPi(mTurretTarget);
        f32 target = angleWrapPi(mTurretTarget - 0.12f * yawRate);
        f32 error = angleWrapPi(target - atan2f(turretPose.mRow[2].x, turretPose.mRow[2].z));
        turretCommand = maxf(minf(4.0f * error * turretPose.mRow[1].y, turretRate), -turretRate);
    } else {
        turretCommand = 0.0f;
    }
    physDriveMotorB(mpHandle, turretCommand);
    // barrel: follow the elevation target, kept within the barrel's range of -22.5 to 45 degrees
    sPhysSet* actorBody = mpHandle->mpSet;
    bool hasBarrel = actorBody->mCountC != 0;
    if (hasBarrel || actorBody->mCountB) {
        f32 elevation = 0.0f;
        if (hasBarrel) {
            physHandleGetBodyCPitch(mpHandle);
            elevation = physGetMotorCValue(mpHandle);
        }
        f32 command = angleWrapPi(mBarrelTarget - elevation);
        command = maxf(minf(command, barrelRate), -barrelRate);
        if (elevation > 0.7853982f) {
            command = maxf(command - (elevation - 0.7853982f), -barrelRate);
        } else if (elevation < -0.3926991f) {
            command = minf(command + (-0.3926991f - elevation), barrelRate);
        }
        physDriveMotorC(mpHandle, command);
    }
    // the control authority drops while the unit lies on its side and recovers when it is upright
    if (chassisPose.mRow[1].y < 0.5f) {
        f32 dt = gFrameTime;
        mAuthority = clampByOd2(mAuthority - dt, -16.0f, 0.0f);
    } else {
        f32 dt = gFrameTime;
        mAuthority = clampByOd2(mAuthority + dt, 0.0f, 1.0f);
    }
    if (freeFlight || mAuthority < -1.0f) {
        if (body->mSteeringMode == 1 && reversing && !mFlag9C) {
            steer = -steer;
        }
        // rates of change of the pitch, the steering and the roll
        f32 torque[3];
        sVector4 rates;
        rates.x = chassisPose.mRow[2].y - mPrevTilt.x;
        rates.y = steer - mPrevTilt.y;
        rates.z = chassisPose.mRow[0].y - mPrevTilt.z;
        rates.w = 0.0f;
        f32 frameRate = gFrameRate;
        psScaleVec4(&rates, &rates, frameRate);
        if (freeFlight && psLengthSq3(&mpUnit->mVec248) > 0.5f && mAuthority > -10.0f) {
            // in the air: damp the pitch, the steering and the roll
            torque[0] = -massScale * (chassisPose.mRow[2].y + rates.x);
            torque[1] = -massScale * (steer + rates.y);
            torque[2] = massScale * (chassisPose.mRow[0].y + rates.z);
            mpHandle->applyLocalTorque((sVector4*)torque);
        } else if (mAuthority < -1.0f) {
            // on its side: roll it back over
            torque[0] = 0.0f;
            torque[1] = 0.0f;
            if (chassisPose.mRow[0].y > 0.0f) {
                torque[2] = (1.0f + rates.z) * (-(1.0f + mAuthority) * massScale);
            } else {
                torque[2] = (-1.0f + rates.z) * (-(1.0f + mAuthority) * massScale);
            }
            mpHandle->applyLocalTorque((sVector4*)torque);
        }
    }
    mPrevTilt.x = chassisPose.mRow[2].y;
    mPrevTilt.y = steer;
    mPrevTilt.z = chassisPose.mRow[0].y;
    sPhysSet* bodyNow = mpHandle->mpSet;
    if ((bodyNow->mCountC || bodyNow->mCountB) && mFlag64) {
        mpHandle->applyFireImpulse(body->mFireImpulse);
        mFlag64 = 0;
        mFireRecoilTimer = 2.0f;
    }
    driftEffects();
    handle->mbGrounded = 0;
}
#pragma opt_lifetimes reset

// A unit sliding sideways (its velocity within 20 degrees of its side axis) rumbles the driver's pad and leaves skid marks.
void cSurfaceVehiclePhysics::driftEffects() {
    if (!((cVehiclePhysHandle*)mpHandle)->mbGrounded) {
        return;
    }
    cPhysicsObject* unit = mpUnit;
    sVector4 direction = unit->mVec248;
    f32 speedSq = psLengthSq3(&direction);
    if (speedSq > 2.0f) {
        f32 speed = psSqrtNewton(speedSq);
        if (speed > 1e-6f) {
            f32 inverse = 1.0f / speed;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        } else {
            direction.x = direction.y = direction.z = 0.0f;
        }
        f32 alignment = psDot3(&unitOf(this)->mForward, &direction);
        if (alignment < 0.9397f && alignment > -0.9397f) {
            f32 slide = 1.0f - std::fabs(alignment);
            if (mpUnit->mpDriver) {
                playerStartRumble(mpUnit->mpDriver, 0, (u8)(255.0f * slide), 0.0f);
            }
            unit = mpUnit;
            if (surfaceOf(unit)->mpSound) {
                surfaceSoundPlaySkid(surfaceOf(unit)->mpSound, slide, &unit->mPosition);
            }
        }
    }
}

// Steering values of the controller; a change smaller than 0.02 is ignored.
void cSurfaceVehiclePhysics::setHeadingTarget(f32 value) {
    if (absf(mHeadingTarget - value) > 0.02f) {
        mHeadingTarget = value;
    }
}

void cSurfaceVehiclePhysics::setTurretTarget(f32 value) {
    if (absf(mTurretTarget - value) > 0.02f) {
        mTurretTarget = value;
    }
}

void cSurfaceVehiclePhysics::setBarrelTarget(f32 value) {
    mBarrelTarget = value;
}

void cSurfaceVehiclePhysics::setTurretAndBarrelTargets(f32 a, f32 b) {
    if (absf(mTurretTarget - a) > 0.02f) {
        mTurretTarget = a;
    }
    mBarrelTarget = b;
}

void cSurfaceVehiclePhysics::setFlag64() {
    mFlag64 = 1;
}

// Asks the world whether anything solid touches the unit's sphere (scaled by the unit's parameters).
int cSurfaceVehiclePhysics::isBlocked() {
    mBlocked = 0;
    sCollisionShape* shape = mpUnit->mpShape;
    if (shape) {
        sVector4 sphere = shape->mSphere;
        sphere.w *= getParams()->mBlockedSphereScale;
        u32 mask = 0x802001C0;     // shape-group bits 31, 21, 8, 7, 6
        worldQuerySphere(gWorld, &sphere, mask, hitCallback, this, 3);
    }
    return mBlocked;
}

// Fills an engine's parameter block (the callers pass its first float): gravity, mass scale, 1 / (half the substeps),
// then one row per material.
void cPhysicsGlobalParams::fillSceneTable(f32* out) {
    sEngineParams* params = (sEngineParams*)out;
    f32 mass;
    f32 gravity = mGravity;
    mass = mMassScale;
    params->mGravity = gravity;
    params->mMassScale = mass;
    params->mInvHalfSteps = 1.0f / (0.5f * (f32)gTargetFps);
    cPhysicsMaterial* material;
    for (int i = 0; i < 8; i++) {
        material = mpMaterials[i];
        if (material != 0) {
            params->mMaterials.mRows[i].mRestitution = material->mRestitution;
            params->mMaterials.mRows[i].mMuStatic = material->mMuStatic;
            params->mMaterials.mRows[i].mMuDynamic = material->mMuDynamic;
        }
    }
}

// Constructors and destructors of the reflected classes.
cPhysicsMaterial::cPhysicsMaterial() {
    mRestitution = 0.5f;
    mMuStatic = 100.0f;
    mMuDynamic = 1.0f;
}

cPhysicsMaterial::~cPhysicsMaterial() {}

cPhysicsGlobalParams::cPhysicsGlobalParams() {
    mGravity = 9.81f;
    mMassScale = 0.001f;
    for (int i = 0; i < 8; i++) {
        mpMaterials[i] = 0;
    }
}

cPhysicsGlobalParams::~cPhysicsGlobalParams() {
    for (int i = 0; i < 8; i++) {
        if (mpMaterials[i]) {
            delete mpMaterials[i];
            mpMaterials[i] = 0;
        }
    }
}

cPhysicsGlobalParamSet::cPhysicsGlobalParamSet() {
    mbPropertyChanged = 0;
    mpEngineParams[0] = 0;
    mpEngineParams[1] = 0;
}

cPhysicsGlobalParamSet::~cPhysicsGlobalParamSet() {
    for (int i = 0; i < 2; i++) {
        if (mpEngineParams[i]) {
            delete mpEngineParams[i];
            mpEngineParams[i] = 0;
        }
    }
}

void cPhysicsGlobalParamSet::onLevelLoaded() {
    gPhysicsGlobalParamSet = this;
}

void cPhysicsGlobalParamSet::onPropertyChanged(const cFxString& name, int index) {
    mbPropertyChanged = 1;
}

// Sets the gravity, mass scale and material table of both engines; without a set, the defaults.
void applyGlobalParams(cPhysicsGlobalParamSet* set) {
    sPhysicsScene* scene = gPhysicsScene;
    for (int i = 0; i < 2; i++) {
        if (!sceneSlot(scene, i).mActive) {
            continue;
        }
        applyEngineParams((cPhysicsEngine*)sceneSlot(scene, i).mpEngine, set, i); // the same object as cAgeiaEngine
    }
}

void cPhysicsGlobalParamSet::destroyInstance() {
    if (gPhysicsGlobalParamSet) {
        delete gPhysicsGlobalParamSet;
        gPhysicsGlobalParamSet = 0;
    }
}

cReflectedPhysicsParams::~cReflectedPhysicsParams() {}

// __sinit: each class's name, type list, descriptor and "Default" group, then its property definitions.

REFLECT_STATICS(cPhysicsMaterial, cEntity, cPhysicsMaterial::create, cTypeLink(0))

REFLECT_REGISTRAR(cPhysicsMaterialRegistrar, scPhysicsMaterialRegistrar)

inline cPhysicsMaterialRegistrar::cPhysicsMaterialRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhysicsMaterial, "sFloat", mRestitution, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhysicsMaterial, "sFloat", mMuStatic, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhysicsMaterial, "sFloat", mMuDynamic, 1, sizeof(f32));
}

REFLECT_STATICS(cPhysicsGlobalParams, cEntity, cPhysicsGlobalParams::create, cTypeLink(0))

REFLECT_REGISTRAR(cPhysicsGlobalParamsRegistrar, scPhysicsGlobalParamsRegistrar)

inline cPhysicsGlobalParamsRegistrar::cPhysicsGlobalParamsRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhysicsGlobalParams, "sFloat", mGravity, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cPhysicsGlobalParams, "sFloat", mMassScale, 1, sizeof(f32));
    REFLECT_PROPERTY(cObjectPropertyDef, cPhysicsGlobalParams, "cPhysicsMaterial", mpMaterials, 8, sizeof(cPhysicsMaterial*));
}

REFLECT_STATICS(cPhysicsGlobalParamSet, cEntity, cPhysicsGlobalParamSet::create, cTypeLink(0))

REFLECT_REGISTRAR(cPhysicsGlobalParamSetRegistrar, scPhysicsGlobalParamSetRegistrar)

inline cPhysicsGlobalParamSetRegistrar::cPhysicsGlobalParamSetRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cPhysicsGlobalParamSet, "cPhysicsGlobalParams", mpEngineParams, 2, sizeof(cPhysicsGlobalParams*));
}

REFLECT_STATICS(cSurfaceVehiclePhysicsBase, cEntity, cSurfaceVehiclePhysicsBase::create, cTypeLink("cReflectedPhysicsParams"))

REFLECT_REGISTRAR(cSurfaceVehiclePhysicsBaseRegistrar, scSurfaceVehiclePhysicsBaseRegistrar)

inline cSurfaceVehiclePhysicsBaseRegistrar::cSurfaceVehiclePhysicsBaseRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", attackSpeed, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", reverseSpeed, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", swimSpeed, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", patrolSpeed, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", collisionMass, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", driveAccln, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", brakingAccln, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", buoyancy, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", maxSlope, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", velDamping, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", lateralVelDamping, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", speedBleedFactor, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", maxTurnRate, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", turnAccln, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", turnDamping, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", minSpeedToTurn, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", maxAngleWithGround, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", maxRoll, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", maxRollRate, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", Drag, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", AngDrag, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", BrakeCoeff, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", MomentOfInertia, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", controlEngineScale, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", controlEngineDamping, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cSurfaceVehiclePhysicsBase, "sFloat", controlEngineError, 1, sizeof(f32));
    REFLECT_PROPERTY(cObjectPropertyDef, cSurfaceVehiclePhysicsBase, "cReflectedPhysicsParams", mPhysicsParams, 1, sizeof(cReflectedPhysicsParams*));
}

REFLECT_STATICS(cReflectedPhysicsParams, cEntity, cReflectedPhysicsParams::create, cTypeLink(0))

REFLECT_REGISTRAR(cReflectedPhysicsParamsRegistrar, scReflectedPhysicsParamsRegistrar)

inline cReflectedPhysicsParamsRegistrar::cReflectedPhysicsParamsRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTurnRate, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSmallAngleTurnRate, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSmallAngle, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTurnDamp, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTurnSpeedDeductionGradient, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTurnGenMiniumAngle, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTurretMass, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mChassisMass, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mBarrelMass, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mWheelMass, 1, sizeof(f32));
    REFLECT_PROPERTY(cEnumPropertyDef, cReflectedPhysicsParams, "eBoolean", mUseGeomInertia, 1, sizeof(u32));
    REFLECT_PROPERTY(cSVector4PropertyDef, cReflectedPhysicsParams, "sVector4", mInertiaBox, 1, sizeof(sVec4Member));
    REFLECT_PROPERTY(cSVector4PropertyDef, cReflectedPhysicsParams, "sVector4", mCMOffset, 1, sizeof(sVec4Member));
    REFLECT_PROPERTY(cSInt32PropertyDef, cReflectedPhysicsParams, "sInt32", mSteeringMode, 1, sizeof(s32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mMaxTotalTorque, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSuspensionSpringTravel, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSuspensionSpringStiffness, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSuspensionSpringDamping, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSuspensionStopBounce, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mFriction, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mLongSlip, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mLatSlip, 1, sizeof(f32));
    REFLECT_PROPERTY(cEnumPropertyDef, cReflectedPhysicsParams, "eBoolean", mEnableRighting, 1, sizeof(u32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mRightingForce, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mAntiRoll, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mAntiPitch, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mFireImpulse, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTrackLinkSize, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mTrackThickness, 1, sizeof(f32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mBlastForceModifier, 1, sizeof(f32));
    REFLECT_PROPERTY(cSUInt32PropertyDef, cReflectedPhysicsParams, "sUInt32", mSolverAccuracy, 1, sizeof(u32));
    REFLECT_PROPERTY(cSFloatPropertyDef, cReflectedPhysicsParams, "sFloat", mSideSlideGripFactor, 1, sizeof(f32));
}

cPhysicsGlobalParamSet* gPhysicsGlobalParamSet;         // after the registrars
