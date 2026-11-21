// The motion network state (cMotionNetSender) and the state machine of the vehicle controller (cSurfaceVehicleController): its constructor,
// the frame update, the steering, turn and speed helpers and the route's bend limit.
#include "game/cSurfaceVehicleController.h"
#include "game/cMotionNetSender.h"
#include "game/cCharacterMovementController.h"
#include "game/cMovingUnit.h"
#include "game/cCharacter.h"
#include "game/cAnimatedModel.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/net/cOrder.h"
#include "game/net/cActionStack.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/fastSqrt.h"
#include "game/frame_time.h"
#include "game/turn_rate.h"
#include "game/net/sProbe.h"
#include "game/physics_calls.h"
#include "game/net/cGame.h"
#include "game/net/cNetGame.h"
#include "game/cSurfaceVehiclePhysicsBase.h"
#include "MSL/math.h"
#include "game/msl_math_calls.h"
#include "game/sU8ColorAligned.h"
#include "game/cReflectedPhysicsParams.h"
#include "game/cPathWorldQuery.h"
#include "game/cSeatList.h"
#include "game/cUnitBase.h"
#include "game/sVectorXZ.h"
#include "game/sControlOrder.h"
#include "game/net/cPathWorld.h"
#include "game/cGroundProbe.h"
#include "game/sVehicleAttachPoints.h"
#include "game/cSurfaceVehicleBase.h"
#include "game/startup_calls.h"
#include "game/sVector2.h"
#include "game/cWorld.h"
#include "game/ground_height_calls.h"
#include "game/sWaterHit.h"
#include "game/cNodeHierarchy.h"
#include "game/scalar_ops.h"
#include "game/cMovementController.h"
#include "game/cPathRequestQueue.h"
#include "game/physics/cPhysHandle.h"
#include "game/fxMath.h"
#include "game/unitSteering.h"
#include "game/cUnit.h"

// sStateName's explicit zeros stay in initialised data
#pragma explicit_zero_data on

extern "C" {
f32 unitGetHeadingAngle(cUnit* unit);
int worldIsCellLoadedAt(cWorld* world, const sVector2* xz);                     // nonzero once the ground at (x, z) is there
int moveIsObjectPickable(cMovementController* controller);
sControlOrder* moveGetCurrentOrder(cMovementController* controller);
class cPhysHandle;
}
extern const f32 kNearlyOne;
extern u8 kColourByteBlack[4];
extern u32 gGameFrame;                    // the game time counter
extern const f32 kThreeHalfPi;              // 3pi/2 (defined at the end of the file)
extern const f32 kTiltLevelThreshold;
extern f32 kVector2Zero[2];

// the steering state (sSteerTarget names the parts cGroundVehicleController uses)
// the unit's flags, read inside an inline
static inline u32 flagsOf(const cMovingUnit* unit) { return unit->mFlags5F4; }

static inline sSteerState* steerOf(cSurfaceVehicleController* controller) {
    return reinterpret_cast<sSteerState*>(&controller->mSteerState);
}

// the larger of a and b, as an if with two returns
static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

// the same through references (tiltToGround's caps on the tilt step)
static inline f32 maxfRef(const f32& a, const f32& b) {
    f32 x = a;
    f32 y = b;
    f32 d = x - y;
    if (d >= 0.0f) {
        return x;
    }
    return y;
}

// maxfRef with its locals declared in reverse
static inline f32 maxfRefRev(const f32& a, const f32& b) {
    f32 d, y, x;
    x = a;
    y = b;
    d = x - y;
    if (d >= 0.0f) {
        return x;
    }
    return y;
}

static inline f32 minfRef(const f32& a, const f32& b) {
    f32 y, d, x;
    x = a;
    y = b;
    d = y - x;
    if (d >= 0.0f) {
        y = x;
    }
    return y;
}

// the same with the difference as a temporary
static inline f32 maxfInline(f32 a, f32 b) {
    return (a - b >= 0.0f) ? a : b;
}

static inline f32 minfInline(f32 a, f32 b) {
    return (b - a >= 0.0f) ? a : b;
}

void cMotionNetSender::fillMotionMessage() {
    unitStateFillMotionMessage(this, &mMessage);
}

extern "C" void unitStateFillMotionMessage(cUnitNetSender* state, cNetMotionMessage* message) {
    message->mObjectId = state->mpOwner->mObjectId;
    message->mPosition.x = state->mpOwner->mPosition.x;
    message->mPosition.y = state->mpOwner->mPosition.y;
    message->mPosition.z = state->mpOwner->mPosition.z;
    message->mHeading = unitGetHeadingAngle(state->mpOwner);
    if (state->mpOwner->isKindOf(&cCharacter::sClass)) {
        cCharacterMovementController* source = reinterpret_cast<cCharacterMovementController*>(state->mpOwner->getMoveController());  // the movement controller
        message->mVelocity.x = source->mDesiredVelocity.x;
        message->mVelocity.y = source->mDesiredVelocity.y;
        message->mVelocity.z = source->mDesiredVelocity.z;
    } else {
        state->mpOwner->getMoveController();
        message->mVelocity.x = state->mpOwner->mVelocity.x;
        message->mVelocity.y = state->mpOwner->mVelocity.y;
        message->mVelocity.z = state->mpOwner->mVelocity.z;
    }
}

// the message about to be sent matches the one sent last (the same position, heading, speed and object)
static inline int sameMotion(const cNetMotionMessage& a, const cNetMotionMessage& b) {
    return a.mPosition.x == b.mPosition.x && a.mPosition.y == b.mPosition.y && a.mPosition.z == b.mPosition.z &&
           a.mHeading == b.mHeading && a.mVelocity.x == b.mVelocity.x && a.mVelocity.y == b.mVelocity.y &&
           a.mVelocity.z == b.mVelocity.z && a.mObjectId == b.mObjectId;
}

// sends the unit's motion; mUnchangedFrames counts the frames it has not changed
void cMotionNetSender::sendMotion() {
    cNetMotionMessage message;
    unitStateFillMotionMessage(this, &message);
    if (gGame.mIsNetworkGame) {
        message.dispatch(gGame.mpSession->mpMessages);
    }
    if (sameMotion(mMessage, message)) {
        mUnchangedFrames++;
    } else {
        mMessage = message;
        mUnchangedFrames = 0;
    }
}

// the time until the next send: 1/12 s, doubled per unchanged frame after the second, 0.5 s at most
f32 cMotionNetSender::getMotionSendInterval() {
    cNetMotionMessage message;
    f32 interval = 0.083333336f;
    unitStateFillMotionMessage(this, &message);
    if (sameMotion(message, mMessage)) {
        if (mUnchangedFrames < 0) {
            return 3.402823466e+38f;
        }
        for (int i = 2; i < mUnchangedFrames; i++) {
            interval *= 2.0f;
            if (interval > 0.5f) {
                return 0.5f;
            }
        }
    }
    return interval;
}

// the aim targets (steerSetDrive / steerSetTurretAim set them)
inline void cSurfaceVehicleController::resetAim() {
    mbAddHeadingOffset = 0;
    mHeadingOffset = 0.0f;
    mbTurretAimGiven = 0;
    mbTurretAimPending = 0;
    mTurretTarget = 0.0f;
    mBarrelTarget = 0.0f;
    mDriveSpeed = 0.0f;
    mDriveDirX = 0.0f;
    mDriveDirZ = 0.0f;
}

inline void cSurfaceVehicleController::resetMove() {
    mbAvoiding = 0;
    mAvoidTime = 0.0f;
    mbAvoidLeft = 0;
    mbAvoidRight = 0;
    mAvoidDirX = 0.0f;
    mAvoidDirZ = 0.0f;
    mWantedSpeed = 0.0f;
    mHeadingX = 0.0f;
    mHeadingZ = 0.0f;
}

inline void cSurfaceVehicleController::resetDrive() {
    mBendSpeedLimit = 0.0f;
    mbHadSteerTarget = 0;
    mbHadLegs = 0;
    mNextLegIndex = 0;
    mbPassedLegPoint = 0;
    mbHasLegs = 0;
    mCrossTrackDistance = 0.0f;
    mAngleToLegOut = 0.0f;
    mAngleToLegIn = 0.0f;
    mHeadingError = 0.0f;
    mDistanceToTarget = 0.0f;
    mbFollowOrderLeg = 0;
    mbInsideSceneryCluster = 0;
    mLegPointZ = 0.0f;
    mLegPointX = 0.0f;
    mLegFractionLeft = 0.0f;
}

cSurfaceVehicleController::cSurfaceVehicleController(cMovingUnit* unit)
    : cVehicleController(unit) {
    sSteerState* steer = steerOf(this);
    steer->mSpeedLimit = 1000.0f;
    steer->mPush.x = 0.0f;
    steer->mPush.y = 0.0f;
    steer->mPush.z = 0.0f;
    steer->mPush.w = 1.0f;
    steer->mGoal.x = 0.0f;
    steer->mGoal.y = 0.0f;
    steer->mGoal.z = 0.0f;
    steer->mGoal.w = 1.0f;
    steer->mAhead.x = 0.0f;
    steer->mAhead.y = 0.0f;
    steer->mAhead.z = 0.0f;
    steer->mAhead.w = 1.0f;
    steer->mProbeIndex = 0;
    steer->mFlag = 0;
    steer->mToGoal.x = 0.0f;
    steer->mToGoal.y = 0.0f;
    steer->mToGoal.z = 0.0f;
    steer->mToGoal.w = 1.0f;
    f32* probe = steer->mProbe;
    for (int i = 0; i < 8; i++) {
        *probe++ = 0.0f;
    }
    steer->mBrakeWeight = 0.0f;
    psCopyVec4(&steer->mPush, &gOrigin);
    steer->mSpeedLimit = 1000.0f;
    steer->mFlag = 0;
    resetAim();
    resetMove();
    resetDrive();
    mStuckFrames = 0;
    mProbeCountdown = 0;
    f32 frame = gFrameTime;
    mMaxPitchStep = 1.0367256f * frame;
    mbBraking = 0;
    mRollAngle = 0.0f;
    mSteer364 = kVector2Zero[0];
    mSteer368 = kVector2Zero[1];
    mbPathClear = 1;
    mCommandedSpeedRatio = 0.0f;
    mActualSpeedRatio = 0.0f;
    mThrottle = 0.0f;
    mSpeedErrorRate = 0.0f;
    mSpeedErrorIntegral = 0.0f;
    mEngineScale = 100.0f;
    mEngineDamping = -0.1f;
    mEngineError = 0.1f;
    mThrottleMin = -1.0f;
    mThrottleMax = 1.0f;
    mbRemoteOrderSteering = 0;
    resetMove();
    resetAim();
    goalChanged();
    mTurnRate = 0.0f;
    mCommandedSpeed = 0.0f;
    resetMovement();
}

cSurfaceVehicleController::~cSurfaceVehicleController() {
}

// back to the start state
void cSurfaceVehicleController::resetMovement() {
    cMovementController::resetMovement();
    mProbeCountdown = 0;
    mRollAngle = 0.0f;
    f32 frame = gFrameTime;
    mbBraking = 0;
    mMaxPitchStep = 1.0367256f * frame;
    mSteer364 = kVector2Zero[0];
    mSteer368 = kVector2Zero[1];
    mStuckFrames = 0;
    resetMove();
    resetAim();
    goalChanged();
    mbPathClear = 1;
    mTurnRate = 0.0f;
    mCommandedSpeed = 0.0f;
    mbDrivingOffCarrier = 0;
    resetDrive();
}

// out = a x b over xyz; w is a's
static inline void cross3(sVector4& out, const sVector4& a, const sVector4& b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
    out.w = a.w;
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

// normalizeXyz with the Newton-step square root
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

// stands the unit upright (up = y, the facing kept flat)
extern "C" void unitStandUpright(cSurfaceVehicleController*, cMovingUnit* unit) {
    psCopyVec4(&unit->mUp, &gAxisY);
    unit->mUp.w = 0.0f;
    cross3(unit->mRight, unit->mUp, unit->mForward);
    normalizeXyzNewton(unit->mRight);
    unit->mFlags5F4 |= 0x20;
    cross3(unit->mForward, unit->mRight, unit->mUp);
}

// starts in the state the order calls for, without running its enter function
void cSurfaceVehicleController::goalChanged() {
    switch (mGoal.mMode) {
    case 3:
        mEnteredState = 8;
        break;
    case 2:
    default:
        if (mGoal.mSpeed < 0.01f && mGoal.mbFaceDestination != 0) {
            mEnteredState = 3;
        } else {
            mEnteredState = 0;
        }
        break;
    }
    mStateId = mEnteredState;
    psCopyVec4(&mLastSteering, &gOrigin);
}

// the goal's reach first, then the size added as reach = reach + size
int cSurfaceVehicleController::hasReachedGoal() {
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mCurrentTarget);
    flat.y = 0.0f;
    cAnimatedModel* model = mpUnit->getModel();
    f32 reach = mGoal.mStopRadius;
    reach = reach + model->mBoundingRadius;
    f32 distance = psLengthSq3(&flat);
    mLastDistanceSq = distance;
    return distance <= reach * reach;
}

extern "C" void steerSeekStopped(cSurfaceVehicleController* controller) {
    sSteerState* steer = steerOf(controller);
    psCopyVec4HiFirst(&steer->mGoal, &gOrigin);
    psCopyVec4HiFirst(&steer->mAhead, &gOrigin);
    steerSeek(controller, &controller->mGoal.mDestination, steer);
    sVector4 toGoal = psSub3Pairs(controller->mSteerTarget, controller->mpUnit->mPosition);
    psCopyVec4HiFirst(&steerOf(controller)->mToGoal, &toGoal);
    steerSumPushes(controller, 0);
    controller->mWantedSpeed = 0.0f;
}

extern "C" void steerStop(cSurfaceVehicleController* controller) {
    controller->mWantedSpeed = 0.0f;
}

// steers to the position asked for (mSteerTarget when mbHasSteerTarget is set, else mGoal.mCurrentTarget)
extern "C" void steerSeekTarget(cSurfaceVehicleController* controller, int keepSpeed) {
    sVector4 target;
    if (controller->mbHasSteerTarget) {
        psCopyVec4(&target, &controller->mSteerTarget);
    } else {
        psCopyVec4(&target, &controller->mGoal.mCurrentTarget);
    }
    sVector4 toGoal = psSub3AzPtr(target, controller->mpUnit->mPosition);
    psCopyVec4HiFirst(&steerOf(controller)->mToGoal, &toGoal);
    sSteerState* steer = steerOf(controller);
    psCopyVec4HiFirst(&steer->mGoal, &gOrigin);
    psCopyVec4HiFirst(&steer->mAhead, &gOrigin);
    steerSeek(controller, &target, steer);
    steerSumPushes(controller, 0);
    if (!keepSpeed) {
        cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
        controller->mWantedSpeed = -minf(params->reverseSpeed, 5.0f);
    } else {
        f32 speed = steerStopsBeforeGoal(controller, controller->mpUnit->mSpeed);
        controller->mWantedSpeed = minf(controller->mWantedSpeed, speed);
    }
}

// the heading kept flat in mHeadingX / mHeadingZ: (x, z) made length 1 unless both are below 0.1
static inline bool isAboveTenth(f32 v) {
    f32 size = (f32)fabs(v);
    return size > 0.1f;
}

static inline bool isClearOfZero(const f32& x, const f32& z) {
    f32 sizeX = (f32)fabs(x);
    return sizeX > 0.1f || isAboveTenth(z);
}

static inline void normalizeFlat(f32& x, f32& z) {
    if (isClearOfZero(x, z)) {
        f32 length = fastSqrt(x * x + z * z);
        if (length > 1e-6f) {
            f32 scale = 1.0f / length;
            x *= scale;
            z *= scale;
        } else {
            z = 0.0f;
            x = 0.0f;
        }
    }
}

static inline void normalizeFlatBody(f32& x, f32& z) {
    f32 length = fastSqrt(x * x + z * z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        x *= scale;
        z *= scale;
    } else {
        z = 0.0f;
        x = 0.0f;
    }
}

// normalizeFlat's body for steerFaceTarget, which makes the near-zero test itself (fast square root)
static inline void normalizeFlatFast(f32& x, f32& z) {
    f32 length = fastSqrtAssigned(x * x + z * z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        x *= scale;
        z *= scale;
    } else {
        z = 0.0f;
        x = 0.0f;
    }
}

// normalizeFlat's body for steerTurnTowardsHeading, which makes the near-zero test itself (Newton-step square root)
static inline void normalizeFlatLength(f32& x, f32& z) {
    f32 length = psSqrtNewton(x * x + z * z);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        x *= scale;
        z *= scale;
    } else {
        z = 0.0f;
        x = 0.0f;
    }
}

static inline void setFlatHeading(cSurfaceVehicleController* controller, f32 x, f32 z) {
    controller->mHeadingX = x;
    controller->mHeadingZ = z;
    normalizeFlat(controller->mHeadingX, controller->mHeadingZ);
}

// the flat direction to the position asked for, when the unit is not there yet
extern "C" void steerFaceTarget(cSurfaceVehicleController* controller) {
    const sVector4* position = controller->mbHasSteerTarget ? &controller->mSteerTarget : &controller->mGoal.mCurrentTarget;
    sVector4 target = *position;
    sVector4 toGoal = psSub3(target, controller->mpUnit->mPosition);
    f32 reach = controller->mbHasSteerTarget ? 0.0f : controller->mGoal.mStopRadius;
    f32 size = controller->mpUnit->getModel()->mBoundingRadius;
    reach = size + reach;
    f32 distanceSq = toGoal.x * toGoal.x + toGoal.z * toGoal.z;
    if (distanceSq > reach * reach) {
        controller->mHeadingX = toGoal.x;
        controller->mHeadingZ = toGoal.z;
        bool hasHeading = true;
        f64 headingSize = fabs(controller->mHeadingX);
        f32 headingX = (f32)headingSize;
        if (!(headingX > 0.1f)) {
            if (!isAboveTenth(controller->mHeadingZ)) {
                hasHeading = false;
            }
        }
        if (hasHeading) {
            normalizeFlatFast(controller->mHeadingX, controller->mHeadingZ);
        }
    }
    controller->mWantedSpeed = 0.0f;
}

extern "C" void steerSeekMoving(cSurfaceVehicleController*) {
}

// follows the waypoint's segment; the speed is kept to what still stops the unit at the segment's end
extern "C" void steerFollowWaypoint(cSurfaceVehicleController* controller, int keepSpeed) {
    f32 dot;
    sVector4 toGoal = psSub3(controller->mGoal.mTargetPosition, controller->mpUnit->mPosition);
    toGoal.y = 0.0f;
    psCopyVec4(&steerOf(controller)->mToGoal, &toGoal);
    sSteerState* steer = steerOf(controller);
    psCopyVec4HiFirst(&steer->mGoal, &gOrigin);
    psCopyVec4HiFirst(&steer->mAhead, &gOrigin);
    sTargetNode* target = controller->mGoal.mpTargetNode;
    steerFollowSegment(controller, target, steer);
    steerSumPushes(controller, 0);
    f32 speed = controller->mWantedSpeed;
    if (!keepSpeed) {
        cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
        speed = maxf(-params->reverseSpeed, -5.0f);
    } else {
        sVectorXZ offset;
        offset.x = target->mPlace.mPos.x;
        offset.z = target->mPlace.mPos.z;
        offset.x -= controller->mpUnit->mPosition.x;
        offset.z -= controller->mpUnit->mPosition.z;
        dot = offset.x * target->mPlace.mDir.x + offset.z * target->mPlace.mDir.z;
        f32 lengthSq = offset.x * offset.x + offset.z * offset.z;
        f32 distance = squareRoot(lengthSq);
        f32 along = maxf(dot, 0.0f);
        cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
        f32 hi = target->mPlace.mLeaderSpeed;
        f32 lo = target->mPlace.mSpeed;
        f32 gap = hi - lo;
        f32 brake = gap >= 0.0f ? lo : hi;
        f32 stop = mathSolveQuadraticScaled(controller, speed, along, brake,
                                            0.3f * params->brakingAccln);
        f32 limit = mathRemapRange(1, distance, 7.0f, 15.0f, stop, speed);
        f32 d = limit - speed;
        if (d < 0.0f) {
            speed = limit;
        }
    }
    controller->mWantedSpeed = speed;
}

extern "C" void steerFollowWaypointStopped(cSurfaceVehicleController* controller) {
    steerFollowWaypoint(controller, 1);
    controller->mWantedSpeed = 0.0f;
}

extern "C" void steerFollowRoute(cSurfaceVehicleController* controller) {
    sSteerState* steer = steerOf(controller);
    sVector4 toGoal = psSub3Pairs(controller->mGoal.mTargetPosition, controller->mpUnit->mPosition);
    toGoal.y = 0.0f;
    psCopyVec4(&steerOf(controller)->mToGoal, &toGoal);
    psCopyVec4HiFirst(&steer->mGoal, &gOrigin);
    psCopyVec4HiFirst(&steer->mAhead, &gOrigin);
    sTargetNode* target = controller->mGoal.mpTargetNode;
    steerFollowSegment(controller, target, steerOf(controller));
    steerRouteAhead(controller, target, steerOf(controller));
    steerSumPushes(controller, 0);
    controller->mWantedSpeed = 0.0f;
}

static inline void subtractFrom(sVector4* v, const sVector4* d) { psSubVec3FromKeep(v, d); }
static inline void copyRef(sVector4* out, const sVector4& in) { psCopyVec4(out, &in); }
static inline void scaleInto(sVector4* out, const sVector4& in, f32 s) { psScaleVec4(out, &in, s); }
// the steering pushes summed into the velocity: the speed asked for and the heading (mHeadingX / mHeadingZ); the sum
// is smoothed with the last one (mLastSteering) and, when an axis is given, kept along it
extern "C" void steerSumPushes(cSurfaceVehicleController* controller, const sVector4* axis) {
    controller->resetMove();
    sVector4 velocity = *controller->mpUnit->getVelocity();
    f32 speed = psSqrtNewton(psLengthSq3(&velocity));     // unused: the variable is the asked speed below
    steerDebugDrawPushes(steerOf(controller));
    f32 goalScale;
    f32 goalLimit;
    f32 scale = 0.9f;
    f32 limit = 0.5f;
    goalScale = scale;
    goalLimit = limit;
    f32 smoothing = 0.4f;
    int state = controller->mGoal.mMode;
    if (state == 3) {
        goalScale = scale;
        goalLimit = limit;
    } else if (state == 2 || state == 4) {
        goalScale = 1.0f;
        goalLimit = 0.2f;
    }
    sVector4 push;
    sVector4 goal;
    sVector4 ahead;
    vectorScaleLimited(controller, &push, &steerOf(controller)->mPush, scale, limit);
    vectorScaleLimited(controller, &goal, &steerOf(controller)->mGoal, goalScale, goalLimit);
    vectorScaleLimited(controller, &ahead, &steerOf(controller)->mAhead, scale, limit);
    sVector4 steering = psAdd3(psAdd3(goal, push), ahead);
    scaleInto(&steering, psAdd3(psScale4(steering, 1.0f - smoothing), psScale4XyFirst(controller->mLastSteering, smoothing)), kNearlyOne);
    if (axis) {
        copyRef(&steering, psScale4(*axis, psDot3(&steering, axis)));
    }
    psCopyVec4(&controller->mLastSteering, &steering);
    psAddVec3To(&velocity, &steering);
    speed = controller->mGoal.mSpeed;
    f32 full = 1.0f;
    f32 asked = speed * full;
    cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
    f32 attackSpeed = params->attackSpeed;
    f32 speedLimit = steerOf(controller)->mSpeedLimit;
    f32 attackRoom = attackSpeed - asked;
    f32 limitRoom = speedLimit - speed;
    controller->mWantedSpeed = attackRoom >= 0.0f ? asked : attackSpeed;
    f32 limited = limitRoom >= 0.0f ? speed : speedLimit;
    if (limited > 0.15f) {
        controller->mHeadingX = velocity.x;
        controller->mHeadingZ = velocity.z;
        bool hasHeading = true;
        f64 headingSize = fabs(controller->mHeadingX);
        f32 headingX = (f32)headingSize;
        if (!(headingX > 0.1f)) {
            if (!isAboveTenth(controller->mHeadingZ)) {
                hasHeading = false;
            }
        }
        if (hasHeading) {
            normalizeFlatFast(controller->mHeadingX, controller->mHeadingZ);
        }
    } else {
        cMovingUnit* unit = controller->mpUnit;
        f32 z = unit->mForward.z;
        f32 x = unit->mForward.x;
        controller->mHeadingX = x;
        controller->mHeadingZ = z;
        bool hasForward = true;
        f64 forwardSize = fabs(controller->mHeadingX);
        f32 forwardX = (f32)forwardSize;
        if (!(forwardX > 0.1f)) {
            if (!isAboveTenth(controller->mHeadingZ)) {
                hasForward = false;
            }
        }
        if (hasForward) {
            normalizeFlatFast(controller->mHeadingX, controller->mHeadingZ);
        }
    }
}

extern "C" void vectorScaleLimited(cSurfaceVehicleController*, sVector4* out, const sVector4* in, f32 scale, f32 limit) {
    f32 s0 = scale;
    f32 s1 = s0;
    f32 s2 = s1;
    scaleInto(out, *in, s2);
    vectorShorten(out, limit);
}

// the unit's speed, read through an inline
static inline f32 speedOf(const cMovingUnit* unit) { return unit->mSpeed; }

// the turn towards the heading (mHeadingX / mHeadingZ) into the drive direction (mDriveDirX / mDriveDirZ) and the speed the turn allows (mDriveSpeed)
extern "C" void steerTurnTowardsHeading(cSurfaceVehicleController* controller) {
    cMovingUnit* unit = controller->mpUnit;
    sVector4 heading(controller->mHeadingX, 0.0f, controller->mHeadingZ, 1.0f);
    sVector4 forward = unit->mForward;
    forward.y = 0.0f;
    f32 speed = speedOf(unit);
    f32 wanted = controller->mWantedSpeed;
    f32 change = wanted - speed;
    normalizeXyz(forward);
    f32 angle = 0.0f;
    bool hasHeading = true;
    f64 headingSize = fabs(controller->mHeadingX);
    f32 headingX = (f32)headingSize;
    if (!(headingX > 0.1f)) {
        if (!isAboveTenth(controller->mHeadingZ)) {
            hasHeading = false;
        }
    }
    if (hasHeading) {
        angle = mathAcosClamped(psDot3(&heading, &forward));
    }
    cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
    f32 maxTurn;
    f32 outerTurn;
    f32 side;
    f32 s;
    f32 slowSpeed;
    f32 outerAngle;
    f32 angleScale;
    f32 innerAngle;
    if (params->mPhysicsParams->mSteeringMode == 0) {
        outerTurn = 0.0f;
        maxTurn = 3.1415927f;
        slowSpeed = outerTurn;
        outerAngle = 1.0471976f;
        angleScale = 1.0f;
        innerAngle = 0.5235988f;
    } else {
        slowSpeed = 2.0f;
        maxTurn = 3.1415927f;
        angleScale = slowSpeed;
        outerTurn = 0.0f;
        outerAngle = 1.5707964f;
        innerAngle = 0.5235988f;
    }
    if (speed < 3.0f && speed < wanted) {
        wanted *= mathRemapRange(1, speed, 0.0f, 3.0f, 10.0f, 1.0f);
    }
    if (angle > innerAngle) {
        angle = angleScale * (angle - innerAngle) + innerAngle;
        f32 headroom = 2.8274333f - angle;
        if (headroom < 0.0f) {
            angle = 2.8274333f;
        }
    }
    // unused results
    if (speed > 0.0f) {
        if (change > 0.0f) {
            f32 unused = change * 2.0f;
        }
        f32 unused = speed * 2.0f;
    } else {
        if (change < 0.0f) {
            f32 unused = change * 2.0f;
        }
    }
    controller->mDriveSpeed = minByDifference(wanted, mathRemapRange(1, angle, 0.0f, outerAngle, params->attackSpeed, slowSpeed));
    side = 0.0f;
    bool hasSide = true;
    f64 sideSize = fabs(controller->mHeadingX);
    f32 sideX = (f32)sideSize;
    if (!(sideX > 0.1f)) {
        if (!isAboveTenth(controller->mHeadingZ)) {
            hasSide = false;
        }
    }
    if (hasSide) {
        sVector4 normal;
        cross3(normal, heading, forward);
        side = (normal.y <= 0.0f) ? 1.0f : -1.0f;
    }
    f32 limit;
    if (speed > 0.0f) {
        limit = mathRemapRange(1, -change, 0.0f, params->attackSpeed, maxTurn, outerTurn);
    } else {
        limit = maxTurn;
    }
    f32 least = minf(angle, limit);
    f32 turn = least * side;
    f32 z;
    f32 x;
    s = (f32)sin(turn);
    f32 c = (f32)cos(turn);
    x = forward.x;
    z = forward.z;
    forward.z = c * z - s * x;
    forward.x = s * z + c * x;
    controller->mDriveDirX = forward.x;
    controller->mDriveDirZ = forward.z;
    bool hasDirection = true;
    f64 directionSize = fabs(controller->mDriveDirX);
    f32 directionX = (f32)directionSize;
    if (!(directionX > 0.1f)) {
        if (!isAboveTenth(controller->mDriveDirZ)) {
            hasDirection = false;
        }
    }
    if (hasDirection) {
        normalizeFlatLength(controller->mDriveDirX, controller->mDriveDirZ);
    }
    steerDebugDrawHeading(controller, gProbeColour, kColourByteBlack, 5.5f);
}

// empty (a debug draw of the heading)
extern "C" void steerDebugDrawHeading(cSurfaceVehicleController*, const u8*, const u8*, f32) {
}

extern "C" void steerStopTurnWhenStill(cSurfaceVehicleController* controller) {
    cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
    if (controller->mCommandedSpeed == 0.0f && params->mPhysicsParams->mSteeringMode == 1) {
        controller->mTurnRate = 0.0f;
    }
}

extern "C" void steerDebugDrawState(cSurfaceVehicleController*) {
}

extern "C" int steerIsNearlyAtRest(cSurfaceVehicleController* controller) {
    const sVector4* motion = controller->mpUnit->getVelocity();
    sVector4 velocity = *motion;
    velocity.y = 0.0f;
    f32 v = psLengthSq3(&velocity);
    sVector4 pushes = psAdd3(steerOf(controller)->mGoal, steerOf(controller)->mPush);
    pushes.y = 0.0f;
    f32 p = psLengthSq3(&pushes);
    if (v < 0.0625f) {
        if (p < 0.0625f) {
            return 1;
        }
    }
    return 0;
}

// the goal's range, read through an inline
static inline f32 goalRange(const cSurfaceVehicleController* controller) { return controller->mGoal.mStopRadius; }
extern "C" void moveStopOrEndOrder(cSurfaceVehicleController* controller) {
    cAnimatedModel* model = controller->mpUnit->getModel();
    f32 reach = 10.0f + goalRange(controller);
    reach = reach + model->mBoundingRadius;
    f32 distanceSq = controller->mLastDistanceSq;
    if (distanceSq < reach * reach) {
        const sVector4* position = &controller->mpUnit->mPosition;
        psCopyVec4HiFirst(&controller->mGoal.mCurrentTarget, position);
        moveQueryTravelToPosition(controller, position, controller->getMinWaterDepth(), controller->getMaxWaterDepth(), controller->getMaxGradient());
    } else {
        moveEndCurrentOrder(controller, 1);
    }
}

// the ground plane's vectors (x, z) by value
static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ t;
    t.x = a.x - b.x;
    t.z = a.z - b.z;
    return t;
}

static inline sVectorXZ operator*(const sVectorXZ& a, f32 s) {
    sVectorXZ t;
    t.x = a.x * s;
    t.z = a.z * s;
    return t;
}

static inline f32 dotXZ(const sVectorXZ& a, const sVectorXZ& b) {
    return a.x * b.x + a.z * b.z;
}

// the point by reference
static inline void setLegPoint(cSurfaceVehicleController* controller, const sVectorXZ& point) {
    controller->mLegPointX = point.x;
    controller->mLegPointZ = point.z;
}

// mLegPointX / mLegPointZ as the flat vector they are
static inline const sVectorXZ& legPointOf(const cSurfaceVehicleController* controller) {
    return *reinterpret_cast<const sVectorXZ*>(&controller->mLegPointX);
}

static inline f32 lengthXZ(const sVectorXZ& v) {
    return psSqrtNewton(v.x * v.x + v.z * v.z);
}

// where the unit stands against the order's leg: the distance to the position asked for (mDistanceToTarget), the angles
// to the leg's two directions (mAngleToLegOut / mAngleToLegIn), the point on the leg (mLegPointX / mLegPointZ) and the heading error (mHeadingError)
extern "C" void steerMeasureOrderLeg(cSurfaceVehicleController* controller) {
    cMovingUnit* unit;
    u8 hasLegs;
    controller->resetDrive();
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (order == 0 || order->mKind != 2) {
        return;
    }
    controller->mBendSpeedLimit = steerBendSpeedLimit(controller);
    controller->mbHadSteerTarget = controller->mbHasSteerTarget;
    sVectorXZ toTarget;
    sVectorXZ legOut;
    sVectorXZ legIn;
    unit = controller->mpUnit;
    sVectorXZ forward;
    forward.set(unit->mForward.x, unit->mForward.z);
    sVectorXZ position;
    position.set(unit->mPosition.x, unit->mPosition.z);
    if (controller->mbHasSteerTarget) {
        sVectorXZ target;
        target.set(controller->mSteerTarget.x, controller->mSteerTarget.z);
        toTarget = target - position;
        controller->mDistanceToTarget = lengthXZ(toTarget);
        hasLegs = controller->getLegDirections(controller->mLegIndex, reinterpret_cast<f32*>(&legOut), reinterpret_cast<f32*>(&legIn));
        controller->mbHasLegs = hasLegs;
        f32 along = dotXZ(legOut, toTarget);
        if (hasLegs) {
            f32 legLength = lengthXZ(legOut);
            f32 scale = controller->mDistanceToTarget * legLength;
            if (scale > 0.01f) {
                controller->mAngleToLegOut = mathAcosClamped(along / scale);
                controller->mCrossTrackDistance = controller->mDistanceToTarget * mathSine(controller->mAngleToLegOut);
            } else {
                controller->mAngleToLegOut = 0.0f;
                controller->mCrossTrackDistance = 0.0f;
            }
            f32 inScale = controller->mDistanceToTarget * lengthXZ(legIn);
            f32 inAlong = dotXZ(legIn, toTarget);
            controller->mAngleToLegIn = (inScale > 0.01f) ? mathAcosClamped(inAlong / inScale) : 0.0f;
            if (legLength > 0.001f) {
                controller->mLegFractionLeft = controller->mDistanceToTarget * maxf(mathCosine(controller->mAngleToLegOut), 0.0f) / legLength;
                sVectorXZ scaled;
                scaled = legOut * controller->mLegFractionLeft;
                setLegPoint(controller, target - scaled);
            } else {
                controller->mLegFractionLeft = 0.0f;
                controller->mLegPointX = target.x;
                controller->mLegPointZ = target.z;
            }
            sVectorXZ offset;
            offset = position - legPointOf(controller);
            if (dotXZ(offset, forward) > 0.0f) {
                controller->mbPassedLegPoint = 1;
            }
        } else {
            legIn = toTarget;
            legOut = toTarget;
        }
    } else {
        sVectorXZ target;
        target.set(controller->mGoal.mCurrentTarget.x, controller->mGoal.mCurrentTarget.z);
        toTarget = target - position;
        controller->mDistanceToTarget = lengthXZ(toTarget);
        controller->mLegFractionLeft = 0.0f;
        legIn = toTarget;
        legOut = toTarget;
    }
    f32 radius = controller->mpUnit->mpModel->mBoundingRadius;
    controller->mNextLegIndex = orderSelectNextLeg(order, controller->mLegIndex, &controller->mpUnit->mPosition, radius * radius, 0.0f);
    f32 facing = dotXZ(forward, toTarget);
    f32 angle;
    if (controller->mDistanceToTarget < 0.0001f) {
        angle = 0.0f;
    } else {
        f32 distance = controller->mDistanceToTarget;
        angle = acos(facing / distance);
    }
    controller->mHeadingError = angle;
    sVectorXZ right;
    right.set(unit->mRight.x, unit->mRight.z);
    if (dotXZ(right, toTarget) < 0.0f) {
        controller->mHeadingError *= -1.0f;
    }
}

extern "C" void steerSettleAfterTumble(cHitHandler* handler) {
    cSurfaceVehicleController* controller = reinterpret_cast<cSurfaceVehicleController*>(handler);  // the caller passes the unit's controller
    cMovingUnit* unit = controller->mpUnit;
    unit->mFlags5F4 = (unit->mFlags5F4 & ~0x20) | 0x10;
    steerFollowGround(controller);
    unit->mFlags5F4 |= 0x20000000;
    unitSetVelocity(reinterpret_cast<cPhysicsObject*>(unit), &gOrigin);
    unitSetAngularVelocity(reinterpret_cast<cPhysicsObject*>(unit), &gOrigin);
}

// a move order that follows a route (path types 1 and 2)
static inline bool isRoute(const sOrderPath& path) {
    bool route = true;
    if (path.mType != 1 && path.mType != 2) {
        route = false;
    }
    return route;
}

static inline bool followsRoute(const sControlOrder* order) {
    bool result = false;
    if (order->mKind == 2 && isRoute(order->mPath)) {
        result = true;
    }
    return result;
}

static inline f32 clampUnit(f32 c) {
    return maxf(minf(c, 1.0f), -1.0f);
}

static inline f32 angleOf(f32 cosine) { return (f32)acos(cosine); }

// The state callbacks are cSurfaceVehicleController's members (cGroundVehicleNetState); the table holds their addresses as plain functions of the
// controller, so they are named here by their C symbols (a member function's address does not convert)
extern "C" {
void state0Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state0Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state0Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state0Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state1Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state1Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state1Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state1Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state2Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state2Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state2Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state2Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state3Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state3Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state3Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state3Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state4Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state4Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state4Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state4Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state5Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state5Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state5Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state5Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state6Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state6Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state6Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state6Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state7Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state7Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state7Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state8Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state8Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state8Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state8Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state9Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state9Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state9Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state9Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state10Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state10Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state10Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state10Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state11Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state11Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state11Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state11Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state12Enter__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state12Update__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state12Decide__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
void state12Exit__25cSurfaceVehicleControllerFv(cSurfaceVehicleController* controller);
}

inline sStateEntry::sStateEntry(StateFunction enter, StateFunction update, StateFunction postUpdate, StateFunction decide,
                                StateFunction exit) {
    mEnter = enter;
    mUpdate = update;
    mLateUpdate = postUpdate;
    mDecide = decide;
    mExit = exit;
}

// filled by the static initialiser: state 7 has no update of its own (state 0's)
sStateEntry cSurfaceVehicleController::sStates[13] = {
    sStateEntry(state0Enter__25cSurfaceVehicleControllerFv, state0Update__25cSurfaceVehicleControllerFv, 0, state0Decide__25cSurfaceVehicleControllerFv, state0Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state1Enter__25cSurfaceVehicleControllerFv, state1Update__25cSurfaceVehicleControllerFv, 0, state1Decide__25cSurfaceVehicleControllerFv, state1Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state2Enter__25cSurfaceVehicleControllerFv, state2Update__25cSurfaceVehicleControllerFv, 0, state2Decide__25cSurfaceVehicleControllerFv, state2Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state3Enter__25cSurfaceVehicleControllerFv, state3Update__25cSurfaceVehicleControllerFv, 0, state3Decide__25cSurfaceVehicleControllerFv, state3Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state4Enter__25cSurfaceVehicleControllerFv, state4Update__25cSurfaceVehicleControllerFv, 0, state4Decide__25cSurfaceVehicleControllerFv, state4Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state5Enter__25cSurfaceVehicleControllerFv, state5Update__25cSurfaceVehicleControllerFv, 0, state5Decide__25cSurfaceVehicleControllerFv, state5Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state6Enter__25cSurfaceVehicleControllerFv, state6Update__25cSurfaceVehicleControllerFv, 0, state6Decide__25cSurfaceVehicleControllerFv, state6Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state7Enter__25cSurfaceVehicleControllerFv, state0Update__25cSurfaceVehicleControllerFv, 0, state7Decide__25cSurfaceVehicleControllerFv, state7Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state8Enter__25cSurfaceVehicleControllerFv, state8Update__25cSurfaceVehicleControllerFv, 0, state8Decide__25cSurfaceVehicleControllerFv, state8Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state9Enter__25cSurfaceVehicleControllerFv, state9Update__25cSurfaceVehicleControllerFv, 0, state9Decide__25cSurfaceVehicleControllerFv, state9Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state10Enter__25cSurfaceVehicleControllerFv, state10Update__25cSurfaceVehicleControllerFv, 0, state10Decide__25cSurfaceVehicleControllerFv, state10Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state11Enter__25cSurfaceVehicleControllerFv, state11Update__25cSurfaceVehicleControllerFv, 0, state11Decide__25cSurfaceVehicleControllerFv, state11Exit__25cSurfaceVehicleControllerFv),
    sStateEntry(state12Enter__25cSurfaceVehicleControllerFv, state12Update__25cSurfaceVehicleControllerFv, 0, state12Decide__25cSurfaceVehicleControllerFv, state12Exit__25cSurfaceVehicleControllerFv)
};

static f32 sCurvature[10];                  // the bends ahead, angle over length (steerBendSpeedLimit)
static f32 sBendDistance[10];               // how far each bend is

// the speed the bends of the route ahead allow: each bend within the stopping distance limits the speed by its
// curvature (and the speed the unit can still brake to before it)
extern "C" f32 steerBendSpeedLimit(cSurfaceVehicleController* controller) {
    u32 points;
    cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
    f32 speed = controller->mpUnit->mSpeed;
    u32 count = 0;
    const sVector4* from;
    const sVector4* corner = 0;
    const sVector4* next = 0;
    sControlOrder* order;
    u32 i;
    f32 maxSpeed = params->attackSpeed;
    f32 stopping;
    f32 travelled = 0.0f;
    stopping = speed * speed / (2.0f * params->brakingAccln);
    order = moveGetCurrentOrder(controller);
    if (order && followsRoute(order)) {
        points = order->mPath.mCount <= 10 ? order->mPath.mCount : 10;
        sVector4 ahead[3];
        for (i = 0; i < points; i++) {
            if (i == 0) {
                corner = &controller->mSteerTarget;
                from = &controller->mpUnit->mPosition;
            } else {
                from = corner;
                corner = next;
            }
            u16 index = i + controller->mLegIndex + 1;
            if (index < order->mPath.mCount) {
                orderGetPathPosition(order, &ahead[i % 3], index, 0, 0);
                next = &ahead[i % 3];
            } else {
                next = &controller->mGoal.mCurrentTarget;
            }
            sVector4 in = psSub3Pairs(*corner, *from);
            in.y = 0.0f;
            sVector4 out = psSub3Pairs(*next, *corner);
            out.y = 0.0f;
            f32 inLength = fastSqrtAssigned(psLengthSq3(&in));
            f32 outLength = vecLength(&out);
            f32 remaining = stopping - travelled;
            travelled += inLength;
            if (inLength < remaining) {
                if ((inLength >= 1.5f && outLength >= 0.1f) || (i == 0 && inLength >= 0.1f && outLength >= 0.1f)) {
                    scaleInto(&in, in, 1.0f / inLength);
                    psScaleVec4(&out, &out, 1.0f / outLength);
                    f32 bend = angleOf(clampUnit(psDot3(&in, &out)));
                    if (i == 0) {
                        psCopyVec4(&in, &controller->mpUnit->mForward);
                        bend += (f32)acos(clampUnit(psDot3BzEarly(&in, &out)));
                    }
                    f32 curvature = bend / inLength;
                    sCurvature[count] = curvature;
                    sBendDistance[count] = travelled;
                    count++;
                    curvature = minf(sCurvature[count - 1], 0.157f);
                    sCurvature[count - 1] = maxf(curvature, 0.019f);
                }
            }
            if (travelled > stopping) {
                break;
            }
        }
    }
    f32 result = maxSpeed;
    for (u32 j = 0; j < count; j++) {
        f32 bendSpeed = mathRemapRange(0, sCurvature[j], 0.157f, 0.019f, 3.5f, maxSpeed);
        if (j == 0) {
            if (bendSpeed < result) {
                result = minf(result, mathSolveQuadraticScaled(controller, speed, sBendDistance[j], bendSpeed, params->brakingAccln));
            }
        } else {
            result = bendSpeed;
        }
    }
    return result;
}

// the decay as -rate / 2
extern "C" f32 mathSolveQuadraticScaled(cSurfaceVehicleController*, f32 speed, f32 height, f32 base, f32 rate) {
    f32 result = 5000.0f;
    if (speed > base) {
        f32 a = -rate / 2.0f;
        f32 negHeight = -height;
        f32 discriminant = speed * speed - 4.0f * a * negHeight;
        if (discriminant >= 0.0f) {
            f32 first, negSpeed, root;
            root = psSqrtNewton(discriminant);
            negSpeed = -speed;
            first = (negSpeed + root) / (2.0f * a);
            f32 second = (negSpeed - root) / (2.0f * a);
            f32 nearest = minf(first, second);
            result = nearest * rate + base;
        } else {
            f32 time = height / speed;
            result = time * rate + base;
        }
    }
    return maxf(result, 0.0f);
}

// x held at limit or below by a select on x - limit (the limit is the first argument)
static inline f32 capAt(f32 limit, f32 x) { f32 d = x - limit; return d >= 0.0f ? limit : x; }
extern "C" void steerKeepBelowLimit(cSurfaceVehicleController* controller) {
    controller->mWantedSpeed = capAt(controller->mBendSpeedLimit, controller->mWantedSpeed);
}

// 0 once the unit could no longer stop before mGoal.mCurrentTarget at this speed, else FLT_MAX
extern "C" f32 steerStopsBeforeGoal(cSurfaceVehicleController* controller, f32 speed) {
    cSurfaceVehiclePhysicsBase* params = controller->mpUnit->getPhysicsController()->getParams();
    f32 speedSq = speed * speed;
    f32 stopping = speedSq / (2.0f * params->brakingAccln);
    sVector4 toGoal = psSub3Pairs(controller->mGoal.mCurrentTarget, controller->mpUnit->mPosition);
    f32 distance = vecLength(&toGoal);
    return (stopping - distance >= 0.0f) ? 0.0f : 3.402823466e+38f;
}

extern "C" void steerClearTerrainFlags(cSurfaceVehicleController* controller) {
    moveWatchClearFlags(&controller->mMoveWatch, 0x700);
}

extern "C" void steerSetTerrainFlagsAt(cSurfaceVehicleController* controller, f32 x, f32 z) {
    u32 flags = moveProbeTerrainFlags(controller, x, z, 0.819f, 0);
    moveWatchSetFlags(&controller->mMoveWatch, flags);
}

extern "C" void steerDebugDrawLeg(cSurfaceVehicleController*) {
}

// the terrain flags behind a unit that backs up: probed at its reach behind it, and 5 further when the first probe
// finds a 0x100 flag
extern "C" void steerProbeTerrainBehind(cSurfaceVehicleController* controller) {
    cMovingUnit* unit = controller->mpUnit;
    steerClearTerrainFlags(controller);
    if (psDot3(&unit->mForward, &unit->mVelocity) < 0.0f) {
        cAnimatedModel* model = unit->getModel();
        f32 speed = speedOf(unit);
        f32 reach = 3.0f + speed + model->mBoundingRadius;
        sVector4 behind = psSub3(unit->mPosition, psScale4XyFirst(unit->mForward, reach));
        steerSetTerrainFlagsAt(controller, behind.x, behind.z);
        u32 flags = moveWatchGetFlags(&controller->mMoveWatch);
        if (flags & 0x100) {
            subtractFrom(&behind, &psScale4(unit->mForward, 5.0f));
            steerSetTerrainFlagsAt(controller, behind.x, behind.z);
            moveWatchSetFlags(&controller->mMoveWatch, flags);
        }
    }
}

static char sStateName[8] = "";             // shown by the debug print

// one frame of the controller: the ground under the unit once it moved, the order's leg, then the state's update,
// decide and exit functions and the turn
void cSurfaceVehicleController::updateSteering() {
    mpUnit->getPhysicsController()->getParams();
    if (!mGoal.mMode || mGoal.mMode == 1) {
        mEnteredState = 0;
        return;
    }
    if (mpUnit->getSeats()->hasDriver()) {               // the driver's seat is held
        sVector4 position = mpUnit->mPosition;
        if (lengthSqXZ(psSub3Pairs(position, mMoveWatch.mProbedPosition)) > 0.0625f) {
            int maxWaterDepth = getMaxWaterDepth();
            int minWaterDepth = getMinWaterDepth();
            int maxGradient = getMaxGradient();
            cPathWorldQuery query(position, mpUnit->getModel()->mpResource->mSize, maxGradient, minWaterDepth, maxWaterDepth);
            cPathWorld* world = gGame.mpPathWorld;
            if (!pathWorldTestTileFlag4(world, &position) || unitIgnoresBounds(mpUnit)) {
                query.mbIgnoreBounds = 1;
            }
            query.mbIgnoreNogo = mpUnit->getInfo()->mIgnoreNogo != 0;
            mGroundProbeResult = pathWorldProbeGround(world, &mMoveWatch.mGroundLayer, &mMoveWatch.mWaterLayer, &mMoveWatch.mGroundTile, &mMoveWatch.mpGroundEdge, &query,
                                           &position, moveIsObjectPickable(this));
            psCopyVec4(&mMoveWatch.mProbedPosition, &position);
        }
        if (mGoal.mMode == 2) {
            sTileRef ground = mMoveWatch.mGroundTile;
            if (orderFollowerUpdatePosition(&mOrderFollower, mLegIndex, &mpUnit->mPosition, &mGoal.mCurrentTarget, &ground, mMoveWatch.mpGroundEdge) == 1) {
                resetPathProgress();
                cMovingUnit* unit = mpUnit;
                f32 radius = unit->mpModel->mBoundingRadius;
                mLegIndex = orderFindFirstAdvancingLeg(moveGetCurrentOrder(this), mLegIndex, &unit->mPosition, radius * radius);
            }
        }
        steerEnterNewState(this);
        sU8ColorAligned colour;
        *reinterpret_cast<u32*>(&colour) = *reinterpret_cast<const u32*>(gProbeColour);   // one word
        debugPrintStripped(10, mpUnit->mPosition, colour, 0.0f, "%s", sStateName);
        psCopyVec4HiFirst(&steerOf(this)->mToGoal, &mpUnit->mForward);
        int probe = 0;
        if (!moveIsObjectPickable(this)) {
            probe = steerProbe(this, steerOf(this), 0, 0, 1.0f);
        }
        mbPathClear = probe < 2;
        if (sStates[mEnteredState].mUpdate) {
            sStates[mEnteredState].mUpdate(this);
        }
        if (sStates[mEnteredState].mLateUpdate) {
            sStates[mEnteredState].mLateUpdate(this);
        }
        if (sStates[mEnteredState].mDecide) {
            sStates[mEnteredState].mDecide(this);
        }
        if (sStates[mEnteredState].mExit) {
            sStates[mEnteredState].mExit(this);
        }
        steerTurnTowardsHeading(this);
    } else {
        mDriveSpeed = 0.0f;
        mDriveDirX = 0.0f;
        mDriveDirZ = 0.0f;
        mHeadingOffset = 0.0f;
    }
    moveWatchUpdate(&mMoveWatch, this);
    steerDebugDrawState(this);
}

extern "C" void debugPrintStripped(int, sVector4, sU8ColorAligned, f32, const char*, ...) {
}

extern "C" void steerEnterNewState(cSurfaceVehicleController* controller) {
    if (controller->mEnteredState != controller->mStateId) {
        cSurfaceVehicleController::sStates[controller->mStateId].mEnter(controller);
        controller->mEnteredState = controller->mStateId;
    }
}

f32 cSurfaceVehicleController::stepTurnRate(f32 heading) {
    cSurfaceVehiclePhysicsBase* params = mpUnit->getPhysicsController()->getParams();
    f32 dt = gFrameTime;
    return turnRateStep(heading, mTurnRate, 2.0f * params->turnAccln * dt, params->maxTurnRate, 0);
}

f32 cSurfaceVehicleController::getPushLengthSq() {
    return psLengthSq3(&steerOf(this)->mPush);
}

// The speed change kept within one frame's drive and braking.
static inline f32 limitSpeedChange(f32 change, const cSurfaceVehiclePhysicsBase* params) {
    f32 frame = gFrameTime;
    f32 up = params->driveAccln * frame;
    f32 down = -params->brakingAccln * frame;
    return clampInPlace(change, down, up);
}

// the unit's next speed towards `speed`: the change kept within one frame's drive and braking (mbBraking set while
// braking), less the frame's drag
extern "C" f32 steerNextSpeed(cSurfaceVehicleController* controller, f32 speed) {
    cMovingUnit* unit = controller->mpUnit;
    if (unit->mUpdateLod < 2) {
        unit->getSurfaceVehicleBase();
        f32 current = unit->mSpeed;
        f32 change = speed - current;
        cSurfaceVehiclePhysicsBase* params = unit->getPhysicsController()->getParams();
        change = limitSpeedChange(change, params);
        controller->mbBraking = change < 0.0f;
        f32 next = current + change;
        f32 damping = gFrameTime;
        f32 drag = minfInline(next * next * (params->velDamping * damping), __fabsf(next));
        if (next > 0.0f) {
            next -= drag;
        } else {
            next += drag;
        }
        return next;
    }
    return speed;
}

extern "C" void steerRaiseQueryHeight(cSurfaceVehicleController* controller, sActionQuery* query) {
    if (controller->mbDrivingOffCarrier) {
        sVector4 direction;
        f32 height = reinterpret_cast<cActionStack*>(unitGetActions(reinterpret_cast<cPhysicsObject*>(controller->mpUnit)))->mpCurrent->getRequestedHeight(query, &direction);
        if (query->mHeight < height) {
            query->mHeight = height;
            psCopyVec4(&query->mDirection, &direction);
        }
    }
}

f32 cOrder::getRequestedHeight(sActionQuery*, sVector4* up) {
    psCopyVec4(up, &gAxisY);
    return 0.0f;
}

// the controller's ground probe (its members are a cGroundProbe: mStart, the normal in mAim, the hit)
// |v| as the inline's own local
static inline f64 sizeOf(f32 v) { f64 size = fabs(v); return size; }
static inline cGroundProbe* groundProbeOf(cSurfaceVehicleController* controller) {
    return &controller->mProbe;
}

// out = a + (b - a) * t over xyz, w a's
static inline void lerpTo(sVector4& out, const sVector4& a, const sVector4& b, f32 t) {
    out.x = lerpf(a.x, b.x, t);
    out.y = lerpf(a.y, b.y, t);
    out.z = lerpf(a.z, b.z, t);
    out.w = a.w;
}

// v seen from the frame of a matrix: the inverse's translation row is built too (unused), then v turned by the transposed
// rows
static inline void toFrameOf(sVector4* out, const sVector4& v, const sMatrix& frame) {
    sVector4 inverse[4];
    invertRigid(inverse, frame.mRow);
    turnDirection(out, &v, inverse);
}

// the controller's ground probe each frame (units seen at a half or a third of the rate skip the other frames):
// every two seconds, while the world has the ground under the unit, or while it is airborne (mFlags5F4 0x10), the probe is
// traced; a unit of the full rate with its wheel span (mpAttachPoints, flag 1) probes under its front and back wheels and takes the
// heights' weighted mean and the normals' mean (turn rate pi/2 a second), else under its position (turn rate 1.0367);
// then the airborne flag follows the probe's height, the water contact runs while the unit is down and tiltToGround until it is level
void cSurfaceVehicleController::updateGroundContact() {
    cMovingUnit* unit = mpUnit;
    int trace = 0;
    if ((unit->mFlags & 0x40000) || --mProbeCountdown <= 0) {
        unit->mFlags5F4 &= ~0x20;
        f32 frameRate = gFrameRate;
        mProbeCountdown = 2.0f * frameRate;
        trace = 1;
    }
    switch (unit->mUpdateLod) {
    case 1:
        if (!(gGameFrame & 1)) {
            return;
        }
        break;
    case 2:
        if (gGameFrame % 3 == 0) {
            return;
        }
        break;
    }
    if (mProbe.mHit.mFlags & 0x10) {
        sVector2 ground(unit->mPosition.x, unit->mPosition.z);
        if (worldIsCellLoadedAt(gWorldInstance, &ground)) {
            trace = 1;
        }
    }
    unit->getPhysicsController()->getParams();
    if (trace || (unit->mFlags5F4 & 0x10)) {
        sVehicleAttachPoints* wheels = unit->mpAttachPoints;
        if (wheels && (wheels->mFlags684 & 1) && unit->mUpdateLod == 0 && (unit->mDrawFlags & 1)) {
            sVector4 start = psAdd3(unit->mPosition, psScale4PairsZwOwn(unit->mForward, wheels->mFrontWheelZ));
            psCopyVec4(&groundProbeOf(this)->mStart, &start);
            groundProbeOf(this)->mStart.y += 1.0f;
            groundProbeOf(this)->mStart.y = maxf(groundProbeOf(this)->mStart.y, 0.0f);
            groundProbeOf(this)->trace(unit);
            steerRaiseQueryHeight(this, reinterpret_cast<sActionQuery*>(groundProbeOf(this)));
            if (groundProbeOf(this)->mStart.y >= 0.0f) {
                groundProbeOf(this)->mStart.y += unit->mpAttachPoints->mFrontProbeOffsetY;
                cGroundProbe back;
                psCopyVec4Pairs(back.mStart, &psAdd3(unit->mPosition, psScale4(unit->mForward, unit->mpAttachPoints->mRearWheelZ)));
                back.mStart.y += 1.0f;
                back.mStart.y = maxf(back.mStart.y, 0.0f);
                back.trace(unit);
                steerRaiseQueryHeight(this, reinterpret_cast<sActionQuery*>(&back));
                back.mStart.y += unit->mpAttachPoints->mRearProbeOffsetY;
                lerpTo(groundProbeOf(this)->mAim, groundProbeOf(this)->mAim, back.mAim, 0.5f);
                normalizeXyz(groundProbeOf(this)->mAim);
                f32 backY;                  // declared first, set after the wheel spans
                f32 probeY = groundProbeOf(this)->mStart.y;
                f32 rear = absf(unit->mpAttachPoints->mRearWheelZ);
                f32 front = absf(unit->mpAttachPoints->mFrontWheelZ);
                backY = back.mStart.y;
                groundProbeOf(this)->mStart.y = rear / (rear + front) * (probeY - backY) + backY;
            } else {
                unit->mFlags5F4 |= 0x10;
            }
            f32 dt = gFrameTime;
            mMaxPitchStep = 1.5707964f * dt;
        } else {
            psCopyVec4(&groundProbeOf(this)->mStart, &unit->mPosition);
            groundProbeOf(this)->mStart.y = maxf(groundProbeOf(this)->mStart.y, 0.0f);
            groundProbeOf(this)->trace(unit);
            if (groundProbeOf(this)->mStart.y >= 0.0f) {
                if (unit->mpAttachPoints) {
                    groundProbeOf(this)->mStart.y = (unit->mpAttachPoints->mFrontProbeOffsetY + unit->mpAttachPoints->mRearProbeOffsetY) / 2.0f + groundProbeOf(this)->mStart.y;
                }
                unit->mFlags5F4 |= 0x10;
                steerRaiseQueryHeight(this, reinterpret_cast<sActionQuery*>(groundProbeOf(this)));
                f32 dt = gFrameTime;
                mMaxPitchStep = 1.0367256f * dt;
            }
        }
    }
    if (groundProbeOf(this)->mStart.y >= 0.0f) {
        if (flagsOf(unit) & 0x10) {
            unit->mFlags5F4 &= ~0x30;
        }
    } else {
        unit->mFlags5F4 |= 0x10;
    }
    if (!(unit->mFlags5F4 & 0x10) && unit->mPosition.y >= 0.0f) {
        updateWaterContact();
    }
    if (!(unit->mFlags5F4 & 0x20)) {
        tiltToGround();
    }
}

// tilts the unit towards the ground under it each frame: the ground normal in the unit's frame gives the pitch
// and the roll still to turn; a unit seen at full rate turns at most its maxAngleWithGround at once (the rest as a step of
// 3pi/2 per second scaled by the share of that angle, twice as fast with mFlags5F4 0x100, which also caps it at the turn
// rate); the unit is level (0x20) once both are below 0.035. Off the ground, or kept upright, it stands upright unless its
// kind (life state) is 2, 3 or 4; then it is set on the probe's height
void cSurfaceVehicleController::tiltToGround() {
    cMovingUnit* unit = mpUnit;
    if (groundProbeOf(this)->mStart.y >= 0.0f && !(unit->mUnitFlags & 8)) {
        f32 turn[2];
        turn[0] = 0.0f;
        turn[1] = 0.0f;
        cSurfaceVehiclePhysicsBase* params = unit->getPhysicsController()->getParams();
        f32 rate = 1.0f;
        if (unit->mFlags5F4 & 0x100) {
            rate = 2.0f;
        }
        sVector4 normal;
        toFrameOf(&normal, groundProbeOf(this)->mAim, *reinterpret_cast<const sMatrix*>(&unit->mRight));
        f32 target[2];
        target[0] = atan2f(normal.z, normal.y);
        target[1] = 0.0f;
        if (unit->mUpdateLod == 0 && (unit->mDrawFlags & 1) && !(unit->mUnitFlags & 0x80)) {
            if (!(unit->mFlags5F4 & 0x100) && sizeOf(target[0]) > params->maxAngleWithGround) {
                if (target[0] < 0.0f) {
                    turn[0] = target[0] + params->maxAngleWithGround;
                    target[0] = -params->maxAngleWithGround;
                } else {
                    turn[0] = target[0] - params->maxAngleWithGround;
                    target[0] = params->maxAngleWithGround;
                }
            }
            f32 dt = gFrameTime;
            f32 step = rate * (target[0] / params->maxAngleWithGround * (kThreeHalfPi * dt));
            if (unit->mFlags5F4 & 0x100) {
                if (target[0] > 0.0f) {
                    f32 cap = minfRef(target[0], mMaxPitchStep * rate);
                    step = minf(step, cap);
                } else {
                    f32 cap = maxfRefRev(target[0], -mMaxPitchStep * rate);
                    step = maxf(step, cap);
                }
            }
            turn[0] += step;
        } else {
            turn[0] = target[0];
        }
        if (turn[0]) {
            psTurnRowsPairsHigh(&unit->mUp, turn[0]);
        }
        if (unit->mUnitFlags & 0x10) {
            unitStandUpright(this, unit);
            target[1] = 0.0f;
        } else {
            target[1] = atan2f(normal.x, normal.y);
            if (unit->mUpdateLod == 0 && (unit->mDrawFlags & 1) && !(unit->mUnitFlags & 0x80)) {
                if (!(unit->mFlags5F4 & 0x100) && sizeOf(target[1]) > params->maxAngleWithGround) {
                    if (target[1] < 0.0f) {
                        turn[1] = target[1] + params->maxAngleWithGround;
                        target[1] = -params->maxAngleWithGround;
                    } else {
                        turn[1] = target[1] - params->maxAngleWithGround;
                        target[1] = params->maxAngleWithGround;
                    }
                }
                f32 frame = gFrameTime;
                f32 step = rate * (target[1] / params->maxAngleWithGround * (kThreeHalfPi * frame));
                if (target[1] > 0.0f) {
                    f32 cap = minfRef(target[1], rate * (1.0367256f * frame));
                    clampMaxInPlace(step, cap);
                } else {
                    f32 cap = maxfRefRev(target[1], rate * -(1.0367256f * frame));
                    clampMinInPlace(step, cap);
                }
                turn[1] += step;
            } else {
                turn[1] = target[1];
            }
            f32 roll = turn[1];
            if (roll) {
                psTurnRowsPairsHighZ(&unit->mRight, -roll);
            }
        }
        if (target[0] < kTiltLevelThreshold && target[1] < kTiltLevelThreshold) {
            unit->mFlags5F4 |= 0x20;
        }
    } else if (mpUnit->getLifeState() != 3 && mpUnit->getLifeState() != 4 && mpUnit->getLifeState() != 2) {
        unitStandUpright(this, unit);
    }
    unit->mPosition.y = groundProbeOf(this)->mStart.y + unit->getSurfaceVehicleBase()->mYOffset;
    unit->mFlags |= 0x60000;
}

// how far the ground lies above a point given in the unit's frame (0 when it is below): a probe from the point
// down to the ground, the unit itself skipped
extern "C" f32 steerGroundAboveOffset(cSurfaceVehicleController* controller, sVector4* offset) {
    cGroundProbe probe;
    sVector4 point;
    psXformPoint(&point, offset, &controller->mpUnit->mRight);
    psCopyVec4Pairs(probe.mStart, &point);
    probe.trace(controller->mpUnit);
    f32 depth = probe.mStart.y - point.y;
    return depth > 0.0f ? depth : 0.0f;
}

// lifts the unit out of the ground: nine points of its model box's bottom (the corners, the edges' middles and
// the centre) are probed and the unit rises by the deepest
extern "C" void steerLiftOutOfGround(void* object) {
    f32 maxX;
    cSurfaceVehicleController* controller = static_cast<cSurfaceVehicleController*>(object);
    cNodeHierarchy* shape = controller->mpUnit->mpModel->mpResource;
    f32 minX = shape->mMin.x;
    maxX = shape->mMax.x;
    f32 minZ = shape->mMin.z;
    f32 bottom = shape->mMin.y;
    f32 midX = (maxX - minX) / 2.0f + minX;
    f32 midZ = (shape->mMax.z - minZ) / 2.0f + minZ;
    f32 maxZ = shape->mMax.z;
    sVector4 points[9];
    points[8].x = minX;
    points[8].y = bottom;
    points[8].z = minZ;
    points[7].x = midX;
    points[7].y = bottom;
    points[7].z = minZ;
    points[6].x = maxX;
    points[6].y = bottom;
    points[6].z = minZ;
    points[5].x = minX;
    points[5].y = bottom;
    points[5].z = midZ;
    points[4].x = midX;
    points[4].y = bottom;
    points[4].z = midZ;
    points[3].x = maxX;
    points[3].y = bottom;
    points[3].z = midZ;
    points[2].x = minX;
    points[2].y = bottom;
    points[2].z = maxZ;
    points[1].x = midX;
    points[1].y = bottom;
    points[1].z = maxZ;
    points[0].x = maxX;
    points[0].y = bottom;
    points[0].z = maxZ;
    f32 depth0 = steerGroundAboveOffset(controller, &points[0]);
    f32 depth1 = steerGroundAboveOffset(controller, &points[1]);
    f32 depth2 = steerGroundAboveOffset(controller, &points[2]);
    f32 depth3 = steerGroundAboveOffset(controller, &points[3]);
    f32 depth4 = steerGroundAboveOffset(controller, &points[4]);
    f32 depth5 = steerGroundAboveOffset(controller, &points[5]);
    f32 depth6 = steerGroundAboveOffset(controller, &points[6]);
    f32 depth7 = steerGroundAboveOffset(controller, &points[7]);
    f32 lift = steerGroundAboveOffset(controller, &points[8]);
    lift = maxf(lift, depth7);
    lift = maxf(lift, depth6);
    lift = maxf(lift, depth5);
    lift = maxf(lift, depth4);
    lift = maxf(lift, depth3);
    lift = maxf(lift, depth2);
    lift = maxf(lift, depth1);
    lift = maxf(lift, depth0);
    controller->mpUnit->mPosition.y += lift;
}

// atan2 of two floats, the result still a double
static inline f64 arcTangent2(f32 opposite, f32 adjacent) { return atan2(opposite, adjacent); }

// keeps the unit on the ground: every two seconds (or every frame while it is drawn and works every frame), when
// the world has the ground under it, or while it is still airborne (mFlags5F4 0x10) the controller's probe is traced from the
// unit, and the water height taken when asked (0x4: the water lifts the contact, 0x8); then, once (0x20), the unit is tilted
// to the ground's normal (pitch, then roll unless its flags keep it) or stood upright, and set on the contact height
extern "C" void steerFollowGround(cSurfaceVehicleController* controller) {
    cMovingUnit* unit;
    int watered = 0;
    int trace = 0;
    sWaterHit water;
    water.mPosition.y = -1.0f;
    unit = controller->mpUnit;
    if (((unit->mDrawFlags & 1) && unit->mUpdateLod < 2) || --controller->mProbeCountdown <= 0) {
        unit->mFlags5F4 &= ~0x20;
        f32 frameRate = gFrameRate;
        controller->mProbeCountdown = 2.0f * frameRate;
        trace = 1;
    }
    if (controller->mProbe.mHit.mFlags & 0x10) {
        sVector2 ground(unit->mPosition.x, unit->mPosition.z);
        if (worldIsCellLoadedAt(gWorldInstance, &ground)) {
            trace = 1;
        }
    }
    if (trace || (unit->mFlags5F4 & 0x10)) {
        cGroundProbe* probe = groundProbeOf(controller);
        psCopyVec4(&probe->mStart, &unit->mPosition);
        probe->trace(unit);
        if (unit->mFlags5F4 & 4) {
            psCopyVec4Pairs(water.mPosition, &unit->mPosition);
            getGroundHeight(&water);
            watered = 1;
        }
    }
    if (watered) {
        unit->mFlags5F4 &= ~8;
        if (water.mPosition.y > -1.0f) {
            f32 clearance = unit->getDraft();
            f32 probeY = groundProbeOf(controller)->mStart.y;
            if (water.mPosition.y > probeY + clearance) {
                groundProbeOf(controller)->mStart.y = maxf(water.mPosition.y - clearance, 0.0f);
                psCopyVec4(&groundProbeOf(controller)->mAim, &water.mNormal);
                unit->mFlags5F4 |= 8;
            }
        }
    }
    if (groundProbeOf(controller)->mStart.y >= 0.0f) {
        if (flagsOf(unit) & 0x10) {
            unit->mFlags5F4 &= ~0x30;
        }
    } else {
        unit->mFlags5F4 |= 0x10;
    }
    if (!(unit->mFlags5F4 & 0x20)) {
        if (groundProbeOf(controller)->mStart.y >= 0.0f && !(unit->mUnitFlags & 8)) {
            sVector4 normal;
            toFrameOf(&normal, groundProbeOf(controller)->mAim, *reinterpret_cast<const sMatrix*>(&unit->mRight));
            psTurnRowsPairsHigh(&unit->mUp, arcTangent2(normal.z, normal.y));
            if (!(unit->mUnitFlags & 0x10)) {
                f32 roll = atan2f(normal.x, normal.y);
                psTurnRowsPairsHighZ(&unit->mRight, -roll);
            }
        } else {
            unitStandUpright(controller, unit);
        }
        unit->mFlags5F4 |= 0x20;
        unit->mPosition.y = groundProbeOf(controller)->mStart.y + unit->getSurfaceVehicleBase()->mYOffset;
        unit->mFlags |= 0x60000;
    }
}

// drives directly at a speed and heading (the values steerTurnTowardsHeading otherwise computes)
extern "C" void steerSetDrive(cSurfaceVehicleController* controller, int flag, int keepOffset, f32 speed, f32 heading, f32 offset) {
    moveGoalSetMode1(&controller->mGoal.mMode);
    controller->mDriveSpeed = speed;
    controller->mbAddHeadingOffset = flag;
    if (!keepOffset) {
        controller->mHeadingOffset = offset;
    }
    mathSinCos(&controller->mDriveDirX, &controller->mDriveDirZ, heading);
}

// drives at a speed with no direction
extern "C" void steerSetDriveSpeed(cSurfaceVehicleController* controller, f32 speed) {
    moveGoalSetMode1(&controller->mGoal.mMode);
    controller->mDriveSpeed = speed;
    controller->mDriveDirX = 0.0f;
    controller->mDriveDirZ = 0.0f;
    controller->mHeadingOffset = 0.0f;
}

void cSurfaceVehicleController::stopMotion() {
    steerSetDriveSpeed(this, 0.0f);
}

extern "C" void steerSetTurretAim(cSurfaceVehicleController* controller, int flag, f32 turret, f32 barrel) {
    controller->mbTurretAimGiven = flag;
    controller->mTurretTarget = turret;
    controller->mBarrelTarget = barrel;
}

extern "C" void steerRequestTurretAim(cSurfaceVehicleController* controller, f32 turret, f32 barrel) {
    controller->mTurretTarget = turret;
    controller->mbTurretAimPending = 1;
    controller->mBarrelTarget = barrel;
}

// the point of the current move order's path the unit heads for (out, at the unit's height): the order is done
// (moveEndCurrentOrder) when its path is of type 3, or near the last points once the unit is within 1 + its model's radius
int cSurfaceVehicleController::getNextPathPosition(sVector4* position) {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order) {
        bool finished = order->mKind == 2 && order->mPath.mType == 3;
        if (finished) {
            moveEndCurrentOrder(this, 1);
            return 0;
        }
        if (order->mKind != 2) {
            return 0;
        }
        if (mLegIndex > order->mPath.mCount - 1) {
            mLegIndex = order->mPath.mCount - 1;
        }
        sVector4 point;
        orderGetPathPosition(order, &point, mLegIndex, 0, 0);
        position->x = point.x;
        position->y = mpUnit->mPosition.y;
        position->z = point.z;
        position->w = 1.0f;
        if (mNextLegIndex > mLegIndex) {
            mLegIndex = mNextLegIndex;
        }
        if (mLegIndex >= order->mPath.mCount - 2) {
            f32 dx = mpUnit->mPosition.x - point.x;
            f32 dz = mpUnit->mPosition.z - point.z;
            cAnimatedModel* model = mpUnit->getModel();
            if (dx * dx + dz * dz < 1.0f + model->mBoundingRadius) {
                moveEndCurrentOrder(this, 1);
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

void cSurfaceVehicleController::setUnitPlacement(const sMatrix* placement) {
    cMovementController::setUnitPlacement(placement);
    mpUnit->getBody()->setPlacement(placement);
    cSurfaceVehiclePhysics* physics = mpUnit->getPhysicsController();
    if (physics->mFlag1C) {
        physics->mpHandle->setPoseFromMatrix((const cMatrix4x4*)placement, 0.0f, 0.0f);
    }
}

void cSurfaceVehicleController::resetPathProgress() {
    mNextLegIndex = 0;
    cMovementController::resetPathProgress();
}

// the engine's speed control: the speed along the body's forward axis against the speed asked for (mCommandedSpeed),
// both over the vehicle's attackSpeed; the error, its integral and its change per second (mSpeedError / mSpeedErrorIntegral / mSpeedErrorRate)
// give the throttle (mThrottle) with the vehicle's controlEngine gains, kept within [mThrottleMin, mThrottleMax]
static inline f32 dotOf(const void* a, const void* b) { return psDot3BFirst(a, b); }

extern "C" f32 steerUpdateSpeedControl(cSurfaceVehicleController* controller) {
    f32 currentSpeed;
    cSurfaceVehiclePhysicsBase* params;
    const sVector4* velocity;
    cSurfaceVehiclePhysics* physics = controller->mpUnit->getPhysicsController();
    params = physics->getParams();
    velocity = physHandleGetVelocity(physics->mpHandle);
    sPose pose;
    physGetBodyAPoseOrIdentity(physics->mpHandle, &pose);
    physGetTrackerVelocity(reinterpret_cast<cPhysHandle*>(physics->mpHandle));
    sVector4 direction = *velocity;
    normalizeXyz(direction);
    f32 speed = dotOf(velocity, &pose.mRow[2]);
    f32 scale = params->controlEngineScale;
    controller->mEngineScale = scale;
    f32 damping = params->controlEngineDamping;
    controller->mEngineDamping = damping;
    controller->mEngineError = params->controlEngineError;
    f32 attackSpeed = params->attackSpeed;
    currentSpeed = controller->mCommandedSpeed;
    controller->mCommandedSpeedRatio = currentSpeed / attackSpeed;
    controller->mActualSpeedRatio = speed / attackSpeed;
    f32 dt = gameGetFrameTime();
    f32 error = controller->mActualSpeedRatio - controller->mCommandedSpeedRatio;
    controller->mThrottle = -(error * controller->mEngineScale) - controller->mSpeedErrorRate * controller->mEngineDamping - controller->mSpeedErrorIntegral * controller->mEngineError;
    controller->mSpeedErrorIntegral = error * dt + controller->mSpeedErrorIntegral;
    controller->mSpeedErrorRate = (error - controller->mSpeedError) / dt;
    controller->mSpeedError = error;
    if (controller->mThrottle > controller->mThrottleMax) {
        controller->mThrottle = controller->mThrottleMax;
    } else if (controller->mThrottle < controller->mThrottleMin) {
        controller->mThrottle = controller->mThrottleMin;
    }
    return controller->mThrottle;
}

// 3pi/2 and the tilt's level threshold
const f32 kThreeHalfPi = 4.712389f;
const f32 kTiltLevelThreshold = 0.035f;
