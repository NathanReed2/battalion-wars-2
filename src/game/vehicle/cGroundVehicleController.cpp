// The surface vehicle rig, the first state callbacks of cSurfaceVehicleController and the ground vehicle controller.
#include "game/cFollowerList.h"
#include "game/cUnitCarrier.h"
#include "game/sControlOrder.h"
#include "game/cCharacter.h"
#include "game/cMovingUnit.h"
#include "game/cGroundVehicleController.h"
#include "game/cSurfaceVehicleRig.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cAnimatedModel.h"
#include "game/sFlat.h"
static inline const sFlat& flatAt(const sVectorXZ& v) {
    return *reinterpret_cast<const sFlat*>(&v);
}
#include "MSL/cmath"                      // std::fabs (float)
#include "game/vector_matrix_calls.h"     // matrixTransformDirection
#include "game/physics_scene_calls.h"      // physicsSceneGetEngineHeadY
#include "game/net/cGame.h"
u8 gUseBodySuspensionSettings;
#include "game/cRunOverWarningMessage.h"
#include "game/cCamera.h"
#include "game/sVector2.h"
#include "game/ground_height_calls.h"
#include "game/collision_box_calls.h"
#include "game/net/relation_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cCutsceneSkip.h"
#include "game/cMovementController.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cVehicleController.h"
#include "game/cProjectile.h"
#include "game/fxMath.h"
#include "game/cWorldQuadtree.h"
#include "game/cPlayerAim.h"
#include "game/sPhysicsScene.h"
#include "game/cUnit.h"
#include "game/net/cObjectInReachMessage.h"

extern "C" void unitSetVelocity(cMovingUnit* unit, const sVector4* velocity);

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

// ---- steering helpers of the movement controller (cCharacterMovementController) ----

extern "C" {
f32 unitSignedAngleToXZ(cMovingUnit* unit, void* target);
}

// x clamped to lo .. hi: the min as if / else, the max in place
static inline f32 clampf(f32 x, f32 lo, f32 hi) {
    f32 r;
    f32 d = hi - x;
    if (d >= 0.0f) {
        r = x;
    } else {
        r = hi;
    }
    d = r - lo;
    if (d < 0.0f) {
        r = lo;
    }
    return r;
}

// the length of v (one Newton step on the reciprocal square root)
static inline f32 lengthOfNewton(const sVector4& v) {
    return psSqrtNewton(psLengthSq3(&v));
}

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);       // cMovementController: the controller's current order
}

// the vector library's out-of-line operators
extern "C" {
sVector4 vec4ScaleInto(const sVector4& v, f32 s);
f32 vec3Length(const sVector4* v);
}

static inline sVector4 differenceOf(const sVector4& a, const sVector4& b) {
    sVector4 result = vec3Sub(a, b);
    return result;
}

// the vector library's operators: the result is built in the caller's temporary
static inline sVector4 scaledLib(const sVector4& v, f32 s) {
    sVector4 result = vec4ScaleInto(v, s);
    return result;
}

static inline void addToLib(sVector4& a, const sVector4& b) {   // the vector library's operator+= (out of line, vec3AddInPlace)
    vec3AddInPlace(&a, &b);
}

// ---- cGroundVehicleController ----

extern "C" {
void surfaceVehicleUpdateWheelNodes(cMovingUnit* unit);
int vehicleWeaponIsAiming(cMovingUnit* unit);
void surfaceVehiclePlayImpactAtMatrix(cMovingUnit* unit, int arg, const sVector4* position, int flag);
}
extern f32 kVector2Zero[2];

extern "C" {
sMatrix* objectGetMatrix(void* object);   // the matrix of a body or a unit
void matrixRotateY(sMatrix* matrix, f32 angle);
f32 gameGetFrameTime();
void matrixInverseTransformDirection(const sVector4* v, const sMatrix* matrix, sVector4* out);
f32 mathMin(f32 a, f32 b);
f32 mathClamp(f32 x, f32 low, f32 high);
f32 unitGetSpeed(cMovingUnit* unit);
f32 mathMax(f32 a, f32 b);
}
extern "C" {
u32 unitGetFlags(cMovingUnit* unit);
void unitSetSpeed(cMovingUnit* unit, f32 value);
}
extern const sVector3 kVec3Zero;

static inline void subFrom(sVector4& a, const sVector4& b) {
    vec3SubInPlace(&a, &b);
}

// one frame of a unit that another machine drives
// (the helpers below are the vector and matrix library's out-of-line operators)
extern "C" {
sVector4* vec4Make(sVector4* out, f32 x, f32 y, f32 z, f32 w);       // vector constructor (returns the object)
void vec4CopyByFloats(sVector4* out, const sVector4* in);
void matrixCopyByFloats(sMatrix* out, const sMatrix* in);
f32 mathSqrt(f32 x);
sVector4* modelGetBoundingSphere(cAnimatedModel* model);
cWorld* getWorld();
}

// sVector4(x, y, z, w) through the out-of-line constructor, which returns the object it built
static inline sVector4* temporaryAddress(const sVector4& temporary) {
    return const_cast<sVector4*>(&temporary);
}
#define VECTOR4(x, y, z, w) (*vec4Make(temporaryAddress(sVector4()), x, y, z, w))

static inline sVector4 dividedBy(const sVector4& v, f32 divisor) {
    sVector4 result = vec3Divide(v, divisor);
    return result;
}

static inline sVector4 crossLib(const sVector4& a, const sVector4& b) {
    return vector4Cross(a, b);
}

// the commanded speed
static inline f32 getCommandedSpeed(const cGroundVehicleController* c) {
    return c->mCommandedSpeed;
}

// the stopping distance, read through an inline for the radius
static inline f32 stoppingDistanceOf(const cGroundVehicleController* unit) {
    return unit->mStopDistance;
}

// the barrel's target heading
static inline f32 barrelTargetOf(const cGroundVehicleController* controller) {
    return controller->mBarrelTarget;
}
static inline f32 headingZOf(const cGroundVehicleController* unit) {
    return unit->mDriveDirZ;
}

// inline accessors for the unit's ground flags and probe
static inline bool unitOnGroundFlag(const cMovingUnit* unit) {
    return (unit->mFlags5F4 & 0x4000) != 0;
}
static inline void unitSetOnGroundFlag(cMovingUnit* unit) {
    unit->mFlags5F4 |= 0x4000;
}
static inline f32 probeHeight(const sWaterHit& probe) {
    return probe.mPosition.y;
}

// ---- the state callbacks of the movement state machine ----

extern "C" {
// the movement watch block
}

// a point in the frame of a rigid matrix given by its rows
static inline void transformByInverse(sVector4* result, const sVector4* point, const f32* matrix) {
    sVector4 inverse[4];
    invertRigid(inverse, reinterpret_cast<const sVector4*>(matrix));
    psXformPointXyLow(result, point, inverse);
}
extern f32 gSuspensionSpringGainScale;
extern f32 gSuspensionDampGainScale;
extern "C" void __ct__8sVector2Fv(sVector2* v);

// ---- cSurfaceVehicleRig ----

cSurfaceVehicleRig::cSurfaceVehicleRig() {
    mBodyPitch = 0.0f;
    mBodyRoll = 0.0f;
    mBase = 0;
}

cSurfaceVehicleRig::~cSurfaceVehicleRig() {
}

void cSurfaceVehicleRig::init(int arg, int value) {
    mpOwnerUnit = arg;
    mBase = value;
}

void cSurfaceVehicleController::state5Enter() {
}

void cSurfaceVehicleController::state5Update() {
    moveRequeryTravel(this);
    f32 steer = mGoal.mSpeed;
    if (steer != 0.0f) {
        steerMeasureOrderLeg(this);
    }
    steerDebugDrawLeg(this);
}

void cSurfaceVehicleController::state5Decide() {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order == 0 || order->mKind != 2) {
        mStateId = 0;
        return;
    }
    cSurfaceVehiclePhysics* physics = mpUnit->getPhysicsController();
    if (mbFollowOrderLeg == 0) {
        mStateId = 0;
        return;
    }
    if (physics->getParams()->mPhysicsParams->mSteeringMode == 1) {
        if (wantsReverse()) {
            mStateId = 1;
        }
    } else if (wantsReverse2()) {
        mStateId = 3;
    }
}

void cSurfaceVehicleController::state5Exit() {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (hasReachedGoal()) {
        steerSeekStopped(this);
    } else if (order && isTravelOrder(order)) {
        steerSeekTarget(this, 1);
        steerKeepBelowLimit(this);
    }
}

void cSurfaceVehicleController::state7Enter() {
}

void cSurfaceVehicleController::state7Decide() {
    if (mpUnit->mSpeed < 0.1f) {
        mStateId = 0;
    }
}

void cSurfaceVehicleController::state7Exit() {
    steerStop(this);
}

void cSurfaceVehicleController::state10Enter() {
}

void cSurfaceVehicleController::state10Update() {
}

void cSurfaceVehicleController::state10Decide() {
    mpUnit->mOrderLink.getCurrentWaypoint();
    if (!wantsReverse2()) {
        mStateId = 8;
    }
}

void cSurfaceVehicleController::state10Exit() {
    steerFollowWaypointStopped(this);
}

void cSurfaceVehicleController::state11Enter() {
}

void cSurfaceVehicleController::state11Update() {
    steerProbeTerrainBehind(this);
}

void cSurfaceVehicleController::state11Decide() {
    mpUnit->mOrderLink.getCurrentWaypoint();
    if (!wantsReverse()) {
        mStateId = 8;
    }
}

void cSurfaceVehicleController::state11Exit() {
    steerFollowWaypoint(this, 0);
}

void cSurfaceVehicleController::state8Enter() {
    moveEndCurrentOrder(this, 1);
}

void cSurfaceVehicleController::state8Update() {
}

// the unit is next to the waypoint (within 15 units) and nearly stopped
int cSurfaceVehicleController::isAtTarget(const sTargetNode* target) {
    if (target == 0) {
        return 0;
    }
    if (mSteerState.mFlag) {
        return 0;
    }
    sFlat position;
    sFlat offset;
    sFlat forward;
    cMovingUnit* unit = mpUnit;
    position.set(unit->mPosition.x, unit->mPosition.z);
    offset = position - flatAt(target->mPlace.mPos);
    forward.set(unit->mForward.x, unit->mForward.z);
    f32 distanceSquared = offset.x * offset.x + offset.z * offset.z;
    f32 speed = static_cast<cMovingUnit*>(unit->mOrderLink.mpFollowing->mpOwner->mpUnit)->getNavigationController()->getSpeed();
    if (speed < 0.01f && distanceSquared < 225.0f) {
        return 1;
    }
    return 0;
}

// a 0.0 constant no function reads
extern const f32 kGroundSteerZero;
__declspec(export) const f32 kGroundSteerZero = 0.0f;

void cSurfaceVehicleController::state8Decide() {
    if (isAtTarget(mpUnit->mOrderLink.getCurrentWaypoint())) {
        mStateId = 9;
        return;
    }
    cSurfaceVehiclePhysics* physics = mpUnit->getPhysicsController();
    if (physics->getParams()->mPhysicsParams->mSteeringMode == 1) {
        if (wantsReverse()) {
            mStateId = 11;
        }
    } else if (wantsReverse2()) {
        mStateId = 10;
    }
}

void cSurfaceVehicleController::state8Exit() {
    steerFollowWaypoint(this, 1);
}

void cSurfaceVehicleController::state9Enter() {
}

void cSurfaceVehicleController::state9Update() {
}

int cSurfaceVehicleController::isAwayFromTarget(const sTargetNode* target) {
    return !isAtTarget(target);
}

void cSurfaceVehicleController::state9Decide() {
    if (isAwayFromTarget(mpUnit->mOrderLink.getCurrentWaypoint())) {
        mStateId = 8;
    }
}

void cSurfaceVehicleController::state9Exit() {
    steerFollowRoute(this);
}

cGroundVehicleController::cGroundVehicleController(cMovingUnit* unit)
    : cSurfaceVehicleController(unit) {
    mpSelf = this;
    mUpVector.x = 0.0f;
    mUpVector.y = 1.0f;
    mUpVector.z = 0.0f;
    mUpVector.w = 0.0f;
    mPreviousUpVector.x = 0.0f;
    mPreviousUpVector.y = 1.0f;
    mPreviousUpVector.z = 0.0f;
    mPreviousUpVector.w = 0.0f;
    mbRemoteTuned = 0;
    mSpringZ = 0.0f;
    mSpringX = 0.0f;
    mDampingZ = 0.0f;
    mDampingX = 0.0f;
    mInertiaX = 1.0f;
    mInertiaZ = 1.0f;
    mCMHeight = 0.0f;
}

cGroundVehicleController::~cGroundVehicleController() {
}

// hands the unit's wishes (throttle, heading, turret and barrel targets) to its physics controller
void cGroundVehicleController::driveWithPhysics() {
    cMovingUnit* unit = mpUnit;
    cSurfaceVehiclePhysics* physics = unit->getPhysicsController();
    cSurfaceVehiclePhysicsBase* params = physics->getParams();
    physics->mFlag9D = mpUnit->mpPlayer != 0;
    if (!(unit->mUnitFlags & 0x80) && !(unit->mFlags & 0x100000) && mGoal.mMode != 0) {
        if (unit->getSeats()->hasDriver() == 0) {
            stopMotion();
        }
        f32 speed = unit->mSpeed;
        if (speed) {
            if (unit->mpAttachPoints) {
                surfaceVehicleUpdateWheelNodes(unit);
            }
            speed = unit->mSpeed;
            f32 speedSquared = speed * speed;
            if (speedSquared) {
                mStopDistance = speedSquared / (2.0f * params->brakingAccln);
            }
            unit->mFlags |= 0x60000;
        }
        if (!(unit->mFlags & 0x101000)) {
            moveWatchCountFrames(&mMoveWatch, unit);
            unit->physics()->mFlagB0 = 0;
            unit->physics()->mFlagB1 = 0;
            mSteerState.mWeight = 0.5f;
            psCopyVec4(&mSteerState.mPush, &gOrigin);
            mSteerState.mSpeedLimit = 1000.0f;
            mSteerState.mFlag = 0;
            unitTouchUnitsInRadius(unit, maxByDifference(0.0f, 5.0f + stoppingDistanceOf(this)));
        }
    }
    f32 full = 1.0f;
    mTurnRate = clampf(mTurnRate, -params->maxTurnRate, params->maxTurnRate);
    f32 factor = maxByDifference(full, 0.75f);
    f32 throttle;
    if (params->controlEngineScale > 0.0f && mpUnit->mpPlayer == 0) {
        throttle = steerUpdateSpeedControl(this);
    } else {
        throttle = mCommandedSpeed * factor / params->attackSpeed;
    }
    unit->mThrottle = throttle;
    if (mCommandedSpeed < 0.0f) {
        physics->mFlag9C = 1;
    } else {
        physics->mFlag9C = 0;
    }
    int moving = 1;
    if (!(std::fabs(mDriveDirX) > 0.1f) && (std::fabs(mDriveDirZ) > 0.1f) == 0) {   // <cmath>'s float fabs
        moving = 0;
    }
    sVector4 direction = mpUnit->mForward;
    direction.y = 0.0f;
    f32 length = lengthOfNewton(direction);
    if (length > 1e-6f) {
        f32 inverse = 1.0f / length;
        direction.x *= inverse;
        direction.y *= inverse;
        direction.z *= inverse;
    } else {
        direction.z = 0.0f;
        direction.y = 0.0f;
        direction.x = 0.0f;
    }
    f32 bodyHeading;
    f32 heading = atan2f(direction.x, direction.z);    // MSL's float atan2
    if (moving) {
        bodyHeading = (f32)atan2(mDriveDirX, headingZOf(this));
    } else {
        bodyHeading = heading;
    }
    if (mbTurretAimGiven) {
        if (vehicleWeaponIsAiming(unit) == 0) {
            physics->setHeadingTarget(mTurretTarget);
        } else {
            physics->setTurretAndBarrelTargets(mTurretTarget, barrelTargetOf(this));
        }
        return;
    }
    f32 target = bodyHeading;
    if (mbAddHeadingOffset) {
        target = bodyHeading + mHeadingOffset;
    }
    physics->setHeadingTarget(target);
    if (mbTurretAimPending) {
        physics->setTurretAndBarrelTargets(mTurretTarget, barrelTargetOf(this));
        mbTurretAimPending = 0;
        return;
    }
    if (mpUnit->mpPlayer) {
        physics->setTurretTarget(bodyHeading);
    } else {
        physics->setTurretTarget(heading);
    }
}

// the small members of the vehicle classes defined here
cMovingUnit* cMovementController::getUnit() {
    return mpUnit;
}

// other units call it under this name
extern "C" u32 unitGetFlags(cMovingUnit* unit) {
    return unit->mUnitFlags;
}

int cMovementController::getState() {
    return mGoal.mMode;
}

sVehicleAttachPoints* cMovingUnit::getAttachPoints() {
    return mpAttachPoints;
}

void cMovementController::setStopDistance(f32 value) {
    mStopDistance = value;
}

extern "C" void surfacePhysicsSetHitObject(cSurfaceVehiclePhysics* physics, u8 value) {
    physics->mFlagB0 = value;
}

extern "C" void surfacePhysicsSetHitVehicle(cSurfaceVehiclePhysics* physics, u8 value) {
    physics->mFlagB1 = value;
}

void sSteerTarget::restart(f32 weight) {
    mWeight = weight;
    psCopyVec4(&mPush, &gOrigin);
    mSpeedLimit = 1000.0f;
    mFlag = 0;
}

// cWaterVehiclePhysics calls it under this name
extern "C" cReflectedPhysicsParams* surfaceVehiclePhysicsGetParams(cSurfaceVehiclePhysicsBase* params) {
    return params->mPhysicsParams;
}
// moves a unit that has no physics actor: damping of its local velocity, roll and turn go straight into its matrix
void cGroundVehicleController::moveKinematic() {
    f32 frame;
    f32 error;
    cMovingUnit* unit = getUnit();
    cSurfaceVehiclePhysicsBase* params = unit->getPhysicsController()->getParams();
    if (!(unitGetFlags(unit) & 0x80) && !(unit->mFlags & 0x100000)) {
        if (getState() != 0) {
            sVector4 local;
            sMatrix* matrix = objectGetMatrix(unit->getBody());
            if (unit->getSeats()->hasDriver() == 0) {
                stopMotion();
            }
            if (mRollAngle) {
                matrixRotateZ(matrix, -mRollAngle);
            }
            mTurnRate -= mTurnRate * params->turnDamping * gameGetFrameTime();
            __ct__8sVector4Fv(&local);
            matrixInverseTransformDirection(unit->getVelocity(), matrix, &local);
            if (mTurnRate) {
                sVehicleAttachPoints* attach = unit->getAttachPoints();
                if (attach && (attach->mFlags684 & 2)) {
                    f32 lift = lerp(attach->mFrontWheelZ, attach->mRearWheelZ, 0.67f);
                    addToLib(matrix->mRow[3], scaledLib(matrix->mRow[2], lift));
                    matrixRotateY(matrix, mTurnRate * gameGetFrameTime());
                    subFrom(matrix->mRow[3], scaledLib(matrix->mRow[2], lift));
                } else {
                    matrixRotateY(matrix, mTurnRate * gameGetFrameTime());
                }
                unit->mFlags |= 0x60000;
            }
            sVector3 drag = kVec3Zero;
            drag.x = local.x * local.x * (params->lateralVelDamping * gameGetFrameTime());
            f32 absDragX = floatAbs(drag.x);
            f32 minDragX = mathMin(absDragX, gameGetFrameTime());
            drag.x = mathClamp(drag.x, minDragX, floatAbs(local.x));
            if (local.x < 0.0f) {
                drag.x = -drag.x;
            }
            local.x -= drag.x;
            drag.y = local.y * local.y * (params->lateralVelDamping * gameGetFrameTime());
            f32 absY = floatAbs(local.getY()); // the y bound is |local.y|, unlike x's |drag.x| minimum
            f32 dt = gameGetFrameTime();
            f32 minDragY = mathMin(floatAbs(local.y), dt);
            drag.y = mathClamp(drag.y, minDragY, absY);
            if (local.y < 0.0f) {
                drag.y = -drag.y;
            }
            local.y -= drag.y;
            if (fabsf(mCommandedSpeed) > 0.0f) {
                f32 dragX = floatAbs(drag.x);
                f32 dragY = floatAbs(drag.y);
                f32 bleed = params->speedBleedFactor * (dragX + dragY);
                if (local.z < 0.0f) {
                    bleed = -bleed;
                }
                local.z -= bleed;
            }
            error = mCommandedSpeed - local.z;
            f32 step;
            if (mCommandedSpeed >= 0.0f) {
                step = mathClamp(error, -params->brakingAccln * gameGetFrameTime(), params->driveAccln * gameGetFrameTime());
            } else {
                step = mathClamp(error, 0.5f * (-params->driveAccln * gameGetFrameTime()), params->driveAccln * gameGetFrameTime());
            }
            local.z += step;
            f32 zDamp = local.z * local.z * (params->velDamping * gameGetFrameTime());
            f32 zDrag = mathMin(zDamp, floatAbs(local.getZ()));
            local.z -= (local.z >= 0.0f) ? zDrag : -zDrag;
            sVector4 world;
            __ct__8sVector4Fv(&world);
            matrixTransformDirection(&local, matrix, &world);
            unitSetLocalVelocity(unit, &local);
            unitSetVelocity(unit, &world);
            unit->setLastFreePosition(&matrix->mRow[3]);
            unitSetSpeed(unit, vec3Length(unit->getVelocity()));
            if (unitGetSpeed(unit)) {
                if (unit->getAttachPoints()) {
                    surfaceVehicleUpdateWheelNodes(unit);
                }
                f32 speed = unitGetSpeed(unit);
                f32 speedResult = unitGetSpeed(unit);
                f32 speedSquared = speedResult * speed;
                if (speedSquared) {
                    setStopDistance(speedSquared / (2.0f * params->brakingAccln));
                }
                frame = gameGetFrameTime();
                addToLib(matrix->mRow[3], scaledLib(*unit->getVelocity(), frame));
                unit->mFlags |= 0x60000;
            }
            updateGroundContact();
            if (!(unit->mFlags & 0x101000)) {
                surfacePhysicsSetHitObject(unit->getPhysicsController(), 0);
                surfacePhysicsSetHitVehicle(unit->getPhysicsController(), 0);
                mSteerState.restart(0.5f);
                unitTouchUnitsInRadius(unit, mathMax(0.0f, 5.0f + getStopDistance()));
                moveWatchCountFrames(&mMoveWatch, unit);
            }
            if (params->maxRoll) {
                f32 ratio = floatAbs(unitGetLocalVelocity(unit)->z) / params->attackSpeed;
                f32 desired = -params->maxRoll * ratio;
                f32 roll = mathClamp(desired - mRollAngle, -params->maxRollRate, params->maxRollRate);
                mRollAngle += roll;
                unit->mFlags |= 0x60000;
            }
            if (mRollAngle) {
                matrixRotateZ(matrix, mRollAngle);
            }
        } else {
            if (unitGetSpeed(unit) && unit->getAttachPoints()) {
                surfaceVehicleUpdateWheelNodes(unit);
            }
        }
    } else {
        steerFollowGround(this);
    }
    mTurnRate = mathClamp(mTurnRate, -params->maxTurnRate, params->maxTurnRate);
    f32 full = 1.0f;
    f32 reduced = 0.75f;
    unit->setThrottle(mCommandedSpeed * mathMax(full, reduced) / params->attackSpeed);
}

f32 cMovementController::getStopDistance() {
    return mStopDistance;
}

void cMovingUnit::setThrottle(f32 value) {
    mThrottle = value;
}

// the velocity in the unit's own frame (mLocalVelocity); cAirVehiclePhysics calls it
extern "C" void unitSetLocalVelocity(cMovingUnit* unit, const sVector4* value) {
    psCopyVec4(&unit->mLocalVelocity, value);
}

void cMovingUnit::setLastFreePosition(const sVector4* value) {
    psCopyVec4(&mLastFreePosition, value);
}

// other units call it under this name
extern "C" void unitSetSpeed(cMovingUnit* unit, f32 value) {
    unit->mSpeed = value;
}

// the address of the velocity in the unit's own frame (mLocalVelocity); cAirVehiclePhysics calls it
extern "C" sVector4* unitGetLocalVelocity(cMovingUnit* unit) {
    return &unit->mLocalVelocity;
}

void cGroundVehicleController::updateRemote() {
    cMovingUnit* unit = getUnit();
    if (objectIsLive(unit)) {
        if (mbRemoteTuned == 0) {
            cSurfaceVehiclePhysicsBase* params = getUnit()->getCurrentPhysicsBase();
            if (params && params->mPhysicsParams) {
                // the tuning products of the rigid-body parameters, once
                cReflectedPhysicsParams* body = surfaceVehiclePhysicsGetParams(params);
                f32 mass = (body->mBarrelMass + (body->mChassisMass + body->mTurretMass)) * physicsSceneGetEngineHeadY(1);
                f32 springGain;
                if (body->mSuspensionSpringStiffness && gUseBodySuspensionSettings) {
                    springGain = gSuspensionSpringGainScale * (body->mSuspensionSpringStiffness * mass);
                } else {
                    springGain = 2.0f * (2.0f * mass);
                }
                f32 dampGain;
                if (body->mSuspensionSpringDamping && gUseBodySuspensionSettings) {
                    dampGain = gSuspensionDampGainScale * (body->mSuspensionSpringDamping * mass);
                } else {
                    dampGain = 2.0f * (0.36f * mass);
                }
                f32 inertia = 0.083333336f * mass;
                mInertiaX = inertia * (body->mInertiaBox.y * body->mInertiaBox.y + body->mInertiaBox.z * body->mInertiaBox.z);
                mInertiaZ = inertia * (body->mInertiaBox.x * body->mInertiaBox.x + body->mInertiaBox.y * body->mInertiaBox.y);
                mSpringZ = body->mInertiaBox.z * (springGain * body->mInertiaBox.z);
                mSpringX = body->mInertiaBox.x * (springGain * body->mInertiaBox.x);
                mDampingZ = body->mInertiaBox.z * (dampGain * body->mInertiaBox.z);
                mDampingX = body->mInertiaBox.x * (dampGain * body->mInertiaBox.x);
                mCMHeight = body->mCMOffset.y - getUnit()->mpModel->mpResource->mMin.y;
                mbRemoteTuned = 1;
            }
        }
        // the unit's pose as the simulation left it
        sMatrix* matrix = objectGetMatrix(unit->getBody());
        sVector4 local;
        __ct__8sVector4Fv(&local);
        matrixInverseTransformDirection(unit->getVelocity(), matrix, &local);
        unitSetLocalVelocity(unit, &local);
        unit->setLastFreePosition(&matrix->mRow[3]);
        unitSetSpeed(unit, vec3Length(unit->getVelocity()));
        if (unitGetSpeed(unit)) {
            if (unit->getAttachPoints()) {
                surfaceVehicleUpdateWheelNodes(unit);
            }
        }
        steerFollowGround(this);
        // the rotation that takes the previous up vector onto the current one (axis and angle from their cross product)
        vec3Normalize(&mPreviousUpVector);
        vec3Normalize(&mUpVector);
        sVector4 cross = crossLib(mPreviousUpVector, mUpVector);
        vec3Normalize(&mPreviousUpVector);
        vec3Normalize(&mUpVector);
        f32 sine = mathClamp(vec3Length(&cross), -1.0f, 1.0f);
        f32 cosine = mathSqrt(1.0f - sine * sine);
        f32 oneMinusCosine = 1.0f - cosine;
        sVector4 axis;
        vec4CopyByFloats(&axis, &cross);
        vec3Normalize(&axis);
        sMatrix rotation;
        __ct__10cMatrix4x4Fv(&rotation);
        makeIdentity(&rotation);
        assignVector(&rotation.mRow[0], VECTOR4(axis.x * (oneMinusCosine * axis.x) + cosine, axis.y * (oneMinusCosine * axis.x) + axis.z * sine, axis.z * (oneMinusCosine * axis.x) - axis.y * sine, 0.0f));
        assignVector(&rotation.mRow[1], VECTOR4(axis.y * (oneMinusCosine * axis.x) - axis.z * sine, axis.y * (oneMinusCosine * axis.y) + cosine, axis.z * (oneMinusCosine * axis.y) + axis.x * sine, 0.0f));
        assignVector(&rotation.mRow[2], VECTOR4(axis.z * (oneMinusCosine * axis.x) + axis.y * sine, axis.z * (oneMinusCosine * axis.y) - axis.x * sine, axis.z * (oneMinusCosine * axis.z) + cosine, 0.0f));
        // how far the unit's own frame has to turn this frame: the response of the tuned spring
        f32 dt = gameGetFrameTime();
        sVector4 pointA;
        __ct__8sVector4Fv(&pointA);
        sVector4 pointB;
        __ct__8sVector4Fv(&pointB);
        matrixInverseTransformDirection(&mUpVector, matrix, &pointA);
        matrixInverseTransformDirection(&mPreviousUpVector, matrix, &pointB);
        sVector4 offset;
        __ct__8sVector4Fv(&offset);
        matrixInverseTransformDirection(unit->getAcceleration(), matrix, &offset);
        sVector4 change = dividedBy(differenceOf(pointA, pointB), dt);
        sVector2 response;
        __ct__8sVector2Fv(&response);
        response.x = -(pointA.z * mSpringZ + change.z * mDampingZ) / mInertiaX - offset.z * mCMHeight;
        response.y = (pointA.x * mSpringX + change.x * mDampingX) / mInertiaZ + offset.x * mCMHeight;
        sMatrix spring;
        __ct__10cMatrix4x4Fv(&spring);
        sMatrix turn;
        __ct__10cMatrix4x4Fv(&turn);
        sMatrix combined;
        __ct__10cMatrix4x4Fv(&combined);
        makeIdentity(&turn);
        makeRotationX(&turn, dt * (response.x * dt));
        matrixRotateZ(&turn, dt * (response.y * dt));
        sMatrix poseCopy;
        matrixCopyByFloats(&poseCopy, matrix);
        assignVector(&poseCopy.mRow[3], VECTOR4(0.0f, 0.0f, 0.0f, 1.0f));
        sMatrix poseInverse;
        __ct__10cMatrix4x4Fv(&poseInverse);
        makeIdentity(&poseInverse);
        transposeRotation(&poseInverse.mRow[0].x, &poseCopy.mRow[0].x);
        matrixMultiply(&combined, &turn, &poseCopy);
        matrixMultiply(&spring, &poseInverse, &combined);
        sVector4 upA;
        __ct__8sVector4Fv(&upA);
        sVector4 upB;
        __ct__8sVector4Fv(&upB);
        matrixTransformDirection(&mUpVector, &rotation, &upA);
        vec3Normalize(&upA);
        matrixTransformDirection(&upA, &spring, &upB);
        vec3Normalize(&upB);
        sMatrix basis;
        __ct__10cMatrix4x4Fv(&basis);
        makeIdentity(&basis);
        assignVector(&basis.mRow[1], upB);
        assignVector(&basis.mRow[0], crossLib(upB, matrix->mRow[2]));
        vec3Normalize(&basis.mRow[0]);
        assignVector(&basis.mRow[2], crossLib(basis.mRow[0], upB));
        vec3Normalize(&basis.mRow[2]);
        sMatrix relative;
        __ct__10cMatrix4x4Fv(&relative);
        sMatrix toWorld;
        __ct__10cMatrix4x4Fv(&toWorld);
        makeIdentity(&toWorld);
        transposeRotation(&toWorld.mRow[0].x, &matrix->mRow[0].x);
        matrixMultiply(&relative, &basis, &toWorld);
        sMatrix unitPose;
        matrixCopyByFloats(&unitPose, objectGetMatrix(unit));
        sMatrix placement;
        __ct__10cMatrix4x4Fv(&placement);
        matrixMultiply(&placement, &relative, &unitPose);
        placement.mRow[3].w = 1.0f;
        vec3Normalize(&placement.mRow[1]);
        assignVector(&placement.mRow[2], crossLib(placement.mRow[0], placement.mRow[1]));
        vec3Normalize(&placement.mRow[2]);
        assignVector(&placement.mRow[0], crossLib(placement.mRow[1], placement.mRow[2]));
        vec3Normalize(&placement.mRow[0]);
        moveSetPlacement(this, &placement);
        assignVector(&mPreviousUpVector, mUpVector);
        assignVector(&mUpVector, matrix->mRow[1]);
        // the attachment points follow the new pose
        for (int i = 0; i < 12; i++) {
            if (unit->getAttachPoints()->mWheels[i].mpNode) {
                matrixInverseTransformPoint(&unit->getAttachPoints()->mWheels[i].mPosition, &relative, &unit->getAttachPoints()->mWheels[i].mpNode->mLocalPosition);
            }
        }
        for (int i = 0; i < 10; i++) {
            if (unit->getAttachPoints()->mInterpolators[i].mpNode) {
                matrixInverseTransformPoint(&unit->getAttachPoints()->mInterpolators[i].mPosition, &relative, &unit->getAttachPoints()->mInterpolators[i].mpNode->mLocalPosition);
            }
        }
        // a moving unit tells what is in its way
        if (unitGetSpeed(unit) > 0.0f) {
            sVector4 sphere;
            vec4CopyConstruct(&sphere, modelGetBoundingSphere(unit->getModel()));
            sphere.w += 3.0f * unitGetSpeed(unit);
            worldQuerySphere(getWorld(), &sphere, 0x100, sphereQueryWarnCharacterOfRunOver, unit, 3);
        }
    }
}

// the transpose of the 3x3 rotation part of a matrix of four-float rows, w column zero
void transposeRotation(f32* result, const f32* matrix) {
    result[0] = matrix[0];
    result[1] = matrix[4];
    result[2] = matrix[8];
    result[3] = 0.0f;
    result[4] = matrix[1];
    result[5] = matrix[5];
    result[6] = matrix[9];
    result[7] = 0.0f;
    result[8] = matrix[2];
    result[9] = matrix[6];
    result[10] = matrix[10];
    result[11] = 0.0f;
}

void makeIdentity(sMatrix* matrix) {
    psSetIdentity44(matrix);
}
f32 gSuspensionSpringGainScale = 2.0f;
f32 gSuspensionDampGainScale = 0.36f;

sVector4* cMovingUnit::getAcceleration() {
    return &mAcceleration;
}

// ---- matrices and interpolation ----

// the matrix of a rotation about the x axis (the rows below the first)
void makeRotationX(sMatrix* matrix, f32 angle) {
    psCopyVec4(&matrix->mRow[0].x, gIdentityMatrix.m[0]);
    f32 cosine = (f32)cos(angle);
    f32 sine = (f32)sin(angle);
    matrix->mRow[1].x = 0.0f;
    matrix->mRow[1].y = cosine;
    matrix->mRow[1].z = sine;
    matrix->mRow[1].w = 0.0f;
    matrix->mRow[2].x = 0.0f;
    matrix->mRow[2].y = -sine;
    matrix->mRow[2].z = cosine;
    matrix->mRow[2].w = 0.0f;
}

f32 lerp(f32 from, f32 to, f32 t) {
    return t * (to - from) + from;
}

extern "C" void __ct__8sVector2Fv(sVector2* v) {
}
// sphere query callback of the remote update: a character of another player ahead of the unit and
// within its model's radius sideways is told that it is about to be run over; true: the query goes on
extern "C" bool sphereQueryWarnCharacterOfRunOver(sVector4* hitSphere, void* user) {
    cMovingUnit* unit = static_cast<cMovingUnit*>(user);
    cPhysicsObject* owner = shapeOfSphere(hitSphere)->mpOwner;
    cMovingUnit* other = static_cast<cMovingUnit*>(static_cast<cEntity*>(owner));    // the same object as a unit
    if (other->isKindOf(&cCharacter::sClass) && unitOwnersAreAlliedCopy(reinterpret_cast<cNetObject*>(other), reinterpret_cast<cNetObject*>(unit)) && other->mOwnerArmy != unit->mOwnerArmy) {
        sVector4 local;
        transformByInverse(&local, &other->mPosition, &unit->mRight.x);
        if (local.z * unit->mLocalVelocity.z > 0.0f) {
            f32 side = __fabsf(local.x);
            if (side < unit->getModel()->mBoundingRadius) {
                cRunOverWarningMessage message(unit);
                msgQueueDispatch(&static_cast<cMsgQueue&>(*other), &message, getEventTypeId(gRunOverWarningMessageTypeIdGuard, gRunOverWarningMessageTypeId));
            }
        }
    }
    return true;
}

// back to the start values (cGroundVehicle calls it on reset)
void cGroundVehicleController::reset() {
    psCopyVec4(&mUpVector, &gAxisY);
    psCopyVec4(&mPreviousUpVector, &gAxisY);
    mSpringZ = kVector2Zero[0];
    mSpringX = kVector2Zero[1];
    mDampingZ = kVector2Zero[0];
    mDampingX = kVector2Zero[1];
    mInertiaX = 1.0f;
    mInertiaZ = 1.0f;
    mCMHeight = 0.0f;
    mbRemoteTuned = 0;
}
// one frame of the controller
void cGroundVehicleController::applyMovement() {
    if (mpUnit->mRemote) {
        if (mbRemoteOrderSteering == 0) {
            updateRemote();
        }
        return;
    }
    if (mGoal.mMode == 0) {
        return;
    }
    f32 speed = unitSignedAngleToXZ(mpUnit, &mDriveDirX);
    mCommandedSpeed = mDriveSpeed;
    mTurnRate = stepTurnRate(speed);
    steerStopTurnWhenStill(this);
    if (mpUnit->getPhysicsController()->mFlag1C) {
        driveWithPhysics();
        cVehiclePhysHandle* handle = (cVehiclePhysHandle*)mpUnit->getPhysicsController()->mpHandle;
        int settled = 0;
        if ((handle->mbGrounded == 0 && handle->mInWater == 0) || mpUnit->mUp.y < 0.0f) {
            settled = 1;
        }
        if (!settled) {
            recordInBoundsPosition();
        }
    } else {
        if (mGoal.mMode != 0 && mGoal.mMode != 1 && getCommandedSpeed(this) > 0.0f) {
            mCommandedSpeed = steerNextSpeed(this, mCommandedSpeed);
        }
        moveKinematic();
        recordInBoundsPosition();
    }
}

int cGroundVehicleController::recordInBoundsPosition() {
    if (objectIsLive(mpUnit) && mProbe.mObjectId == gNoObject[0] && (mpUnit->mRecentHitTimer > 0.0f) == 0 && unitMayRecordInBoundsPosition(mpUnit)
        && mProbe.mHit.mNormal.y > 0.66f) {
        return cMovementController::recordInBoundsPosition();
    }
    return 0;
}
// keeps the unit on the ground
void cGroundVehicleController::updateWaterContact() {
    cMovingUnit* unit = mpUnit;
    sWaterHit probe;
    probe.mPosition.y = -1.0f;
    psCopyVec4Pairs(probe.mPosition, &unit->mPosition);
    getGroundHeight(&probe);
    if (mbDrivingOffCarrier) {
        steerRaiseQueryHeight(this, reinterpret_cast<sActionQuery*>(&mProbe.mStart));
    } else if (probe.mPosition.y >= 0.0f && probe.mPosition.y > unit->mPosition.y) {
        cNodeHierarchy* resource = unit->mpModel->mpResource;
        unitApplySinkDamage(this, probeHeight(probe), 0.3333f * (resource->mMax.y - resource->mMin.y));
        if (!unitOnGroundFlag(unit)) {
            unitSetOnGroundFlag(unit);
            surfaceVehiclePlayImpactAtMatrix(unit, 4, &unit->mRight, 1);
        }
    } else {
        unit->mFlags5F4 &= ~0x4000;
    }
}
