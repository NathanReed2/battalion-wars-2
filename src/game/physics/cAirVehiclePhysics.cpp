// cFlightData and cAirVehiclePhysicsBase (the flight model and the physics data of an air vehicle type), the collision
// response of an air unit, and the flight controller an air vehicle keeps.
#include <cmath>
#include "game/cFlightData.h"
#include "game/vec_ops.h"
#include "game/cAirVehiclePhysicsBase.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cObjectPropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/frame_time.h"
#include "game/cAirVehiclePhysics.h"
#include "game/cAirVehicle.h"
#include "game/cMatrix4x4.h"
#include "game/kuju_ps.h"
#include "game/net/sProbe.h"
#include "game/physics_calls.h"
#include "game/msl_math_calls.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/net/cFollowWaypointOrder.h"
#include "game/cAirVehicleController.h"
#include "game/net/cPlayerController.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cGroundProbe.h"
#include "game/cReflectionManager.h"
#include "game/cDestroyableObject.h"
#include "game/cWorldObject.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/sAirVehicleBase.h"
#include "game/cVehicleCollisionResponse.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/collision_tests.h"
#include "game/fastSqrt.h"
#include "game/scalar_ops.h"
#include "game/cInputHelpers.h"
#include "game/cObstacleAvoidance.h"
#include "game/cCamera.h"
#include "game/cWeapon.h"
#include "game/cCubicCurve.h"
#include "game/cCutsceneSkip.h"

// the matrix turns and the input scale
static inline void turnAboutY(void* matrix, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    psMatrixRotateYRow0FirstSinCos(matrix, sine, cosine);
}

static inline void scaleInPlace(void* v, f32 scale) {
    psScaleVec4InPlace(v, scale);
}

extern const f32 kNearlyOne;
extern sPlayerManager* gPlayerControllers;
extern f32 gGameTime;                        // the clock
class cUnit;
struct sWeaponPlayer;
extern const sVector3 kVec3Zero;
extern "C" {
sVector4* unitGetLocalVelocity(cPhysicsObject* unit);                           // cGroundVehicleController: &unit->mLocalVelocity
void unitSetLocalVelocity(cPhysicsObject* unit, const sVector4* value);         // cGroundVehicleController: unit->mLocalVelocity = value
float __fabsf(float x);
}
f32 gVehicleSettleClearance = 5.0f;                        // the clearance kept over an object the vehicle settles on
f32 gVehicleClimbSpeedFade = 0.9f;                        // the climb speed's fade per frame

// ---- the collision response of an air unit ----

// the contact record's constructor as an out-of-line function:
// both vectors gOrigin, no hit
extern "C" void contactRecordConstruct(sContact* contact) {
    psCopyVec4(&contact->mNormal, &gOrigin);
    psCopyVec4(&contact->mPoint, &gOrigin);
    contact->mHit = 0;
}

// Room for a sContact that contactRecordConstruct constructs
struct sContactSpace {
    u32 mWords[sizeof(sContact) / 4];
    sContact* construct() {
        sContact* contact = reinterpret_cast<sContact*>(this);
        contactRecordConstruct(contact);
        return contact;
    }
};

// the ramming resistance of the vehicle type's damage data
extern "C" f32 vehicleDamageGetRamResistance(sAirVehicleImpactBase* data) {
    return data->mRammingResistance;
}

// an air unit that touched a scenery cluster (cObstacleAvoidance's callback): the cluster's solid box, taken out of its
// matrix's scale, is tested against the unit's shape; on a hit the unit is pushed back out along the line between the
// two spheres by 1.97 times its closing speed (never down), and a unit with a player or not in state 2 / 3 takes damage of
// the closing speed times the type's object collision damage rate over its ramming resistance.
extern "C" void airUnitTouchSceneryCluster(cPhysicsObject* unit, sVector4* hitSphere) {
    int flying;
    sCollisionShape* shape = collisionShapeFromSphere(hitSphere);
    if (shape == 0 || shape->mSolid == 0) {
        return;
    }
    sVector4 away = vec3Sub(*modelGetBoundingSphere(reinterpret_cast<cAnimatedModel*>(shape)),
                            *modelGetBoundingSphere(reinterpret_cast<cAnimatedModel*>(unit->mpShape)));
    int hit = 0;
    sContactSpace contactSpace;
    contactSpace.construct();
    u16 kind;
    sContactInfo* info = contactInfoGetLinkedInfo(shape->mSolid->mpInfo, &kind);
    if (info) {
        sBounds box;
        boundsCopy(&box, &info->mBox.mMin);
        cMatrix4x4 matrix;
        matrixCopyByFloats(&matrix, reinterpret_cast<cMatrix4x4*>(&shape->mSolid->mTransform));
        f32 scale = vec3Length(reinterpret_cast<sVector4*>(matrix.m[0]));
        sVector4 centre;
        __ct__8sVector4Fv(&centre);
        vec4ScaleInPlace(&box.mMin, scale);
        vec4ScaleInPlace(&box.mMax, scale);
        vec3DivideInPlace(reinterpret_cast<sVector4*>(matrix.m[0]), scale);
        vec3DivideInPlace(reinterpret_cast<sVector4*>(matrix.m[2]), scale);
        vec3DivideInPlace(reinterpret_cast<sVector4*>(matrix.m[1]), scale);
        matrixTransformDirection(&info->mOffset, reinterpret_cast<sMatrix*>(&matrix), &centre);
        vec3AddInPlace(reinterpret_cast<sVector4*>(matrix.m[3]), &vec4ScaleInto(centre, scale));
        hit = collisionBoxVsShape(&box, reinterpret_cast<sMatrix*>(&matrix), unit->mpShape, reinterpret_cast<sContact*>(&contactSpace));
        if (hit) {
            away.y = 0.0f;
        }
    }
    if (hit) {
        vec3Normalize(&away);
        sVector4 velocity;
        vec4CopyByFloats(&velocity, unit->getVelocity());
        f32 closing = vec3Dot(&away, &velocity);
        if (closing > 0.0f) {
            sVector4 push = vec4ScaleInto(vec4Scale(away, -closing), 1.97f);
            if (push.y < 0.0f) {
                push.y = 0.0f;
            }
            push.w = 1.0f;
            matrixInverseTransformDirection(&push, objectGetMatrix(unit->getBody()), &push);
            sVector4 moved;
            vec4CopyByFloats(&moved, unitGetLocalVelocity(unit));
            vec3AddInPlace(&moved, &push);
            unitSetLocalVelocity(unit, &moved);
            int player = unitGetPlayer(reinterpret_cast<cUnit*>(unit)) != 0;
            flying = 1;
            if (unit->getGroupType() != 2 && unit->getGroupType() != 3) {
                flying = 0;
            }
            if (player || !flying) {
                f32 resistance = vehicleDamageGetRamResistance(physicsObjectGetBase(unit));
                unit->takeDamage(unit, 7, (int)(closing * physicsObjectGetBase(unit)->mObjectCollisionDamageRate / resistance), 0, 1.0f);
            }
        }
    }
}

// ---- cFlightData ----

REFLECT_REGISTER_PROPERTY(cFlightData)

REFLECT_SAVE(cFlightData)

REFLECT_CREATE(cFlightData)

REFLECT_ISKINDOF(cFlightData, cEntity)

REFLECT_RESOLVE(cFlightData, cEntity)

REFLECT_GET_CLASS(cFlightData)

REFLECT_PROPERTIES(cFlightData, cEntity)

// ---- cAirVehiclePhysicsBase ----

REFLECT_REGISTER_PROPERTY(cAirVehiclePhysicsBase)

REFLECT_SAVE(cAirVehiclePhysicsBase)

REFLECT_CREATE(cAirVehiclePhysicsBase)

REFLECT_ISKINDOF(cAirVehiclePhysicsBase, cEntity)

REFLECT_RESOLVE(cAirVehiclePhysicsBase, cEntity)

REFLECT_GET_CLASS(cAirVehiclePhysicsBase)

REFLECT_PROPERTIES(cAirVehiclePhysicsBase, cEntity)

// exported but read nowhere
extern const u32 kAirVehiclePhysicsZero;
__declspec(export) const u32 kAirVehiclePhysicsZero = 0;

cFlightData::cFlightData() {
    mLongitudinalAirDrag = 0.99967f;
    mLateralAirDrag = 0.995f;
    mZAccln = 0.75f;
    mForwardMaxSpeed = 50.0f;
    mForwardMinSpeed = 10.0f;
    mBackwardMaxSpeed = 20.0f;
    mCruiseSpeed = 30.0f;
    mStrafeAccln = 0.5f;
    mStrafeTopSpeed = 3.0f;
    mVerticalDrag = 0.99f;
    mYAccln = 0.5f;
    mUpTopSpeed = 0.2f;
    mDownTopSpeed = 2.0f;
    mMaxRotnRate = 1.5f;
    mMaxTiltForward = 1.0f;
    mCruiseTiltForward = 0.75f;
    mMaxTiltBackward = 1.0f;
    mCruiseTiltBackward = 0.75f;
    maxTiltSideways = 0.5f;
    mCruiseTiltSideways = 0.33f;
    mBankFactor = 0.1f;
    mTiltSpeedFactor = 0.2f;
    mMaxAimingTilt = 0.25f;
    mfMaxPlayerAimingTilt = 1.396f;
    mMinHAG = 10.0f;
    mCruiseHAG = 30.0f;
    mMaxHAG = 150.0f;
    mMinHAT = -3.0f;
    mMaxHAT = 3.0f;
    mMinBladeSpeed = 0.1f;
    mMaxBladeSpeed = 0.9f;
    mWindupAccln = 0.025f;
    mLookAhead = 1.0f;
    mLandingHAG = 11.0f;
    mBarrelRollDuration = 0.0f;
    mBarrelRollInterval = 2.5f;
    mBarrelRollSideSlip = 6.0f;
    mBarrelRollRadius = 5.0f;
    mBarrelRollInputModifier = 0.25f;
}

int cFlightData::getPool() {
    return 0;
}

void cFlightData::endCreate() {
}

// the blade speeds kept in [0.001, 0.5] and [1.5, 5]
void cFlightData::onLevelLoaded() {
    mMinBladeSpeed = clampInPlace(mMinBladeSpeed, 0.001f, 0.5f);
    mMaxBladeSpeed = clampInPlace(mMaxBladeSpeed, 1.5f, 5.0f);
}

// the accelerations and the rotation rate are given per second; stored per frame
void cFlightData::onPropertyChanged(const cFxString& name, int) {
    if (name.mpRep == cFxString("mZAccln").mpRep) {
        f32 dt = gFrameTime;
        mZAccln = mZAccln * dt;
    }
    if (name.mpRep == cFxString("mStrafeAccln").mpRep) {
        f32 dt = gFrameTime;
        mStrafeAccln = mStrafeAccln * dt;
    }
    if (name.mpRep == cFxString("mYAccln").mpRep) {
        f32 dt = gFrameTime;
        mYAccln = mYAccln * dt;
    }
    if (name.mpRep == cFxString("mMaxRotnRate").mpRep) {
        f32 dt = gFrameTime;
        mMaxRotnRate = mMaxRotnRate * dt;
    }
    if (name.mpRep == cFxString("mWindupAccln").mpRep) {
        f32 dt = gFrameTime;
        mWindupAccln = mWindupAccln * dt;
    }
}

int cAirVehiclePhysicsBase::getPool() {
    return 0;
}

void cAirVehiclePhysicsBase::endCreate() {
}

void cAirVehiclePhysicsBase::onLevelLoaded() {
}

void cAirVehiclePhysicsBase::onPropertyChanged(const cFxString& name, int) {
    if (name.mpRep == cFxString("mFallingSpinAcc").mpRep) {
        f32 dt = gFrameTime;
        mFallingSpinAcc = mFallingSpinAcc * dt;
    }
    if (name.mpRep == cFxString("mFallingVertAcc").mpRep) {
        f32 dt = gFrameTime;
        mFallingVertAcc = mFallingVertAcc * dt;
    }
}

// ---- the flight controller ----

cAirVehiclePhysics::cAirVehiclePhysics(cAirVehiclePhysicsBase* physics) {
    mpUnit = 0;
    mHasUnit = 0;
    mPitch = 0.0f;
    mHeading = 0.0f;
    mVerticalSpeed = 0.0f;
    mForwardSpeed = 0.0f;
    mStrafeSpeed = 0.0f;
    mTurnSpeed = 0.0f;
    mTiltSpeed = 0.0f;
    mRollMode = 3;
    mRollStartTime = 0.0f;
    mRollAngle = 0.0f;
    mpPhysics = physics;
    psCopyVec4(&mRollOffset, &gOrigin);
}

cAirVehiclePhysics::~cAirVehiclePhysics() {
}

void cAirVehiclePhysics::setUnit(cAirVehicle* unit) {
    mpUnit = unit;
    mHasUnit = 1;
}

// while the vehicle is rolled or pitched (x and z of its angles), both fall by 5 % a frame and its body is turned
// again from the identity by the angles (y, then x, then -z), keeping its position; then flags 0x60000 of the vehicle
// are set
void cAirVehiclePhysics::levelOut() {
    cAirVehicle* unit = mpUnit;
    sVector3 angles = unit->mFlightAngles;
    if (angles.x * angles.x + angles.z * angles.z > 1e-4f) {
        angles.x = angles.x * kNearlyOne;
        angles.z = angles.z * kNearlyOne;
        sProbeBody* body = unit->getBody();
        sVector4 position;
        position.x = body->mTransform[3][0];
        position.y = body->mTransform[3][1];
        position.z = body->mTransform[3][2];
        position.w = body->mTransform[3][3];
        *(cMatrix4x4*)body->mTransform = gIdentityMatrix;
        turnAboutY(body->mTransform[0], angles.y);
        psTurnRowsPairsHigh(body->mTransform[1], angles.x);
        f32 roll = -angles.z;
        f32 sine = sin(roll);
        f32 cosine = cos(roll);
        psTurnRowsPairsHighZSinCos(body->mTransform[0], sine, cosine);
        psCopyVec4(body->mTransform[3], &position);
        body->mTransform[3][3] = 1.0f;
        mpUnit->mFlightAngles = angles;
    }
    mpUnit->mFlags |= 0x60000;
}

// how far the speed is below the cruise speed
static inline f32 belowCruise(const sVector4* velocity, const cFlightData* data) { return -(velocity->z - data->mCruiseSpeed); }

// the forward speed (velocity z) from the stick: a player's vehicle accelerates by the input up to the
// forward and down to the backward top speed (a vehicle with a minimum speed stays above it and is pulled towards its
// cruise speed); another's speed follows the input's target; then the air drag
void cAirVehiclePhysics::updateForwardSpeed(f32 input, sVector4* velocity) {
    cAirVehiclePhysicsBase* physics = mpPhysics;
    f32 step;
    if (unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)mpUnit)) {
        cFlightData* data = physics->mFlightMode;
        step = data->mZAccln * input;
        if (velocity->z + step > data->mForwardMaxSpeed) {
            step = data->mForwardMaxSpeed - velocity->z;
            if (step < 0.0f) { step = 0.0f; }
        }
        if (0.0f == data->mForwardMinSpeed) {
            if (velocity->z + step < -data->mBackwardMaxSpeed) {
                step = -data->mBackwardMaxSpeed - velocity->z;
                if (step > 0.0f) {
                    step = 0.0f;
                }
            }
        } else {
            if (velocity->z + step < data->mForwardMinSpeed) {
                step = data->mForwardMinSpeed - velocity->z;
                if (step > data->mZAccln) {
                    step = data->mZAccln;
                }
            }
            if (!mpUnit->mbHoverHeld) {
                f32 pull = clampByOd(belowCruise(velocity, data), -0.25f, 0.25f);
                step = pull * data->mZAccln + step;
            }
        }
        velocity->z = velocity->z + step;
    } else {
        f32 target;
        if (input > 0.0f) {
            target = physics->mFlightMode->mForwardMaxSpeed * input;
        } else {
            target = physics->mFlightMode->mBackwardMaxSpeed * input;
        }
        cFlightData* data = physics->mFlightMode;
        step = target - velocity->z;
        if (0.0f == data->mForwardMinSpeed) {
            const cFlightData* limits = data;
            step = clampByOd(step, -data->mZAccln, limits->mZAccln);

        } else {
            f32 accln = data->mZAccln;
            if (velocity->z > data->mCruiseSpeed) {
                accln *= 0.25f;
            } else {
                accln = accln * (0.25f + 0.75f * (data->mCruiseSpeed - velocity->z) /
                                             (data->mCruiseSpeed - data->mForwardMinSpeed));
            }
            step = clampByOd(step, -0.1f, accln);
        }
        velocity->z = velocity->z + step;
    }
    if (0.0f == physics->mFlightMode->mForwardMinSpeed) {
        mPitchTarget = 0.25f * (physics->mFlightMode->mMaxTiltForward * step);
    }
    bool controlled = false;
    cAirVehicle* unit = mpUnit;
    cPlayerControllerView* player = (cPlayerControllerView*)unit->mpPlayer;
    if (player && player->mbCanUseCursor) {
        controlled = true;
    }
    if (controlled || !unit->mbHoverHeld) {
        velocity->z = velocity->z * physics->mFlightMode->mLongitudinalAirDrag;
    }
}

// the sideways speed from the stick: towards the strafe top speed by the strafe acceleration (the side tilt
// target the full tilt meanwhile, the cruise tilt once there and slowing by the drag); no input or an input
// against the speed slows it by the lateral drag
void cAirVehiclePhysics::updateStrafeSpeed(f32 input, f32* speed) {
    cAirVehiclePhysicsBase* physics = mpPhysics;
    if (input) {
        cFlightData* data = physics->mFlightMode;
        f32 target = data->mStrafeTopSpeed * input;
        if (input > 0.0f) {
            if (target >= *speed) {
                f32 faster = *speed + data->mStrafeAccln;
                f32 d = target - faster;
                *speed = d >= 0.0f ? faster : target;
                mBankTarget = physics->mFlightMode->maxTiltSideways * input;
            } else {
                *speed = *speed * data->mLateralAirDrag;
                mBankTarget = physics->mFlightMode->mCruiseTiltSideways * input;
            }
        } else {
            if (target <= *speed) {
                f32 faster = *speed - data->mStrafeAccln;
                f32 d = faster - target;
                *speed = d >= 0.0f ? faster : target;
                mBankTarget = physics->mFlightMode->maxTiltSideways * input;
            } else {
                *speed = *speed * data->mLateralAirDrag;
                mBankTarget = physics->mFlightMode->mCruiseTiltSideways * input;
            }
        }
        if ((input < 0.0f ? -1 : 1) != (*speed < 0.0f ? -1 : 1)) {
            *speed = *speed * physics->mFlightMode->mLateralAirDrag;
        }
    } else {
        mBankTarget = 0.0f;
        *speed = *speed * physics->mFlightMode->mLateralAirDrag;
    }
}

// when the vehicle sets air flag 8, the pitch target goes towards its aim pitch by at
// most the aiming tilt, kept within 60 degrees
void cAirVehiclePhysics::updateAimPitch() {
    cAirVehicle* unit = mpUnit;
    if (unit->mAirFlags & 8) {
        unit->mAirFlags &= ~8;
        cAirVehiclePhysicsBase* physics = mpPhysics;
        if (!mPitchTarget) {
            f32 aim = mpUnit->mAimPitch;
            mPitchTarget = aim;
            const f32& max = physics->mFlightMode->mMaxAimingTilt;
            mPitchTarget = clampInPlace(aim, -max, physics->mFlightMode->mMaxAimingTilt);
        } else {
            f32 step = mpUnit->mAimPitch - mPitchTarget;
            const f32& max = physics->mFlightMode->mMaxAimingTilt;
            step = clampInPlace(step, -max, physics->mFlightMode->mMaxAimingTilt);
            mPitchTarget = clampByOd(mPitchTarget + step, -1.0471976f, 1.0471976f);
        }
    }
}

// the wobble push cleared
static inline void clearToOrigin(sVector4& v) {
    psCopyVec4HiFirst(&v, &gOrigin);
}

// a body row times the sine of a phase
static inline sVector4 rowBySine(const sVector4& row, f32 phase) {
    return psScale4Pairs(row, (f32)sin(phase));
}

// a vehicle with unit flag 8 wobbles: three phases advance by a random 0.9-1.1
// of their rates; the rows of the body times the sines times 20 make the wobble push, the first and the last
// cosine add to the roll and pitch targets; the push is added to the position
void cAirVehiclePhysics::wobble(sVector4* position) {
    sProbeBody* body = mpUnit->getBody();
    if (mpUnit->mUnitFlags & 8) {
        f32 dt = gFrameTime;
        clearToOrigin(mpUnit->cAirVehicleController::mWobbleOffset);
        mpUnit->cAirVehicleController::mWobblePhases.x = 0.29670596f * dt * (0.9f + randomFloatBelow(0.2f)) + mpUnit->cAirVehicleController::mWobblePhases.x;
        if (mpUnit->cAirVehicleController::mWobblePhases.x > 6.2831855f) {
            mpUnit->cAirVehicleController::mWobblePhases.x = mpUnit->cAirVehicleController::mWobblePhases.x - 6.2831855f;
        }
        psAddVec3ToStoreZHi(&mpUnit->cAirVehicleController::mWobbleOffset, &psScale4(rowBySine(*(sVector4*)body->mTransform[0], mpUnit->cAirVehicleController::mWobblePhases.x), 20.0f));
        mBankTarget = 0.12217305f * (f32)cos(mpUnit->cAirVehicleController::mWobblePhases.x) + mBankTarget;
        mpUnit->cAirVehicleController::mWobblePhases.y = 0.19198622f * dt * (0.9f + randomFloatBelow(0.2f)) + mpUnit->cAirVehicleController::mWobblePhases.y;
        if (mpUnit->cAirVehicleController::mWobblePhases.y > 6.2831855f) {
            mpUnit->cAirVehicleController::mWobblePhases.y = mpUnit->cAirVehicleController::mWobblePhases.y - 6.2831855f;
        }
        psAddVec3ToStoreZHi(&mpUnit->cAirVehicleController::mWobbleOffset, &psScale4(rowBySine(*(sVector4*)body->mTransform[1], mpUnit->cAirVehicleController::mWobblePhases.y), 20.0f));
        mpUnit->cAirVehicleController::mWobblePhases.z = 0.29670596f * dt * (0.9f + randomFloatBelow(0.2f)) + mpUnit->cAirVehicleController::mWobblePhases.z;
        if (mpUnit->cAirVehicleController::mWobblePhases.z > 6.2831855f) {
            mpUnit->cAirVehicleController::mWobblePhases.z = mpUnit->cAirVehicleController::mWobblePhases.z - 6.2831855f;
        }
        psAddVec3ToStoreZHi(&mpUnit->cAirVehicleController::mWobbleOffset, &psScale4(rowBySine(*(sVector4*)body->mTransform[2], mpUnit->cAirVehicleController::mWobblePhases.z), 20.0f));
        mPitchTarget = 0.08726646f * (f32)cos(mpUnit->cAirVehicleController::mWobblePhases.z) + mPitchTarget;
        psAddVec3To(position, &mpUnit->cAirVehicleController::mWobbleOffset);
    }
}

// the body is kept above the ground height; a vehicle sinking onto the ground is
// set on it, hovering at the cruise height unless it can land; a vehicle following an action takes the
// height of the action above the ground as its hover height
void cAirVehiclePhysics::keepAboveGround() {
    sProbeBody* body = mpUnit->getBody();
    f32 altitude = mpUnit->mPrevGroundHeight;
    f32 ground = mpUnit->cUnit::mGroundHeight;
    body->mTransform[3][1] = maxByDifference(body->mTransform[3][1], ground);
    ground = mpUnit->cUnit::mGroundHeight;
    if (altitude < 0.0f && ground >= 0.0f) {
        body->mTransform[3][1] = ground;
        if (!mpUnit->getAirController()->isGroundState()) {
            f32 hover = mpPhysics->mFlightMode->mCruiseHAG;
            mpUnit->mCruiseHeight = hover;
            body->mTransform[3][1] = body->mTransform[3][1] + hover;
        } else {
            mpUnit->mCruiseHeight = 0.0f;
        }
    }
    if (unitGetActions((cPhysicsObject*)mpUnit)->mpObject &&
        ((cFollowWaypointOrder*)unitGetActions((cPhysicsObject*)mpUnit)->mpObject)->isFollowingWaypoints()) {
        mpUnit->mCruiseHeight = ((cFollowWaypointOrder*)unitGetActions((cPhysicsObject*)mpUnit)->mpObject)->getHeight() - ground;
    }
}

// angle moved toward target by speed
static inline void tiltToward(f32& angle, f32 target, f32 speed) {
    angle = speed * (target - angle) + angle;
}

// the pitch (x) and roll (z) of the vehicle follow the pitch and bank targets by the tilt speed factor (1.5
// times as fast when not live), the body turned by them about x and z; a vehicle with a minimum speed banks into the
// turn and loses pitch with the roll
void cAirVehiclePhysics::applyTilts() {
    sProbeBody* body = mpUnit->getBody();
    f32 factor = mpPhysics->mFlightMode->mTiltSpeedFactor;
    if (!objectIsLive(mpUnit)) {
        factor *= 1.5f;
    }
    sVector3 angles = mpUnit->mFlightAngles;
    if (0.0f == mpPhysics->mFlightMode->mForwardMinSpeed) {
        angles.x = factor * (mPitchTarget - angles.x) + angles.x;
        psTurnRowsPairsHigh(body->mTransform[1], angles.x);
        angles.z = factor * (mBankTarget - angles.z) + angles.z;
        f32 roll = -angles.z;
        psTurnRowsPairsHighZ(body->mTransform[0], roll);
    } else {
        if (0.0f == mpUnit->mVelocity.z) {
            tiltToward(angles.x, mPitchTarget, factor);
        } else {
            tiltToward(angles.x, mPitchTarget, 0.2f);
        }
        angles.z = factor * (mBankTarget - angles.z) + angles.z;
        f32 roll = -angles.z + mRollAngle;
        psTurnRowsPairsHighZ(body->mTransform[0], roll);
        f32 level = 1.0f;
        if (objectIsLive(mpUnit)) {
            level = level - __fabsf(angles.z);
        }
        level = unitClamp(level);
        f32 pitch = level * angles.x;
        psTurnRowsPairsHigh(body->mTransform[1], pitch);
    }
    mpUnit->mFlightAngles = angles;
}

// the vertical speed grows by the climb input (w) times the vertical acceleration (scaled by the speed over the
// minimum speed for a vehicle with one, at least 2); a hovering vehicle in state 2 also pitches with it
void cAirVehiclePhysics::updateClimb(const sVector4* input, sVector4*) {
    f32 speed;
    cAirVehiclePhysicsBase* physics = mpPhysics;
    f32 turn = input->w;
    if (__fabsf(turn) > 0.0f) {
        cFlightData* data = physics->mFlightMode;
        if (data->mForwardMinSpeed == 0.0f) {
            mVerticalSpeed = data->mYAccln * turn + mVerticalSpeed;
        } else {
            speed = maxByDifference(2.0f, mpUnit->cUnit::mSpeed);
            f32 climbRate = data->mYAccln * speed / data->mForwardMinSpeed;
            mVerticalSpeed = climbRate * turn + mVerticalSpeed;
        }
    }
    if (0.0f == physics->mFlightMode->mForwardMinSpeed) {
        f32 x;
        f32 pitch;
        if (mpUnit->getAirController()->mFlightState == 2) {
            pitch = physics->mFlightMode->mMaxTiltForward * input->w;
        } else {
            pitch = 0.0f;
        }
        x = mpUnit->mFlightAngles.x;
        pitch -= x;
        f32 d = pitch - 0.17453294f;
        pitch = d >= 0.0f ? 0.17453294f : pitch;
        if (mpUnit->cAirVehicleController::mFlightState == 2) {
            mPitchTarget = pitch + x;
        }
    }
}

// the turn: the yaw rate (the angular velocity's y) is the turn input times the maximum rotation rate (1.5
// times as fast in action state 1), through the pad's ramp for a local player, where a vehicle with a minimum
// speed turns only as far as it banks; such a vehicle also slides sideways out of the turn. The rate is kept within
// +-0.06 on all three axes, the heading wrapped to +-pi and pushed into the heading history; the
// bank target grows with the turn (for a local player the larger of 7.5 times the input and the rate's share).
void cAirVehiclePhysics::updateYaw(f32 input) {
    cAirVehiclePhysicsBase* physics = mpPhysics;
    sVector4 spin = mpUnit->cUnit::mAngularVelocity;
    int local = unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)mpUnit);
    f32 rate = physics->mFlightMode->mMaxRotnRate;
    if (mpUnit->getActionState() == 1) {
        rate *= 1.5f;
    }
    if (local) {
        f32 limit = 0.3f * gPlayerSettings->MAX_AIM_TURN_ANGLE_PER_FRAME;
        f32 turn = input;
        if (0.0f != physics->mFlightMode->mForwardMinSpeed) {
            if (turn * mpUnit->mFlightAngles.z < 0.0f) {
                turn = 0.0f;
            } else {
                turn *= (f32)__fabs(mpUnit->mFlightAngles.z) / physics->mFlightMode->maxTiltSideways;
            }
        }
        controllerRampTurnInput((cPlayerController*)mpUnit->cUnit::mpPlayer, &turn, 0, physics->mFlightMode->mMaxRotnRate, limit,
                    mpUnit->mFlightAngles.y);
        spin.y = turn;
    } else {
        spin.y = rate * input;
    }
    if (0.0f != mpPhysics->mFlightMode->mForwardMinSpeed &&
        (!local || ((cPlayerController*)mpUnit->cUnit::mpPlayer)->mbAimLocked == 0)) {
        sVector4 velocity = mpUnit->cUnit::mLocalVelocity;
        f32 slip = 0.01f * velocity.x;
        f32 drift = velocity.z * (f32)sin(slip);
        if (velocity.x * drift < 0.0f) {
            drift = 0.0f;
        }
        velocity.x = velocity.x - drift;
        psCopyVec4(&mpUnit->cUnit::mLocalVelocity, &velocity);
        spin.y = 0.5f * slip + spin.y;
    }
    spin.x = clampInPlace(spin.x, -0.06f, 0.06f);
    spin.y = clampInPlace(spin.y, -0.06f, 0.06f);
    spin.z = clampInPlace(spin.z, -0.06f, 0.06f);
    unitSetAngularVelocity((cPhysicsObject*)mpUnit, &spin);
    sVector3 angles = mpUnit->mFlightAngles;
    angles.y = angles.y + spin.y;
    if (angles.y > 3.1415927f) {
        angles.y = angles.y - 6.2831855f;
    } else if (angles.y < -3.1415927f) {
        angles.y += 6.2831855f;
    }
    mHeading = angles.y;
    mpUnit->mFlightAngles = angles;
    if (local && ((cPlayerController*)mpUnit->cUnit::mpPlayer)->mbAimLocked) {
        angleHistoryPush(&mpUnit->mYawHistory, angles.y);
        angleHistoryBlendToNewest(&mpUnit->mYawHistory, 0.35f);
    } else {
        angleHistoryPush(&mpUnit->mYawHistory, angles.y);
    }
    f32 bank;
    sVector4* velocity;
    if (local) {
        velocity = &mpUnit->cUnit::mLocalVelocity;
        f32 forward = velocity->z / physics->mFlightMode->mForwardMaxSpeed;
        f32 maxRotnRate = physics->mFlightMode->mMaxRotnRate;
        f32 byInput = 7.5f * input;
        f32 rateShare = input / maxRotnRate;
        f32 byRate = rateShare * (0.67f * forward);
        bank = std::fabs(byRate) <= std::fabs(byInput) ? byInput : byRate;
    } else {
        velocity = &mpUnit->cUnit::mLocalVelocity;
        bank = input / rate * (0.67f * (velocity->z / mpPhysics->mFlightMode->mForwardMaxSpeed));
    }
    bank = clampInPlace(bank, -1.0f, 1.0f);
    bank = bank * mpPhysics->mFlightMode->mBankFactor;
    if (0.0f == physics->mFlightMode->mForwardMinSpeed) {
        bank = bank * (velocity->z / physics->mFlightMode->mForwardMaxSpeed);
    }
    mBankTarget += bank;
    cFlightData* data = mpPhysics->mFlightMode;
    const f32& max = data->maxTiltSideways;
    mBankTarget = clampInPlace(mBankTarget, -max, data->maxTiltSideways);
}

// the copy of a probe record: member by member, the
// vectors as floats, the cells as one halfword, the colour byte by byte; the padding is not copied
static inline void vec4CopyFloats(sVector4& d, const sVector4& s) {
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
    d.w = s.w;
}

static inline void probeCopy(cGroundProbe& d, const cGroundProbe& s) {
    vec4CopyFloats(d.mStart, s.mStart);
    vec4CopyFloats(d.mAim, s.mAim);
    vec4CopyFloats(d.mHit.mPosition, s.mHit.mPosition);
    vec4CopyFloats(d.mHit.mNormal, s.mHit.mNormal);
    d.mHit.mMask = s.mHit.mMask;
    d.mHit.mFlags = s.mHit.mFlags;
    d.mHit.mCells = s.mHit.mCells;
    d.mHit.mColour[0] = s.mHit.mColour[0];
    d.mHit.mColour[1] = s.mHit.mColour[1];
    d.mHit.mColour[2] = s.mHit.mColour[2];
    d.mHit.mColour[3] = s.mHit.mColour[3];
    d.mHit.mpObject = s.mHit.mpObject;
    vec4CopyFloats(d.mEnd, s.mEnd);
    d.mObjectId = s.mObjectId;
    d.mScale = s.mScale;
    d.mFlag = s.mFlag;
    d.mpOwner = s.mpOwner;
    d.mSurface = s.mSurface;
}

// the body's height (row 3 y)
static inline f32 heightOf(const sProbeBody* body) { return body->mTransform[3][1]; }

// the ground collision damage: the impact speed (at most 5) times the rate and the strength, over the ramming resistance;
static inline int groundCollisionDamage(const sAirVehicleBase* base, f32 speed, f32 strength) {
    f32 hard = minByDifference(5.0f, speed);
    f32 resistance = base->mRammingResistance;
    return (int)(hard * (base->mGroundCollisionDamageRate * strength) / resistance);
}

// the ground under the vehicle (the last ground height is kept): the movement controller's probe
// (5 units down) and the impact speed; a hit in state 3 on a pickable destroyable object whose model's
// bottom lies within the object's height lets the vehicle settle on top of it (no lower than its top minus the model's
// height, 5 above), otherwise it rises with the hit; a local player's vehicle takes ground collision damage. A vehicle
// below the ground (negative height above it) gets the minimum height under its body.
void cAirVehiclePhysics::probeGround() {
    cAirVehicle* unit;
    f32 depth = -1.0f;
    f32 reach = 5.0f;
    mpUnit->mPrevGroundHeight = mpUnit->cUnit::mGroundHeight;
    mpUnit->getAirController()->traceGroundHeight(reach, &depth);
    sProbeBody* body = mpUnit->getBody();
    sVector4 normal;
    f32 speed;
    sVector4 point;
    f32 impact = airVehicleFindGroundContact(mpUnit, &point, &speed, &normal);
    if (impact > 0.0f && mpUnit->getAirController()->mFlightState == 3) {
        int onObject = 0;
        sGroundProbeSpace space;
        cGroundProbe& probe = *reinterpret_cast<cGroundProbe*>(&space);
        probeCopy(probe, *&mpUnit->cAirVehicleController::mProbe);
        cObjectHeader* found = cReflectionManager::get().findObject(*reinterpret_cast<cObjectId*>(&probe.mObjectId));
        cWorldObject* object = found ? static_cast<cWorldObject*>(found) : 0;
        cDestroyableObject* building = 0;
        if (object && object->isKindOf(&cDestroyableObject::sClass) &&
            (static_cast<cDestroyableObject*>(object)->mPickFlags & 1)) {
            building = static_cast<cDestroyableObject*>(object);
            onObject = 1;
        }
        int settle = 0;
        if (onObject) {
            f32 ground = probe.mHit.mPosition.y;
            unit = mpUnit;
            cAnimatedModel* model = unit->getModel();
            f32 bottom = model->mpResource->mMin.y + unit->mPosition.y;
            f32 top = ground;
            if (building->mpChainHead) {
                top = building->mBounds.mMin.y + building->mpChainHead->mPosition.y;
            }
            if (bottom > ground && bottom < top) {
                settle = 1;
            }
        }
        if (unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)mpUnit)) {
            mpUnit->takeDamage(1.0f, mpUnit, 7, groundCollisionDamage(mpUnit->mBase, speed, __fabsf(impact)), 0);
        }
        sVector4 velocity = *mpUnit->getVelocity();
        if (settle) {
            body->mTransform[3][1] = body->mTransform[3][1] - 0.1f * speed;
            f32 top = probe.mHit.mPosition.y;
            if (building->mpChainHead) {
                top = building->mBounds.mMin.y + building->mpChainHead->mPosition.y;
            }
            unit = mpUnit;
            cAnimatedModel* model = unit->getModel();
            f32 modelTop = model->mpResource->mMax.y + unit->mPosition.y;
            f32 height = modelTop - body->mTransform[3][1];
            body->mTransform[3][1] = minByDifference(heightOf(body), top - (height + gVehicleSettleClearance));
            velocity.y = minByDifference(velocity.y, 0.0f);
            unitSetVelocity((cPhysicsObject*)mpUnit, &velocity);
        } else {
            body->mTransform[3][1] = 0.1f * speed + body->mTransform[3][1];
        }
    }
    cAirVehiclePhysicsBase* physics = mpPhysics;
    if (mpUnit->cUnit::mGroundHeight < 0.0f) {
        mpUnit->cUnit::mGroundHeight = body->mTransform[3][1] - physics->mFlightMode->mMinHAG;
    }
}

// a hovering vehicle's climb input (w) drifts: one frame in ten it moves by up to +-0.005, and it fades by 2 % a
// frame
void cAirVehiclePhysics::flutter(sVector4* controls) {
    if (randomFloatBelow(10.0f) < 1.0f) {
        controls->w = controls->w + (randomFloatBelow(0.01f) - 0.005f);
    }
    controls->w *= 0.98f;
}

static inline f32 groundHeightOf(const cAirVehicle* unit) { return unit->cUnit::mGroundHeight; }
static inline f32 maxHeightAboveGround(const cAirVehiclePhysicsBase* physics) { return physics->mFlightMode->mMaxHAG; }
static inline f32 minHeightAboveGround(const cAirVehiclePhysicsBase* physics) { return physics->mFlightMode->mMinHAG; }
static inline f32 climbOf(const sVector4* controls) { return controls->w; }

static inline sVector4* controlsOf(cAirVehicle* unit) {
    return reinterpret_cast<sVector4*>(unit->cAirVehicleControls::mInputs);
}

// Updates the vehicle for one frame. A vehicle that can land only probes the ground and
// levels out. Otherwise the controls (x strafe, y turn, z forward, w climb) are limited by the
// heights above the ground, the speeds follow them in the vehicle's frame, and the body is rebuilt: the heading
// alone, the velocity taken into the world (with the climb speed on y), the position moved by it, the
// wobble, the barrel roll and the tilts on top; the climb angle pitches the vehicle (and the pitch target for one with a
// minimum speed). The speed is the velocity's length.
void cAirVehiclePhysics::update() {
    f32 pitch;
    cAirVehiclePhysicsBase* physics;
    if (mpUnit->getAirController()->isGroundState()) {
        if (objectIsLive(mpUnit)) {
            probeGround();
            levelOut();
        }
        return;
    }
    sVector4* controls = controlsOf(mpUnit);
    if (mpUnit->getAirController()->mFlightState == 3) {
        if (mpUnit->mPosition.y >= groundHeightOf(mpUnit) + maxHeightAboveGround(mpPhysics) && climbOf(controls) > 0.0f) {
            controls->w = minByDifference(controls->w, -0.25f);
        }
        if (mpUnit->mPosition.y <= groundHeightOf(mpUnit) + minHeightAboveGround(mpPhysics) && climbOf(controls) < 0.0f) {
            controls->w = maxByDifference(controls->w, 0.25f);
        }
    }
    if (mpUnit->getAirController()->mFlightState == 3) {
        flutter(controls);
    }
    if (isRolling()) {
        scaleInPlace(controls, mpPhysics->mFlightMode->mBarrelRollInputModifier);
    }
    mPitchTarget = kVec3Zero.x;
    mYawTarget = kVec3Zero.y;
    mBankTarget = kVec3Zero.z;
    sVector4 velocity = mpUnit->cUnit::mLocalVelocity;
    unitIsCommandedByLocalPlayer(gPlayerControllers, (cPhysicsObject*)mpUnit);
    updateClimb(controls, &velocity);
    physics = mpPhysics;
    if (objectIsLive(mpUnit)) {
        velocity.y *= physics->mFlightMode->mVerticalDrag;
        velocity.y = clampInPlace(velocity.y, -physics->mFlightMode->mDownTopSpeed, physics->mFlightMode->mUpTopSpeed);
    }
    updateForwardSpeed(controls->z, &velocity);
    updateAimPitch();
    updateStrafeSpeed(controls->x, &velocity.x);
    if (mpUnit->getAirController()->mFlightState != 3) {
        velocity.x *= 0.97f;
        velocity.z *= 0.97f;
    }
    f32 forward = velocity.z;
    psCopyVec4HiFirst(&mpUnit->cUnit::mLocalVelocity, &velocity);
    updateYaw(controls->y);
    sProbeBody* body = mpUnit->getBody();
    if (mpUnit->mUnitFlags & 8) {
        psSubVec3FromCz(body->mTransform[3], &mpUnit->cAirVehicleController::mWobbleOffset);
    }
    psSubVec3FromCz(body->mTransform[3], &mRollOffset);
    int lifted = 0;
    if (mpUnit->getAirController()->mFlightState == 3) {
        lifted = avoidObstacles((cPhysicsObject*)mpUnit);
    } else {
        const void* origin = &gOrigin;
        psCopyVec4(&mNudge, origin);
    }
    sVector4 position = *reinterpret_cast<sVector4*>(body->mTransform[3]);
    *reinterpret_cast<cMatrix4x4*>(body->mTransform) = gIdentityMatrix;
    f32* rows = body->mTransform[0];
    f32 angle = mHeading;
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    psMatrixRotateYRow0FirstSinCosRows(rows, rows + 10, rows + 8, rows + 2, sine, cosine);
    sVector4 world;
    psCutPad(body);
    psXformDir3RowsW(&world, &mpUnit->cUnit::mLocalVelocity, rows, rows + 8, rows + 2, rows + 10);
    if (lifted) {
        f32 vy = mpUnit->cUnit::mLocalVelocity.y;
        if (vy > 0.0f) {
            mVerticalSpeed = maxByDifference(mVerticalSpeed, vy);
        } else if (vy < 0.0f) {
            mVerticalSpeed = minByDifference(mVerticalSpeed, vy);
        }
    }
    world.y = world.y + mVerticalSpeed;
    mVerticalSpeed = mVerticalSpeed * gVehicleClimbSpeedFade;
    f32 speed = __fabsf(forward);
    if (0.0f == physics->mFlightMode->mForwardMinSpeed) {
        if (speed < 25.0f) {
            speed = 25.0f;
        }
    } else {
        if (speed < physics->mFlightMode->mForwardMinSpeed) {
            speed = physics->mFlightMode->mForwardMinSpeed;
        }
    }
    f32 ratio = world.y / speed;
    ratio = clampByNamedDifferences(ratio, -0.7f, 0.7f);
    f32 climbAngle = asin(ratio);
    pitch = mPitch;
    pitch *= 0.9f;
    mPitch = pitch - 0.08f * climbAngle;
    if (0.0f != physics->mFlightMode->mForwardMinSpeed) {
        mPitchTarget = mPitchTarget - climbAngle;
    }
    unitSetVelocity((cPhysicsObject*)mpUnit, &world);
    f32 dt = gFrameTime;
    sVector4 step = psScale4XyFirst(world, dt);
    psAddVec3ToPairs(&position, &step);
    wobble(&position);
    barrelRoll();
    applyTilts();
    psCopyVec4HiSplit(body->mTransform[3], &position);
    psAddVec3To(body->mTransform[3], &mRollOffset);
    body->mTransform[3][3] = 1.0f;
    probeGround();
    mpUnit->cUnit::mSpeed = vecLength(mpUnit->getVelocity());
    mpUnit->mFlags |= 0x60000;
}

// a barrel roll starts in mode (1 left, 2 right, 4 / 5 a slow turn of the bank), timed from now; restart
// clears the bank and the roll's offset
void cAirVehiclePhysics::startRoll(int mode, int restart) {
    mRollMode = mode;
    mRollStartTime = gGameTime;
    if (restart) {
        mRollAngle = 0.0f;
        psCopyVec4(&mRollOffset, &gOrigin);
    }
}

// no roll
void cAirVehiclePhysics::resetRoll() {
    mRollMode = 0;
    mRollStartTime = 0.0f;
    mRollAngle = 0.0f;
    psCopyVec4(&mRollOffset, &gOrigin);
}

// the barrel roll of the current roll mode: over the roll duration the bank goes once round (2 pi times the sine of the
// share of the duration's 90 degrees) and the body is offset round a circle of the roll radius, turned to the heading,
// with the side slip; at the end the mode becomes 3 until the roll interval has passed. Modes 4 and 5 turn the bank
// at 10 pi times the duration a second.
void cAirVehiclePhysics::barrelRoll() {
    f32 bank;
    f32 sine;
    f32 headingSine;
    f32 heading;
    f32 x;
    f32 direction = 0.0f;
    f32 now = gGameTime;
    switch (mRollMode) {
    case 0:
        break;
    case 1:
        direction = 1.0f;
        break;
    case 2:
        direction = -1.0f;
        break;
    case 3: {
        f32 waited = now - mRollStartTime;
        if (waited >= mpPhysics->mFlightMode->mBarrelRollInterval) {
            mRollStartTime = 0.0f;
            mRollMode = 0;
        }
        break;
    }
    case 4:
    case 5: {
        f32 dt = gFrameTime;
        f32 duration = mpPhysics->mFlightMode->mBarrelRollDuration;
        f32 step = 31.415928f * duration * dt;
        if (mRollMode == 5) {
            mRollAngle = mRollAngle + step;
        } else {
            mRollAngle = mRollAngle - step;
        }
        return;
    }
    }
    if (direction) {
        f32 elapsed = now - mRollStartTime;
        f32 rollDuration = mpPhysics->mFlightMode->mBarrelRollDuration;
        if (elapsed < rollDuration) {
            bank = 6.2831855f * direction *
                       (f32)sin(0.017453292f * (90.0f * (elapsed / mpPhysics->mFlightMode->mBarrelRollDuration)));
            mRollAngle = bank;
            sVector4 offset(0.0f, -mpPhysics->mFlightMode->mBarrelRollRadius, 0.0f, 1.0f);
            psCopyVec4(&mRollOffset, &offset);
            sine = sin(bank);
            f32 cosine = cos(bank);
            f32 y = mRollOffset.y;
            x = mRollOffset.x;
            mRollOffset.x = cosine * x - sine * y;
            mRollOffset.y = sine * x + cosine * y;
            f32 spin = mRollAngle;
            cAirVehiclePhysicsBase* physics = mpPhysics;
            f32 sway = (f32)sin(spin);
            mRollOffset.x = sway * physics->mFlightMode->mBarrelRollSideSlip + mRollOffset.x;
            heading = mHeading;
            headingSine = sin(heading);
            f32 headingCosine = cos(heading);
            turnXZ(mRollOffset, headingSine, headingCosine);
            psSubVec3From(&mRollOffset, &offset);
        } else {
            mRollStartTime = now;
            mRollMode = 3;
        }
    }
}

// modes 1 and 2
int cAirVehiclePhysics::isRolling() {
    return (u32)(mRollMode - 1) <= 1;
}

// no roll under way and a roll duration in the flight data
int cAirVehiclePhysics::canRoll() {
    int can = 0;
    if (mRollMode == 0 && mpPhysics->mFlightMode->mBarrelRollDuration > 0.0f) {
        can = 1;
    }
    return can;
}

// a roll began less than 0.1 s ago
extern "C" int rollStartedRecently(sFlightPhysicsView* input) {
    cAirVehiclePhysics* controller = reinterpret_cast<cAirVehiclePhysics*>(input);
    if (controller->isRolling() && gGameTime - controller->mRollStartTime < 0.1f) {
        return 1;
    }
    return 0;
}

// ---- reflection statics and property tables ----
REFLECT_STATICS(cFlightData, cEntity, cFlightData::create, cTypeLink(0))

#define FLIGHT_PROPERTY(Member) REFLECT_PROPERTY(cSFloatPropertyDef, cFlightData, "sFloat", Member, 1, 4)

REFLECT_REGISTRAR(cFlightDataRegistrar, sFlightDataRegistrar)

inline cFlightDataRegistrar::cFlightDataRegistrar() {
    static cPropertyGroup sAirSpeeds(cFxString("AirSpeeds"), cFxStringBuf("Speeds"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mForwardMaxSpeed);
    FLIGHT_PROPERTY(mForwardMinSpeed);
    FLIGHT_PROPERTY(mBackwardMaxSpeed);
    FLIGHT_PROPERTY(mCruiseSpeed);
    FLIGHT_PROPERTY(mStrafeTopSpeed);
    FLIGHT_PROPERTY(mUpTopSpeed);
    FLIGHT_PROPERTY(mDownTopSpeed);
    FLIGHT_PROPERTY(mMaxRotnRate);
    static cPropertyGroupEnd sAirSpeedsEnd;
    static cPropertyGroup sAccelerations(cFxString("Accelerations"), cFxStringBuf("Accelerations"),
                                         &cFlightData::sClass);
    FLIGHT_PROPERTY(mZAccln);
    FLIGHT_PROPERTY(mStrafeAccln);
    FLIGHT_PROPERTY(mYAccln);
    static cPropertyGroupEnd sAccelerationsEnd;
    static cPropertyGroup sTilts(cFxString("Tilts"), cFxStringBuf("Tilts"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mMaxTiltForward);
    FLIGHT_PROPERTY(mCruiseTiltForward);
    FLIGHT_PROPERTY(mMaxTiltBackward);
    FLIGHT_PROPERTY(mCruiseTiltBackward);
    FLIGHT_PROPERTY(maxTiltSideways);
    FLIGHT_PROPERTY(mCruiseTiltSideways);
    FLIGHT_PROPERTY(mTiltSpeedFactor);
    FLIGHT_PROPERTY(mMaxAimingTilt);
    FLIGHT_PROPERTY(mfMaxPlayerAimingTilt);
    FLIGHT_PROPERTY(mBankFactor);
    static cPropertyGroupEnd sTiltsEnd;
}

REFLECT_REGISTRAR_CLASS(cFlightDataRegistrar2)
struct cFlightDataRegistrar2Object : cFlightDataRegistrar2 {};
static cFlightDataRegistrar2Object sFlightDataRegistrar2;

inline cFlightDataRegistrar2::cFlightDataRegistrar2() {
    static cPropertyGroup sHeights(cFxString("Heights"), cFxStringBuf("Heights"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mMinHAG);
    FLIGHT_PROPERTY(mCruiseHAG);
    FLIGHT_PROPERTY(mMaxHAG);
    FLIGHT_PROPERTY(mLandingHAG);
    FLIGHT_PROPERTY(mMinHAT);
    FLIGHT_PROPERTY(mMaxHAT);
    FLIGHT_PROPERTY(mLookAhead);
    static cPropertyGroupEnd sHeightsEnd;
    static cPropertyGroup sDrags(cFxString("Drags"), cFxStringBuf("Drag"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mLongitudinalAirDrag);
    FLIGHT_PROPERTY(mLateralAirDrag);
    FLIGHT_PROPERTY(mVerticalDrag);
    static cPropertyGroupEnd sDragsEnd;
    static cPropertyGroup sRotors(cFxString("Rotors"), cFxStringBuf("Rotors"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mMinBladeSpeed);
    FLIGHT_PROPERTY(mMaxBladeSpeed);
    FLIGHT_PROPERTY(mWindupAccln);
    static cPropertyGroupEnd sRotorsEnd;
    static cPropertyGroup sRollData(cFxString("RollData"), cFxStringBuf("Roll data"), &cFlightData::sClass);
    FLIGHT_PROPERTY(mBarrelRollDuration);
    FLIGHT_PROPERTY(mBarrelRollInterval);
    FLIGHT_PROPERTY(mBarrelRollSideSlip);
    FLIGHT_PROPERTY(mBarrelRollRadius);
    FLIGHT_PROPERTY(mBarrelRollInputModifier);
    static cPropertyGroupEnd sRollDataEnd;
}

REFLECT_STATICS(cAirVehiclePhysicsBase, cEntity, cAirVehiclePhysicsBase::create, cTypeLink(0))

#define PHYSICS_PROPERTY(Member) REFLECT_PROPERTY(cSFloatPropertyDef, cAirVehiclePhysicsBase, "sFloat", Member, 1, 4)

REFLECT_REGISTRAR(cAirVehiclePhysicsBaseRegistrar, sAirVehiclePhysicsBaseRegistrar)

inline cAirVehiclePhysicsBaseRegistrar::cAirVehiclePhysicsBaseRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cAirVehiclePhysicsBase, "cFlightData", mFlightMode, 1, 4);
    static cPropertyGroup sAccelerationGroup(cFxString("accelerationGroup"), cFxStringBuf("Accelerations"),
                                             &cAirVehiclePhysicsBase::sClass);
    PHYSICS_PROPERTY(mFallingSpinAcc);
    PHYSICS_PROPERTY(mFallingVertAcc);
    static cPropertyGroupEnd sAccelerationGroupEnd;
    PHYSICS_PROPERTY(mMass);
}
