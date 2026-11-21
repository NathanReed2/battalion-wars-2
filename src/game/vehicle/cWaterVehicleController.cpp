// the water vehicle controller
#include "game/cMovingUnit.h"
#include "game/cAnimatedModel.h"
#include "game/cWaterVehiclePhysicsBase.h"
#include "game/frame_time.h"
#include "game/cWorld.h"
#include "game/cWeapon.h"
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleNetState.h"
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/cDamagedMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/ground_height_calls.h"
#include "game/cCamera.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/cWaterVehicleController.h"
#include "game/cCutsceneSkip.h"
#include "game/cDestroyableObject.h"
#include "game/cPlayerAim.h"
#include "game/cGroundVehicleController.h"
#include "game/cSurfaceVehicleController.h"
#include "game/cMovementController.h"
#include "game/cUnit.h"

extern "C" {
f32 unitSignedAngleToXZ(cMovingUnit* unit, void* target);
}

// the vehicle movement helpers the water controller calls (physics_calls.h has them for cPhysicsObject; here the unit is a cMovingUnit)
extern "C" {
void unitSetVelocity(cMovingUnit* unit, const sVector4* velocity);
f32 unitGetSpeed(cMovingUnit* unit);
u32 unitGetFlags(cMovingUnit* unit);
void unitSetSpeed(cMovingUnit* unit, f32 value);
int vehicleWeaponIsAiming(cMovingUnit* unit);
}

extern const sVector3 kVec3Zero;

static inline void addInPlace(sVector4& a, const sVector4& b) {   // the vector library's operator+= (out of line)
    vec3AddInPlace(&a, &b);
}

static inline void subFrom(sVector4& a, const sVector4& b) {
    vec3SubInPlace(&a, &b);
}

static inline sVector4 scaledOutOfLine(const sVector4& v, f32 s) {       // the library's operator*: the result is built in the caller's temporary
    sVector4 result = vec4ScaleInto(v, s);
    return result;
}

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, psSqrtNewton(psLengthSq3(&v)));
}

#include "game/vec_inlines.h"

cWaterVehicleController::cWaterVehicleController(cMovingUnit* unit)
    : cSurfaceVehicleController(unit) {
    mWavePhase = 0.0f;
    psCopyVec4HiFirst(&mPush, &gOrigin);
}

cWaterVehicleController::~cWaterVehicleController() {
}

void cWaterVehicleController::updateGroundContact() {
    if (objectIsLive(mpUnit)) {
        cSurfaceVehicleController::updateGroundContact();
    }
}

extern "C" cMovingUnit* moveGetUnit(cMovementController* controller) {
    return controller->mpUnit;
}

// keeps the water vehicle on the ground it floats over; a remote one samples the ground with a probe
void cWaterVehicleController::updateWaterContact() {
    cMovingUnit* unit = mpUnit;
    sWaterHit ground;                                       // getGroundHeight fills the record inside the world (position, normal, colour)
    ground.mPosition.y = -1.0f;
    psCopyVec4Pairs(ground.mPosition, &unit->mPosition);
    getGroundHeight(&ground);
    unit->mFlags5F4 &= ~8;
    if (ground.mPosition.y >= 0.0f) {
        f32 offset = unit->getDraft();
        cWaterVehicle* vehicle = static_cast<cWaterVehicle*>(static_cast<cUnit*>(unit));
        if ((vehicle->mBase->mWaterVehicleFlags & 1) || ground.mPosition.y > mProbe.mStart.y + offset) {
            mProbe.mStart.y = ground.mPosition.y - offset;
            psCopyVec4(&mProbe.mAim, &ground.mNormal);
            unit->mFlags5F4 |= 8;
        }
    }
    if (unit->mRemote) {
        cGroundProbe probe;
        psCopyVec4Pairs(probe.mStart, &unit->mPosition);
        probe.mStart.y = 0.5f + unit->mPosition.y;
        probe.trace(0);
        probe.mStart.y -= unit->mpModel->mpResource->mMin.y;
        if (probe.mStart.y > mProbe.mStart.y && probe.mStart.y < 1.0f + mProbe.mStart.y) {
            // the probe copied member by member: the vectors by pairs, the two cell bytes as one halfword,
            // the colour as one word, the padding left alone
            cGroundProbe* dst = &mProbe;
            f32 lo = psLoadPair(&probe.mStart.x);
            f32 hi = psLoadPair(&probe.mStart.z);
            psStorePair(&dst->mStart.x, lo);
            psStorePair(&dst->mStart.z, hi);
            psCopyVec4HiFirst(&dst->mAim, &probe.mAim);
            psCopyVec4(&dst->mHit.mPosition, &probe.mHit.mPosition);
            psCopyVec4(&dst->mHit.mNormal, &probe.mHit.mNormal);
            dst->mHit.mMask = probe.mHit.mMask;
            dst->mHit.mFlags = probe.mHit.mFlags;
            *reinterpret_cast<u16*>(&dst->mHit.mCellX) = *reinterpret_cast<u16*>(&probe.mHit.mCellX);
            *reinterpret_cast<u32*>(dst->mHit.mColour) = *reinterpret_cast<u32*>(probe.mHit.mColour);
            dst->mHit.mpObject = probe.mHit.mpObject;
            psCopyVec4(&dst->mEnd, &probe.mEnd);
            dst->mObjectId = probe.mObjectId;
            dst->mScale = probe.mScale;
            dst->mFlag = probe.mFlag;
            dst->mpOwner = probe.mpOwner;
            dst->mSurface = probe.mSurface;
        }
    }
}

// updates the movement controller every frame and runs the next stage of the state machine
void cWaterVehicleController::applyMovement() {
    if (mpUnit->mRemote) {
        waterVehicleControllerMoveRemote();
    } else if (mGoal.mMode) {
        cSurfaceVehiclePhysicsBase* params = mpUnit->getPhysicsController()->mpParams;
        mCommandedSpeed = mDriveSpeed;
        mTurnRate = stepTurnRate(unitSignedAngleToXZ(mpUnit, &mDriveDirX));
        if (mCommandedSpeed == 0.0f && params->mPhysicsParams->mSteeringMode == 1) {
            mTurnRate = 0.0f;
        }
        psCopyVec4HiFirst(&mPush, &gOrigin);
        if (mpUnit->getPhysicsController()->mFlag1C) {
            waterVehicleDriveWithPhysics(this);
        } else {
            waterVehicleMoveKinematic(this);
        }
        recordInBoundsPosition();
    }
}

extern "C" cSurfaceVehiclePhysicsBase* physicsGetParams(cSurfaceVehiclePhysics* physics) {
    return physics->mpParams;
}

int cWaterVehicleController::recordInBoundsPosition() {
    if (objectIsLive(mpUnit)) {
        return cMovementController::recordInBoundsPosition();
    }
    return 0;
}

// The controller's commanded speed
static inline f32 speedOf(const cWaterVehicleController* controller) { return controller->mCommandedSpeed; }

// moves a water vehicle without a physics actor (as cGroundVehicleController::moveKinematic): the damping of its local
// velocity, roll and turn go straight into its matrix; the waves rock the hull after it
extern "C" void waterVehicleMoveKinematic(cWaterVehicleController* controller) {
    f32 frame;
    f32 error;
    cMovingUnit* unit = moveGetUnit(controller);
    cWaterVehiclePhysicsBase* params = static_cast<cWaterVehiclePhysicsBase*>(physicsGetParams(unit->getPhysicsController()));
    if (controller->getState() != 0 && controller->getState() != 1 && controller->mCommandedSpeed > 0.0f) {
        controller->mCommandedSpeed = steerNextSpeed(controller, speedOf(controller));
    }
    if (!(unitGetFlags(unit) & 0x80) && !(unit->mFlags & 0x100000)) {
        if (controller->getState() != 0) {
            sVector4 local;
            sMatrix* matrix = objectGetMatrix(unit->getBody());
            if (unit->getSeats()->hasDriver() == 0) {
                controller->stopMotion();
            }
            if (controller->mRollAngle) {
                matrixRotateZ(matrix, -controller->mRollAngle);
            }
            controller->mTurnRate -= controller->mTurnRate * params->turnDamping * gameGetFrameTime();
            __ct__8sVector4Fv(&local);
            matrixInverseTransformDirection(unit->getVelocity(), matrix, &local);
            if (unitGetPlayer(unit)) {
                waterVehicleStopBeforeGround(controller, &local, controller->mCommandedSpeed, controller->mTurnRate);
            }
            if (controller->mTurnRate) {
                sVehicleAttachPoints* attach = unit->getAttachPoints();
                if (attach && (attach->mFlags684 & 2)) {
                    f32 lift = lerp(attach->mFrontWheelZ, attach->mRearWheelZ, 0.67f);
                    addInPlace(matrix->mRow[3], scaledOutOfLine(matrix->mRow[2], lift));
                    matrixRotateY(matrix, controller->mTurnRate * gameGetFrameTime());
                    subFrom(matrix->mRow[3], scaledOutOfLine(matrix->mRow[2], lift));
                } else {
                    matrixRotateY(matrix, controller->mTurnRate * gameGetFrameTime());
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
            f32 absY = floatAbs(local.getY());
            f32 dt = gameGetFrameTime();
            f32 minDragY = mathMin(floatAbs(local.y), dt);
            drag.y = mathClamp(drag.y, minDragY, absY);
            if (local.y < 0.0f) {
                drag.y = -drag.y;
            }
            local.y -= drag.y;
            if (fabsf(controller->mCommandedSpeed) > 0.0f) {
                f32 dragX = floatAbs(drag.x);
                f32 dragY = floatAbs(drag.y);
                f32 bleed = params->speedBleedFactor * (dragX + dragY);
                if (local.z < 0.0f) {
                    bleed = -bleed;
                }
                local.z -= bleed;
            }
            error = controller->mCommandedSpeed - local.z;
            f32 step;
            if (controller->mCommandedSpeed >= 0.0f) {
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
                f32 speed = unitGetSpeed(unit);
                f32 speedAgain = unitGetSpeed(unit);
                f32 speedSquared = speedAgain * speed;
                if (speedSquared) {
                    controller->setStopDistance(speedSquared / (2.0f * params->brakingAccln));
                }
                frame = gameGetFrameTime();
                addInPlace(matrix->mRow[3], scaledOutOfLine(*unit->getVelocity(), frame));
                unit->mFlags |= 0x60000;
            }
            controller->updateGroundContact();
            if (!(unit->mFlags & 0x101000)) {
                surfacePhysicsSetHitObject(unit->getPhysicsController(), 0);
                surfacePhysicsSetHitVehicle(unit->getPhysicsController(), 0);
                controller->mSteerState.restart(0.5f);
                unitTouchUnitsInRadius(unit, mathMax(0.0f, 5.0f + controller->getStopDistance()));
                moveWatchCountFrames(&controller->mMoveWatch, unit);
            }
            sVector4 push = scaledOutOfLine(*waterVehicleGetPush(controller), 3.0f);
            if (vec3SquaredLength(&push) > 0.0f) {
                addInPlace(world, push);
                unitSetVelocity(unit, &world);
                unitSetSpeed(unit, vec3Length(unit->getVelocity()));
                matrixInverseTransformDirection(&world, matrix, &local);
                unitSetLocalVelocity(unit, &local);
            }
            if (params->maxRoll) {
                f32 ratio = floatAbs(unitGetLocalVelocity(unit)->z) / params->attackSpeed;
                f32 desired = -params->maxRoll * ratio;
                f32 roll = mathClamp(desired - controller->mRollAngle, -params->maxRollRate, params->maxRollRate);
                controller->mRollAngle += roll;
                unit->mFlags |= 0x60000;
            }
            controller->mWavePhase += params->mBobSpeed * (params->mBobVelocityFactor * (0.003f * unitGetSpeed(unit)) + 0.1f);
            controller->mRollAngle = params->mBobRollAmount * cameraCosFloat(controller->mWavePhase);
            f32 pitch = params->mBobPitchAmount * cameraSinFloat(0.793f * controller->mWavePhase);
            matrixRotateZ(matrix, controller->mRollAngle);
            matrixRotateX(matrix, pitch);
        }
    } else if (objectIsLive(unit)) {
        steerFollowGround(controller);
    }
    controller->mTurnRate = mathClamp(controller->mTurnRate, -params->maxTurnRate, params->maxTurnRate);
    f32 full = 1.0f;
    f32 reduced = 0.75f;
    unit->setThrottle(controller->mCommandedSpeed * mathMax(full, reduced) / params->attackSpeed);
}

extern "C" void waterVehicleControllerMoveRemote() {
}

extern "C" void waterVehicleStopBeforeGround(cWaterVehicleController* controller, sVector4* velocity, f32, f32 turn) {
    int blocked = 0;
    cNodeHierarchy* box = controller->mpUnit->mpModel->mpResource;
    f32 dt = gFrameTime;
    sVector4 ahead = psScale4XyFirst(*velocity, dt);
    sVector4 a(box->mMin.x, box->mMin.y, box->mMax.z, 1.0f);
    sVector4 b(box->mMax.x, box->mMin.y, box->mMax.z, 1.0f);
    sVector4 c(box->mMin.x, box->mMin.y, box->mMin.z, 1.0f);
    sVector4 d(box->mMax.x, box->mMin.y, box->mMin.z, 1.0f);
    waterVehicleIsShallowAtPoint(controller, turn, psAdd3(a, ahead));                // the result of this probe is not used
    if (waterVehicleIsShallowAtPoint(controller, turn, psAdd3(b, ahead))) {
        blocked |= 1;
    }
    if (waterVehicleIsShallowAtPoint(controller, turn, psAdd3(c, ahead))) {
        blocked |= 2;
    }
    if (waterVehicleIsShallowAtPoint(controller, turn, psAdd3(d, ahead))) {
        blocked |= 4;
    }
    if ((blocked & 1) && controller->mCommandedSpeed > 0.0f) {
        controller->mCommandedSpeed = 0.0f;
        psCopyVec4(velocity, &gOrigin);
    } else if ((blocked & 6) && controller->mCommandedSpeed < 0.0f) {
        controller->mCommandedSpeed = 0.0f;
        psCopyVec4(velocity, &gOrigin);
    }
    if ((blocked & 4) && controller->mTurnRate < 0.0f) {
        controller->mTurnRate = 0.0f;
    } else if ((blocked & 3) && controller->mTurnRate > 0.0f) {
        controller->mTurnRate = 0.0f;
    }
}

// the offset is turned by `turn` for a frame and carried with the unit; ground at or below the world's mSeabedHeight counts as 0
extern "C" bool waterVehicleIsShallowAtPoint(cWaterVehicleController* controller, f32 turn, const sVector4& offset) {
    f32 angle = turn * gFrameTime;
    cMatrix4x4 rotation = gIdentityMatrix;
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    psMatrixRotateYRow0FirstSinCosOrder2(&rotation, sine, cosine);
    sVector4 turned;
    psXformDirInPlace(&turned, &offset, &rotation);
    cMovingUnit* unit = controller->mpUnit;
    sVector4 point;
    psXformPointXyLowXyAgain(&point, &turned, &unit->mRight);
    cGroundProbe probe(cGroundProbe::kIdFirst);
    psCopyVec4Pairs(probe.mStart, &point);
    f32 ground = probe.trace(controller->mpUnit);
    f32 waterLevel = gWorld->mWaterLevel;
    ground = (gWorldInstance->mSeabedHeight >= ground) ? 0.0f : ground;
    if (waterLevel - ground < 5.0f && ground > point.y) {
        return true;
    }
    return false;
}

// the sSteerTarget restart
static inline void restartBlock(sSteerTarget& block, f32 weight) {
    block.mWeight = weight;
    psCopyVec4(&block.mPush, &gOrigin);
    block.mSpeedLimit = 1000.0f;
    block.mFlag = 0;
}

static inline f32 waterHeadingZOf(const cWaterVehicleController* controller) {
    return controller->mDriveDirZ;
}

static inline f32 barrelTargetOf(const cWaterVehicleController* controller) {
    return controller->mBarrelTarget;
}

static inline f32 stoppingDistanceOf(const cWaterVehicleController* controller) {
    return controller->mStopDistance;
}

static inline f32 directionZOf(const sVector4& v) {
    return v.z;
}

// the radius the unit pushes others away in: its stopping distance and 5 more, at least 0
static inline f32 touchRadiusOf(cWaterVehicleController* controller) {
    return maxByDifference(0.0f, 5.0f + stoppingDistanceOf(controller));
}

// as cGroundVehicleController::driveWithPhysics
extern "C" void waterVehicleDriveWithPhysics(cWaterVehicleController* controller) {
    cMovingUnit* unit = controller->mpUnit;
    cSurfaceVehiclePhysics* physics = unit->getPhysicsController();
    cSurfaceVehiclePhysicsBase* params = physics->getParams();
    if (!(unit->mUnitFlags & 0x80) && !(unit->mFlags & 0x100000)) {
        if (unit->getSeats()->hasDriver() == 0) {
            controller->stopMotion();
        }
        f32 speed = unit->mSpeed;
        if (speed) {
            f32 speedSquared = speed * speed;
            if (speedSquared) {
                controller->mStopDistance = speedSquared / (2.0f * params->brakingAccln);
            }
            unit->mFlags |= 0x60000;
        }
        if (!(unit->mFlags & 0x101000)) {
            moveWatchCountFrames(&controller->mMoveWatch, unit);
            unit->physics()->mFlagB0 = 0;
            unit->physics()->mFlagB1 = 0;
            restartBlock(controller->mSteerState, 0.5f);
            unitTouchUnitsInRadius(unit, touchRadiusOf(controller));
        }
    }
    f32 full = 1.0f;
    f32 factor = maxByDifference(full, 0.75f);
    f32 throttle;
    if (params->controlEngineScale > 0.0f && controller->mpUnit->mpPlayer == 0) {
        throttle = steerUpdateSpeedControl(controller);
    } else {
        throttle = controller->mCommandedSpeed * factor / params->attackSpeed;
    }
    unit->mThrottle = throttle;
    if (controller->mDriveSpeed < 0.0f) {
        physics->mFlag9C = 1;
    } else {
        physics->mFlag9C = 0;
    }
    int moving = 1;
    if (!(std::fabs(controller->mDriveDirX) > 0.1f) && (std::fabs(controller->mDriveDirZ) > 0.1f) == 0) {
        moving = 0;
    }
    sVector4 direction = controller->mpUnit->mForward;
    direction.y = 0.0f;
    normalise(direction);
    f32 bodyHeading;
    f32 heading = atan2f(direction.x, directionZOf(direction));   // MSL's float atan2
    if (moving) {
        bodyHeading = (f32)atan2(controller->mDriveDirX, waterHeadingZOf(controller));
    } else {
        bodyHeading = heading;
    }
    if (controller->mbTurretAimGiven) {
        if (vehicleWeaponIsAiming(unit) == 0) {
            physics->setHeadingTarget(controller->mTurretTarget);
        } else {
            physics->setTurretAndBarrelTargets(controller->mTurretTarget, barrelTargetOf(controller));
        }
        return;
    }
    f32 target = bodyHeading;
    if (controller->mbAddHeadingOffset) {
        target = bodyHeading + controller->mHeadingOffset;
    }
    physics->setHeadingTarget(target);
    if (controller->mbTurretAimPending) {
        physics->setTurretAndBarrelTargets(controller->mTurretTarget, barrelTargetOf(controller));
        controller->mbTurretAimPending = 0;
        return;
    }
    if (controller->mpUnit->mpPlayer) {
        physics->setTurretTarget(bodyHeading);
    } else {
        physics->setTurretTarget(heading);
    }
}

// the bounding spheres are grown by 5 %
extern "C" void waterVehicleAddPushFromUnit(cWaterVehicleController* controller, cMovingUnit* other) {
    cMovingUnit* unit = controller->mpUnit;
    if (unit->getModel() && other->getCollisionModel()) {
        cAnimatedModel* modelA = unit->getModel();
        sVector4 sphereA;
        sphereA.x = modelA->mWorldEntry[0];
        sphereA.y = modelA->mWorldEntry[1];
        sphereA.z = modelA->mWorldEntry[2];
        sphereA.w = modelA->mBoundingRadius;
        sphereA.w *= 1.05f;
        cAnimatedModel* modelB = other->getCollisionModel();
        sVector4 sphereB;
        sphereB.x = modelB->mWorldEntry[0];
        sphereB.y = modelB->mWorldEntry[1];
        sphereB.z = modelB->mWorldEntry[2];
        sphereB.w = modelB->mBoundingRadius;
        sphereB.w *= 1.05f;
        sVector4 flat = psSub3Pairs(sphereA, sphereB);
        flat.y = 0.0f;
        f32 overlap = sphereA.w + sphereB.w - fastSqrtAssigned(vecLengthSq(&flat));
        if (overlap > 0.0f) {
            f32 length = overlap / sphereA.w;
            setLength(flat, length);
            psAddVec3(&controller->mPush, &controller->mPush, &flat);
        }
    }
}

extern "C" sVector4* waterVehicleGetPush(cWaterVehicleController* controller) {
    return &controller->mPush;
}
