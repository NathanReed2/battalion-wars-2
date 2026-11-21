// The character's movement controller.
#include "game/cContextSensitiveIdle.h"
#include "game/cFollowerList.h"
#include "game/cContextSensitiveIdleList.h"
#include "game/ReflectObject.h"
#include "game/cAnimationResource.h"
#include "game/cNodeHierarchyResource.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cFlagsDescriptor.h"
#include "game/sControlOrder.h"
#include "game/vec_ops.h"
#include "game/turn_rate.h"
#include "game/cMovingUnit.h"
#include "game/cGroundVehicleController.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/cGroundVehicle.h"
#include "game/cAnimatedModel.h"
#include "game/cSceneRenderer.h"
#include "game/sFlat.h"
static inline const sFlat& flatAt(const sVectorXZ& v) {
    return *reinterpret_cast<const sFlat*>(&v);
}
#include "MSL/cmath"                      // std::fabs (float)
#include "game/net/sProbe.h"
#include "game/cWorld.h"
#include "game/net/cGame.h"
#include "game/cWorldFreeListSizeLoader.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cNetObject.h"
#include "game/cTroop.h"
#include "game/cRunOverWarningMessage.h"
#include "game/cDestroyableObject.h"
#include "game/cAirVehicle.h"
#include "game/cSceneryCluster.h"
#include "game/cCamera.h"
#include "game/cCapturePoint.h"
#include "game/sVector2.h"
#include "game/sphere_calls.h"
#include "game/ground_height_calls.h"
#include "game/sHeapArena.h"
#include "game/collision_box_calls.h"
#include "game/net/relation_calls.h"
#include "game/cPickup.h"
#include "game/scalar_ops.h"
#include "game/cCharacterMovementController.h"
#include "game/cMovementController.h"
#include "game/cWorldQuadtree.h"
#include "game/fxMath.h"
#include "game/cNodeHierarchy.h"
#include "game/pathSearchKeys.h"
#include "game/cPathRequestQueue.h"
#include "game/cModelInstance.h"
#include "game/cCutsceneSkip.h"
#include "game/collisionContact.h"
#include "game/cUnit.h"
#include "game/cWeapon.h"
#include "game/net/cObjectInReachMessage.h"

extern "C" {
// the pool slot's constructor cTroopVoiceMessageQueueItem(int) (cUnitCarrier), called on the slot as it is
}

extern "C" {
int moveIsObjectPickable(cCharacterMovementController* controller);
}

// the probe's reach below a grounded unit (0.85, read by the troop movement and animation controllers)
extern const f32 kGroundProbeReach = 0.85f;

f32 movementKeepEightPiScale(f32 value) {
    return value * 25.132742f * 5000.0f;
}

// the unit's heading along a direction (an a - b temporary is passed in place)
inline f32 headingOf(cMovingUnit* unit, const sVector4& direction) {
    return unitSignedAngleTo(unit, &direction);
}

// the vector comes by value
static inline void storeValueAndVector(cCharacterMovementController* controller, sVector4 vector, f32 value) {
    controller->mDesiredTurnRate = value;
    psCopyVec4HiFirst(&controller->mDesiredVelocity, &vector);
}

// ---- cCharacterMovementController's vector code (paired singles through kuju_ps.h) ----

extern f32 gFrameTime;                        // the time of one frame

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, psSqrtNewton(psLengthSq3(&v)));
}

// normalise (here) for avoidUnit and steerToHeading: sqrt
static inline void normaliseNewton(sVector4& v) {
    divideByLength(v, psSqrtNewton(psLengthSq3(&v)));
}

// a row of a matrix as a vector
static inline const sVector4& rowOf(const cMatrix4x4* matrix, int row) {
    return *reinterpret_cast<const sVector4*>(matrix->m[row]);
}

// a model's bounding sphere: the centre, the radius (mBoundingRadius) as w
static inline const sVector4& boundingSphereOf(const cAnimatedModel* model) {
    return *reinterpret_cast<const sVector4*>(model->mWorldEntry);
}

// the unit's sphere in a contact record
static inline sVector4* sphereOf(sContactRecord* contact) {
    return reinterpret_cast<sVector4*>(contact->mCentre);
}

// d.xyz += v.xyz
static inline void addTo(sVector4& d, const sVector4& v) {
    psAddVec3(&d, &d, &v);
}

// addTo through a pointer: d's z pair through an address of its own (touchShape's translation)
static inline void addToPtr(sVector4* d, const sVector4& v) {
    psAddVec3AzPtr(d, d, &v);
}

// the four rows of a shape's matrix as the tests take them
static inline const cMatrix4x4* asMatrix(const sMatrix* matrix) {
    return reinterpret_cast<const cMatrix4x4*>(matrix);
}

extern "C" void unitSetVelocity(cMovingUnit* unit, const sVector4* velocity);

static inline bool isZero3(const sVector4* v) {
    if (v->x == 0.0f && v->y == 0.0f && v->z == 0.0f) {
        return true;
    }
    return false;
}

extern f32 gFrameRate;                                // frames per second (60)

static inline const sVector4& vectorOf(const f32* v) {
    return *reinterpret_cast<const sVector4*>(v);
}

extern "C" int unitIsCommandedByLocalPlayer(cPlayerControllers* players, cNetObject* object);

// the unit belongs to a player here or across the network (the test of cLoadingScreen's kill scoring)
static inline bool isPlayerUnit(cMovingUnit* unit) {
    cNetObject* object = static_cast<cNetObject*>(static_cast<cReflect*>(unit));
    return unitIsCommandedByLocalPlayer(gPlayerControllers, object) || gGame.mpSession->mpPlayerUnits->isPlayerObject(object);
}

// the larger of a and b by the sign of the difference
static inline f32 maxf(f32 a, f32 b) {
    if (a - b >= 0.0f) {
        return a;
    }
    return b;
}

// cross product a x b, w of a: vector4Cross's text expanded
static inline sVector4 crossOf(const sVector4& a, const sVector4& b) {
    sVector4 result;
    result.x = a.y * b.z - a.z * b.y;
    result.y = a.z * b.x - a.x * b.z;
    result.z = a.x * b.y - a.y * b.x;
    result.w = a.w;
    return result;
}

// the time of one frame
static inline f32 frameTime() { return gFrameTime; }

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

inline cTroopVoiceMessageQueueItemList::~cTroopVoiceMessageQueueItemList() {
    if (mpNodes) {
        deleteAll();
    }
}

// ---- steering helpers of the movement controller (cCharacterMovementController) ----

extern "C" {
f32 unitSignedAngleToXZ(cMovingUnit* unit, void* target);
}

// squared length of an xz vector, passed by value
inline f32 lengthSquaredXZ(sVectorXZ v) {
    return v.x * v.x + v.z * v.z;
}
inline f32 lengthSquaredXZ(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

// lengthOf through fastSqrtAssigned
static inline f32 lengthOfAssigned(const sVector4& v) {
    return fastSqrtAssigned(vecLengthSq(&v));
}

extern "C" {
sControlOrder* moveGetCurrentOrder(cMovementController* controller);       // cMovementController: the controller's current order
}

// the stop distance and the goal's reach
static inline f32 stopDistanceOf(const cMovementController* controller) { return controller->mStopDistance; }
static inline f32 goalReachOf(const cMovementController* controller) { return controller->mGoal.mStopRadius; }

extern "C" {
}   // boundsPushSphereOut: declared above

// the unit's model is its collision shape
static inline sCollisionShape* shapeOf(cAnimatedModel* model) {
    return reinterpret_cast<sCollisionShape*>(model);
}

// the vector library's out-of-line operators (cCutsceneSkip and neighbours)
extern "C" {
int segmentFindSphereHit(const sSphere* sphere, const sSegment* segment, f32* t, sVector4* hit);
}

static inline sVector4 differenceOf(const sVector4& a, const sVector4& b) {
    sVector4 result = vec3Sub(a, b);
    return result;
}

static inline sVector4 sumOf(const sVector4& a, const sVector4& b) {
    sVector4 result = vec3Add(a, b);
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

extern f32 gBodyHeightTolerance;        // tunable

// how a unit's contact with the model of the controller's unit weighs, per kind of the other unit (0 other, 1 character, 2 vehicle)
struct sContactWeights {
  f32 mNear;               // times the nearness, 1 at the model and 0 at mRange * the controller's mAvoidMargin
  f32 mRange;
  f32 mFar;                // times the pull, which falls with the distance
  f32 mSide;               // passed on to steerAround when > 0
};

extern "C" {
int unitGetOrderRelation(cMovingUnit* unit, cMovingUnit* other);
}

// a value read again through a reference
template <class T> static inline T valueOf(const T& value) { return value; }

extern "C" int unitGetPointPosition(cMovingUnit* unit, int index, sVector4* point);   // point 0-9 of the unit; 0 if none
extern f32 gMaxTurnToVelocity;
extern f32 gMaxTurnToDock;

// v limited to [lo, hi], the clamp itself the library's by steps
static inline f32 clamp(const f32& v, const f32& lo, const f32& hi) {
    return clampInPlaceBySteps(v, lo, hi);
}

// whether the unit has a navigation controller (getNavigationController)
static inline bool hasSensor(cMovingUnit* unit) {
    return unit->getNavigationController() != 0;
}

// sVector4(x, y, z, w) through the out-of-line constructor, which returns the object it built; the shared sVector4
// header's constructor is inline, so the call is made by hand on the temporary
static inline sVector4* temporaryAddress(const sVector4& temporary) {
    return const_cast<sVector4*>(&temporary);
}
sContactWeights sContactSteerWeights[3] = {
    {2.0f, 0.5f, 2.0f, 0.5f},
    {2.0f, 1.0f, 2.5f, 0.25f},
    {4.0f, 1.0f, 16.0f, 0.25f},
};

// ---- cCharacterMovementController, the movement controller ----

cCharacterMovementController::cCharacterMovementController(cMovingUnit* unit)
    : cMovementController(unit) {
    mDesiredTurnRate = 0.0f;
    psCopyVec4(&mDesiredVelocity, &gOrigin);
    mbJumping = 0;
    mbJumpAirborne = 0;
    mJumpKind = 0;
    mbJustLanded = 0;
    mbLandedOnDock = 0;
    mbTouchedVehicle = 0;
    mbTouchedStructure = 0;
    mbPlacingOutOfSight = 0;
    mbCanPlaceOutOfSight = 1;
    mTurnRate = 0.0f;
    mMoveVelocity = gOrigin;
    mSpeedLimit = 1000.0f;
    mAvoidancePush.x = 0.0f;
    mAvoidancePush.y = 0.0f;
    mAvoidancePush.z = 0.0f;
    mAvoidancePush.w = 1.0f;
    mGoalPush.x = 0.0f;
    mGoalPush.y = 0.0f;
    mGoalPush.z = 0.0f;
    mGoalPush.w = 1.0f;
    mRouteAhead.x = 0.0f;
    mRouteAhead.y = 0.0f;
    mRouteAhead.z = 0.0f;
    mRouteAhead.w = 1.0f;
    mProbeIndex = 0;
    mbAvoidingUnit = 0;
    mFlatToGoal.x = 0.0f;
    mFlatToGoal.y = 0.0f;
    mFlatToGoal.z = 0.0f;
    mFlatToGoal.w = 1.0f;
    for (int i = 0; i < 8; i++) {
        mProbeBlocked[i] = 0.0f;
    }
    mBlockedTime = 0.0f;
    psCopyVec4(&mAvoidancePush, &gOrigin);
    mSpeedLimit = 1000.0f;
    mbAvoidingUnit = 0;
    mAvoidMargin = 10.0f;
    mbNotArrived = 1;
    mSwimState = 0;
    mbWaterTransition = 0;
    mSwimVelocity.x = 0.0f;
    mSwimVelocity.y = 0.0f;
    mSwimVelocity.z = 0.0f;
    mSwimVelocity.w = 0.0f;
    mbSurfaced = 0;
    mHeadingDirection[0] = 0.0f;
    mHeadingDirection[1] = 0.0f;
    mHeadingDirection[2] = 0.0f;
    mHeadingDirection[3] = 0.0f;
}

cCharacterMovementController::~cCharacterMovementController() {
}

// back to the idle state
void cCharacterMovementController::resetMovement() {
    cMovementController::resetMovement();
    mSwimState = 0;
    mbWaterTransition = 0;
    mbJumping = 0;
    mJumpKind = 0;
    mbJustLanded = 0;
    mbTouchedVehicle = 0;
    mbTouchedStructure = 0;
    mbPlacingOutOfSight = 0;
    mTurnRate = 0.0f;
    psCopyVec4(&mMoveVelocity, &gOrigin);
    mbLandedOnDock = 0;
    mAvoidMargin = 10.0f;
    mbNotArrived = 1;
    psCopyVec4(&mSwimVelocity, &gOrigin);
    mbSurfaced = 0;
}

// asks the world about the ground again once the unit moved (pathWorldProbeGround), then the direction and heading
// of this frame by the state (4 turns towards mGoal.mDestination / mGoal.mFacePosition without moving), the step limited by the type data
void cCharacterMovementController::updateSteering() {
    if (mGoal.mMode == 0) {
        return;
    }
    sVector4 position = mpUnit->mPosition;
    if (lengthSqXZ(psSub3Pairs(position, mMoveWatch.mProbedPosition)) > 0.010000001f) {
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
    if (mGoal.mMode == 1) {
        return;
    }
    if (mGoal.mMode == 4) {
        f32 heading = 0.0f;
        sVector4 flat = psSub3Pairs(mGoal.mDestination, mpUnit->mPosition);
        flat.y = 0.0f;
        if (psLengthSq3(&flat) > 0.0f) {
            heading = stepTurnRate(headingOf(mpUnit, flat));
        }
        sVector4 aim;
        psCopyVec4HiFirst(&mDesiredVelocity, &gOrigin);
        psCopyVec4(&aim, &mGoal.mFacePosition);
        if (mGoal.mbFacePending) {
            heading = stepTurnRate(headingOf(mpUnit, psSub3Pairs(aim, mpUnit->mPosition)));
            mGoal.mbFacePending = 0;
        }
        mDesiredTurnRate = heading;
        return;
    }
    followOrderPath();
    sVector4 direction = gOrigin;
    f32 heading = 0.0f;
    f32 distance = 0.0f;
    if (mGoal.mMode == 2) {
        steerTowardsAimPosition(this, &direction, &heading, &distance);
    } else if (mGoal.mMode == 3) {
        steerTowardsCurrentWaypoint(this, &direction, &heading, &distance);
    } else {
        aimAtTarget(&direction, &heading, &distance);
    }
    mBlockedTime = 0.0f;
    psCopyVec4HiFirst(&mAvoidancePush, &gOrigin);
    mSpeedLimit = 1000.0f;
    mbAvoidingUnit = 0;
    sUnitTypeData* type = mpUnit->getTypeData();
    if (isSwimming()) {
        if (distance > type->mSwimSpeed) {
            psScaleVec4(&direction, &direction, type->mSwimSpeed / distance);
            distance = type->mSwimSpeed;
        }
    } else {
        if (distance > type->mForwardSpeed) {
            psScaleVec4(&direction, &direction, type->mForwardSpeed / distance);
            distance = type->mForwardSpeed;
        }
    }
    sVector4 aim;
    psCopyVec4(&aim, &mGoal.mFacePosition);
    if (mGoal.mbFacePending) {
        heading = stepTurnRate(headingOf(mpUnit, psSub3Pairs(aim, mpUnit->mPosition)));
        mGoal.mbFacePending = 0;
    }
    psCopyVec4HiFirst(&mDesiredVelocity, &direction);
    mDesiredTurnRate = heading;
}
static f32 sNearTargetDistanceSquared = 100.0f;      // tunable

// the waypoint is near (within 10 units) and not far above or below
int cCharacterMovementController::isNearTarget(const sTargetNode* target, const sVector4* /* push: not read */) {
    if (mbAvoidingUnit) {
        return 0;
    }
    cMovingUnit* unit = mpUnit;
    f32 z = unit->mPosition.z;
    sFlat position;
    position.x = unit->mPosition.x;
    position.z = z;
    sFlat offset;
    offset = flatAt(target->mPlace.mPos) - position;
    f32 distanceSquared = offset.x * offset.x + offset.z * offset.z;
    f32 speed = target->mPlace.mSpeed;
    if (speed < 0.5f && distanceSquared < sNearTargetDistanceSquared) {
        return 1;
    }
    return 0;
}

// push is only handed on
void cCharacterMovementController::updateArrival(const sTargetNode* target, const sVector4* push) {
    cMovingUnit* unit = mpUnit;
    sFlat position;
    position.z = unit->mPosition.z;
    position.x = unit->mPosition.x;
    sFlat offset;   // unused
    offset = flatAt(target->mPlace.mPos) - position;
    f32 distanceSquared = offset.x * offset.x + offset.z * offset.z;   // unused as well
    if (mbNotArrived == 1) {
        if (isNearTarget(target, push)) {
            mbNotArrived = 0;
        }
    } else if (!isNearTarget(target, push)) {
        mbNotArrived = 1;
    }
}
f32 kWaypointPushScale = 1.0f;

// steering towards the current waypoint: the direction, its length and the heading that goes with it
extern "C" void steerTowardsCurrentWaypoint(cCharacterMovementController* controller, sVector4* direction, f32* heading, f32* distance) {
    sTargetNode* target = controller->mpUnit->mOrderLink.getCurrentWaypoint();
    if (target) {
        sVector4 velocity = controller->mpUnit->mVelocity;
        steerHeadForSegmentEnd(controller, target, reinterpret_cast<sSteerState*>(&controller->mSpeedLimit));
        if (!moveIsObjectPickable(controller)) {
            steerProbe(controller, reinterpret_cast<sSteerState*>(&controller->mSpeedLimit), 0, 1, 1.0f);
        }
        sVector4 flat = psSub3(controller->mGoal.mTargetPosition, controller->mpUnit->mPosition);
        flat.y = 0.0f;
        psCopyVec4HiFirst(&controller->mFlatToGoal, &flat);
        sVector4 push = psAdd3(controller->mGoalPush, controller->mAvoidancePush);
        f32 arrival = target->mPlace.mSpeed;
        vectorShorten(&push, kWaypointPushScale * mathRemapRange(1, arrival, 0.0f, 5.0f, 1.0f, 0.0f));
        sVector4 result = psAdd3Pairs(velocity, push);
        psCopyVec4(direction, &result);
        controller->updateArrival(target, &push);
        if (controller->mbNotArrived == 0) {
            psCopyVec4(direction, &gOrigin);
            *distance = 0.0f;
        } else {
            *distance = vecLengthZLate(direction);
        }
        *heading = 0.0f;
        if (*distance > 0.0f) {
            *heading = controller->stepTurnRate(unitSignedAngleTo(controller->mpUnit, direction));
        } else {
            *heading = controller->stepTurnRate(unitSignedAngleToXZ(controller->mpUnit, &target->mPlace.mDir.x));
        }
    }
}

// steering towards the position the controller aims at: the direction, its length and the heading that goes with it
extern "C" void steerTowardsAimPosition(cCharacterMovementController* controller, sVector4* direction, f32* heading, f32* distance) {
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (controller->mGoal.mSteerMode != 2 && (order == 0 || order->mKind != 2)) {
        controller->stopMotion();
        return;
    }
    if (controller->mGoal.mSteerMode != 2 && (order->mPath.mCount == 0 || order->mPath.mType == 3)) {
        psCopyVec4(direction, &gOrigin);
        *heading = 0.0f;
        *distance = 0.0f;
        return;
    }
    sVector4* aim = &controller->mSteerTarget;
    f32 reach;
    if (controller->mbHasSteerTarget) {
        psCopyVec4(aim, aim);                   // copies mSteerTarget onto itself
        reach = stopDistanceOf(controller);
    } else {
        if (order && order->mbShortened) {
            sOrderPath* path = &order->mPath;
            int count = path->mCount;
            sPathItem* last;
            if (count == 0) {
                last = 0;
            } else {
                last = &path->mItems[count - 1];
            }
            pathItemGetPosition(last, aim, 0);
        }
        psCopyVec4(aim, &controller->mGoal.mCurrentTarget);
        reach = goalReachOf(controller) + stopDistanceOf(controller);
    }
    f32 stopDistance = maxSelectByReturn(reach, 0.0f);
    sVector4 flat = psSub3(*aim, controller->mpUnit->mPosition);
    flat.y = 0.0f;
    f32 aimDistance = fastSqrtAssigned(vecLengthSq(&flat));
    sVector4 steer = gOrigin;
    if (controller->mGoal.mSteerMode != 2 && aimDistance > stopDistance) {
        assignVec4(&steer, psScale4(flat, controller->mGoal.mSpeed / aimDistance));
    }
    psCopyVec4HiFirst(&controller->mFlatToGoal, &flat);
    assignVec4(direction, psAdd3(steer, controller->mAvoidancePush));
    *distance = lengthOfAssigned(*direction);
    *heading = 0.0f;
    if (aimDistance < stopDistance && *distance < 0.1f) {
        sVector4 toAim = psSub3(controller->mGoal.mDestination, controller->mpUnit->mPosition);
        toAim.y = 0.0f;
        f32 lengthSq = psLengthSq3(&toAim);
        if (controller->mGoal.mbFaceDestination && lengthSq > 0.0f) {
            *heading = controller->stepTurnRate(unitSignedAngleTo(controller->mpUnit, &toAim));
        }
    } else if (*distance > 0.0f) {
        *heading = controller->stepTurnRate(unitSignedAngleTo(controller->mpUnit, direction));
    }
}

// the direction to the target position (mGoal.mDestination), flat on the ground, and the heading that goes with it
void cCharacterMovementController::aimAtTarget(sVector4* direction, f32* heading, f32* speed) {
    psCopyVec4(direction, &gOrigin);
    *speed = 0.0f;
    *heading = 0.0f;
    sVector4 flat = psSub3(mGoal.mDestination, mpUnit->mPosition);
    flat.y = 0.0f;
    sVector4* aim = &flat;
    f32 lengthSq = psLengthSq3(aim);
    if (mGoal.mbFaceDestination && lengthSq > 0.0f) {
        *heading = stepTurnRate(unitSignedAngleTo(mpUnit, aim));
    }
}

// a goal mode other than 2 returns at once
void cCharacterMovementController::followOrderPath() {
    moveGetCurrentOrder(this);
    if (mGoal.mMode != 2) {
        return;
    }
    sTileRef ground = mMoveWatch.mGroundTile;
    if (orderFollowerUpdatePosition(&mOrderFollower, mLegIndex, &mpUnit->mPosition, &mGoal.mCurrentTarget, &ground, mMoveWatch.mpGroundEdge) == 1) {
        resetPathProgress();
        sControlOrder* order = moveGetCurrentOrder(this);
        f32 radius = mpUnit->mpModel->mBoundingRadius;
        mLegIndex = orderFindFirstAdvancingLeg(order, mLegIndex, &mpUnit->mPosition, radius * radius);
    }
    int busy = moveWatchTestFlags(&mMoveWatch, 0x3D);
    if (!hasReachedGoal() && !busy && mGoal.mSpeed > 0.0f) {
        if ((mpUnit->mFlags & 0x100000) == 0) {
            moveProbeStepAhead(this, mpUnit->getModel()->mBoundingRadius);
            const sMatrix& placement = *reinterpret_cast<const sMatrix*>(&mpUnit->mRight);
            int found = 0;
            if (moveRequeryTravelToAim(this, &placement.mRow[3], &mGoal.mCurrentTarget, getMinWaterDepth(), getMaxWaterDepth(), getMaxGradient())) {
                found = getNextPathPosition(&mSteerTarget);
            }
            mbHasSteerTarget = found;
        }
    } else if (mGoal.mSteerMode == 0) {
        stop();
    }
    moveWatchUpdate(&mMoveWatch, this);
}

f32 cCharacterMovementController::stepTurnRate(f32 arg) {
    sUnitTypeData* type = mpUnit->getTypeData();
    return turnRateStep(arg, mDesiredTurnRate, type->mTurnAccln, type->mMaxTurnRate, 0);
}

void cCharacterMovementController::applyMovement() {
    if (mpUnit->mpPlayer == 0) {
        steerPlaceUnitOutOfSight(this);
    }
    mbLandedOnDock = 0;
    if (mGoal.mMode != 0) {
        if (isJumping()) {
            mbJustLanded = updateJump();
        } else {
            moveWithoutPhysics();
            mbJustLanded = 0;
        }
    } else {
        mbJustLanded = 0;
    }
    recordInBoundsPosition();
}

int cCharacterMovementController::recordInBoundsPosition() {
    if (objectIsLive(mpUnit) && mProbe.mObjectId == gNoObject[0] && (mpUnit->mRecentHitTimer > 0.0f) == 0 && unitMayRecordInBoundsPosition(mpUnit) && !isJumping()) {
        return cMovementController::recordInBoundsPosition();
    }
    return 0;
}

// moves the unit by its velocity without the physics engine: turn, local velocity, position
void cCharacterMovementController::moveWithoutPhysics() {
    cMovingUnit* unit = mpUnit;
    sUnitTypeData* data = unit->getTypeData();
    if (!(unit->mFlags & 0x100000)) {
        applyTurnRate();
        sVector4 inverse[4];
        invertRigid(inverse, &unit->mRight);
        sVector4 local;
        psXformDirWAfter(&local, &mMoveVelocity, inverse);
        f32 forward = local.z;
        if (forward) {
            if (data->mBrakingAccln > 0.0f) {
                mStopDistance = forward / (2.0f * data->mBrakingAccln);
            } else {
                mStopDistance = forward / 2.0f;
            }
            f32 dt = gFrameTime;
            sVector4 step = psScale4XyFirst(mMoveVelocity, dt);
            psAddVec3(&unit->mPosition, &unit->mPosition, &step);
            unit->mFlags |= 0x60000;
        }
        psCopyVec4HiFirst(&unit->mLastFreePosition, &unit->mPosition);
        unitSetVelocity(unit, &mMoveVelocity);
        psCopyVec4HiFirst(&unit->mLocalVelocity, &local);
        unit->mSpeed = forward;
    }
}

// the jump's move with the physics engine: the unit moves by its velocity and turns towards it; while it
// docks on mpDockUnit it turns to that unit's point 0, rides along (with its navigation controller) and closes a quarter of the gap a frame,
// and stops once on top of it
#pragma opt_lifetimes off
int cCharacterMovementController::updateJump() {
    unitSetVelocity(mpUnit, &mMoveVelocity);
    cMovingUnit* unit = mpUnit;
    sVector4 velocity = mMoveVelocity;
    if (absf(velocity.y) > 0.25f) {
        mbJumpAirborne = 1;
    }
    const sVector4& direction = velocity;
    addTo(unit->mPosition, psScale4PairsZwOwn(direction, frameTime()));
    mpUnit->mFlags |= 0x60000;
    applyTurnRate();
    if (mJumpKind) {
        f32 angle = headingOf(mpUnit, direction);
        angle = clamp(angle, -gMaxTurnToVelocity, gMaxTurnToVelocity);
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateY(&unit->mRight, sine, cosine);
    }
    cMovingUnit* dock = mpDockUnit;
    if (dock) {
        sVector4 point;
        unitGetPointPosition(dock, 0, &point);
        sVector4 offset = point;
        offset.y += 2.0f;
        psSubVec3FromZwPtr(&offset, &unit->mPosition);
        f32 angle = headingOf(mpUnit, offset);
        angle = clamp(angle, -gMaxTurnToDock, gMaxTurnToDock);
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateY(&unit->mRight, sine, cosine);
        if (mbJumpAirborne) {
            if (hasSensor(dock)) {
                f32 dt = gFrameTime;      // getVelocity is the unit's velocity getter: it never writes the frame time (set once a frame, cGameLoop)
                sVector4 ride = psScale4(*dock->getVelocity(), dt);
                unit->mPosition.x += ride.x;
                unit->mPosition.z += ride.z;
            }
            offset.y = maxByDifference(offset.y, 0.0f);
            addTo(unit->mPosition, psScale4(offset, 0.25f));
            if (lengthSqXZ(offset) < 1.0f && unit->mPosition.y > point.y) {
        mpDockUnit->getModel();     // result unused
                f32 top = point.y;
                top = maxByDifference(top, mProbe.mStart.y);
                top += 1.0f;
                cAnimatedModel* model = mpDockUnit->getModel();
                f32 base = mpDockUnit->mPosition.y + model->mpResource->mMin.y;
                base += 1.0f;
                f32 bottom = maxf(base, mProbe.mStart.y);
                if (unit->mPosition.y >= bottom && unit->mPosition.y <= top) {
                    psCopyVec4(&mMoveVelocity, &gOrigin);
                    unitSetVelocity(mpUnit, &gOrigin);
                    endJump(0);
                    mbLandedOnDock = 1;
                }
            }
        }
    }
    return 0;
}
#pragma opt_lifetimes reset

void cCharacterMovementController::endJump(int enable) {
    mbJumping = 0;
    mJumpKind = 0;
    mpDockUnit = 0;
    mbJumpAirborne = 0;
    if (enable) {
        moveGoalSetModeFromTarget(&mGoal.mMode);
    }
}

// does nothing (cCharacter::onTouchObject in cCharacterMovementController calls it with the argument of its own)
void cCharacterMovementController::ignored(int arg) {
}

// 1 for a character, 2 for any other unit
int cCharacterMovementController::getUnitKind(cUnit* unit) {
    int isCharacter = unit->isKindOf(&cCharacter::sClass);
    int kind = 2;
    if (isCharacter) {
        kind = 1;
    }
    return kind;
}

// another unit is within reach of the contact: send it to the other machines
void cCharacterMovementController::announceContact(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared) {
    f32 reach = contact->mRadius + other->mpModel->mBoundingRadius;
    if (distanceSquared < reach * reach) {
        cObjectInReachMessage message(other);
        message.dispatch(&static_cast<cMsgQueue&>(*mpUnit));     // no null test
    }
}

// moves the contact away from a unit that came within reach (a fifth of the overlap), then tests the sphere
// of the other unit's model
void cCharacterMovementController::pushApart(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test) {
    cMovingUnit* unit = mpUnit;
    f32 reach = contact->mRadius + other->getCollisionSphereRadius();
    if (push) {
        const sVector4& otherPosition = *(const sVector4*)other->getBody()->mTransform[3];
        sVector4 away = psSub3(unit->mPosition, otherPosition);
        away.y = 0.0f;
        f32 distance = psSqrtNewton(distanceSquared);
        f32 overlap = reach - distance;
        if (distance != 0.0f) {
            psScaleVec4InPlace(&away, 0.2f * (overlap / distance));
        } else {
            psScaleVec4InPlace(&away, 0.2f * (10.0f * overlap));
        }
        psAddVec3(&contact->mCorrectedVelocity, &contact->mCorrectedVelocity, &away);
        moveUnitListAppend(this, other);
    }
    f32 range = reach + mAvoidMargin;
    if (test && distanceSquared < range * range) {
        steerPushAwayFromSphere(this, other, &boundingSphereOf(other->mpModel), 0);
    }
}

void cCharacterMovementController::touchTroop(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test) {
    pushApart(other, contact, distanceSquared, push, test);
}

void cCharacterMovementController::touchCharacterBox(cMovingUnit* other, sContactRecord* contact, f32 distanceSquared, int push, int test) {
    pushApart(other, contact, distanceSquared, push, test);
}

// the controller's unit touches a surface vehicle: push it away, or test the vehicle's box
extern "C" void steerTouchSurfaceVehicle(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, f32 distanceSquared, int push,
                            int test) {
    sShapeBody* shapeBody;
    if (push && other != controller->mpUnit->mpExitedCarrier) {
        cMovingUnit* unit = controller->mpUnit;
        u16 kind;
        sContactNode* body = collisionShapeGetTree(shapeOf(other->mpModel), &kind);
        if (body) {
            sVector4 away = psSub3(unit->mPosition, other->mPosition);
            away.y = 0.0f;
            divideByLength(away, psSqrtNewton(psLengthSq3(&away)));
            f32 pushY = query->mCorrectedVelocity.y;
            if (contactTreePushSphereOut(controller, sphereOf(query), other, body, &query->mCorrectedVelocity, 0, controller->isJumping(), 0, &away)) {
                controller->mbTouchedVehicle = 1;
            }
            if (query->mCorrectedVelocity.y < pushY) {
                if (query->mCorrectedVelocity.y + unit->mPosition.y < controller->mProbe.mStart.y) {
                    f32 height = controller->mProbe.mStart.y;
                    if (unit->mPosition.y > height) {
                        query->mCorrectedVelocity.y = height - unit->mPosition.y;
                    } else {
                        query->mCorrectedVelocity.y = 0.0f;
                    }
                }
            }
        } else {
            shapeBody = shapeOf(other->mpModel)->mpBody;
            if (boundsPushSphereOut(sphereOf(query), &shapeBody->mBounds, reinterpret_cast<const sMatrix*>(&other->mRight), &query->mCorrectedVelocity, 0,
                            unit->getMoveController()->isJumping(), 0, 0)) {
                controller->mbTouchedVehicle = 1;
            }
        }
    }
    if (test) {
        steerPushAwayFromSphere(controller, other, &boundingSphereOf(other->mpModel), 0);
    }
}

// the sphere is the query's (bigger for a unit that blocks)
extern "C" void steerTouchDestroyableOrBuilding(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, int push, int heavy) {
    int special;
    int destroyedSides;
    int flat;
    int blocks;
    sShapeBody* shapeBody;
    if (push) {
        sCollisionShape* shape = reinterpret_cast<sCollisionShape*>(other->getModel());   // a cast copy: a named local
        u16 kind;
        sContactNode* body = collisionShapeGetTree(shape, &kind);
        sVector4 sphere = *sphereOf(query);
        blocks = 0;
        flat = (shape->mFlags >> 3) & 1;
        if (other->isKindOf(&cUnit::sClass)) {
            special = 0;
            if (other->getVehicleSeats() && (other->mOwnerArmy == 5 || (other->mUnitFlags & 0x100000))
                || other->isKindOf(&cCapturePoint::sClass)) {
                special = 1;
            }
            if (special) {
                blocks = 1;
            }
        }
        if (!flat && !blocks) {
            sphere.w *= 1.75f;
        }
        destroyedSides = 0;                         // side mask, bits as boundsNearestPointXZ's flags
        if (other->isKindOf(&cDestroyableObject::sClass)) {
            destroyedSides = static_cast<cDestroyableObject*>(static_cast<cScriptable*>(other))->mBlockedSides;
        }
        if (body) {
            if (contactTreePushSphereOut(controller, &sphere, other, body, &query->mCorrectedVelocity, flat, controller->isJumping(), heavy, 0)) {
                controller->mbTouchedStructure = 1;
            }
        } else if (shape->mLocalRadius > 0.1f) {
            shapeBody = shape->mpBody;
            if (boundsPushSphereOut(&sphere, &shapeBody->mBounds, reinterpret_cast<const sMatrix*>(&other->mRight), &query->mCorrectedVelocity, 0,
                            controller->isJumping(), 0, destroyedSides)) {
                controller->mbTouchedStructure = 1;
            }
        }
    }
}

extern "C" void steerTouchAirVehicle(cCharacterMovementController* controller, cMovingUnit* other, sContactRecord* query, int push, int test) {
    sShapeBody* shapeBody;
    cMovingUnit* unit = controller->mpUnit;
    if (push) {
        u16 kind;
        sContactNode* body = collisionShapeGetTree(shapeOf(other->mpModel), &kind);
        if (body) {
            if (contactTreePushSphereOut(controller, sphereOf(query), other, body, &query->mCorrectedVelocity, 0, controller->isJumping(), 0, 0)) {
                controller->mbTouchedVehicle = 1;
            }
            f32 current = query->mCorrectedVelocity.y;
            f32 height = unit->mPosition.y;
            f32 lift = -(height - controller->mProbe.mStart.y);
            if (current < lift) {
                query->mCorrectedVelocity.y = lift;
            }
        } else {
            shapeBody = shapeOf(other->mpModel)->mpBody;
            if (boundsPushSphereOut(sphereOf(query), &shapeBody->mBounds, reinterpret_cast<const sMatrix*>(&other->mRight), &query->mCorrectedVelocity, 0,
                            controller->isJumping(), 0, 0)) {
                controller->mbTouchedVehicle = 1;
            }
        }
    }
    if (test) {
        steerPushAwayFromSphere(controller, other, &boundingSphereOf(other->mpModel), 0);
    }
}

// slot 15's contact with a scenery shape: the shape's box and matrix with the scale taken out of the rows
// (the box and the centre scaled instead); kind 0x97 a box, 0x96 a sphere, else a mesh. When a test pushes the unit out,
// the push lifts it at least to the probe's start height (mProbe.mStart.y).
void cCharacterMovementController::touchShape(cMovingUnit* other, sCollisionShape* shape, sContactRecord* contact, int push, int test) {
    u16 kind;
    sContactInfo* info = contactInfoGetLinkedInfo(shape->mSolid->mpInfo, &kind);
    cMovingUnit* unit = mpUnit;
    if (info) {
        int hit = 0;
        sBounds box = info->mBox;
        sMatrix matrix = shape->mSolid->mTransform;
        f32 scale = psSqrtNewtonHalfFirst(vecLengthSq(&matrix.mRow[0]));
        psScaleVec4InPlace(&box.mMin, scale);
        psScaleVec4InPlace(&box.mMax, scale);
        divideByLength(matrix.mRow[0], scale);
        divideByLength(matrix.mRow[2], scale);
        divideByLength(matrix.mRow[1], scale);
        sVector4 centre;
        psXformDirRowPairs(&centre, &info->mOffset, matrix);
        sVector4* translation = &matrix.mRow[3];
        addToPtr(translation, psScale4PairsZwOwn(centre, scale));
        if (kind == 0x97) {
            if (test) {
                testBoxPlain(other, reinterpret_cast<const sAxisBox*>(&box), asMatrix(&matrix), 0);
            }
            if (push) {
                hit = pushOutOfBox(sphereOf(contact), &box, &matrix, &contact->mCorrectedVelocity, 0);
            }
        } else if (kind == 0x96) {
            if (test) {
                sVector4 sphere;
                psCopyVec4HiSplit(&sphere, translation);
                sphere.w = info->mSphereRadius * scale;
                steerPushAwayFromSphere(this, other, &sphere, 0);
            }
            f32 radius = info->mSphereRadius * scale;
            hit = sphereResolveAgainstFixedSphere(sphereOf(contact), &matrix.mRow[3], &radius, &contact->mCorrectedVelocity, 0);
        } else {
            if (test) {
                testShape(other, reinterpret_cast<const sShapeData*>(&box), asMatrix(&matrix), 0);
            }
            if (push) {
                hit = boundsPushSphereOut(sphereOf(contact), &box, &matrix, &contact->mCorrectedVelocity, 0, isJumping(), 0, 0);
            }
        }
        if (hit) {
            mbTouchedStructure = 1;
            if (!isJumping()) {
                f32 current = contact->mCorrectedVelocity.y;
                f32 height = unit->mPosition.y;            // named after current, as steerTouchAirVehicle
                f32 lift = -(height - mProbe.mStart.y);
                if (current < lift) {
                    contact->mCorrectedVelocity.y = lift;
                }
            }
        }
    }
}

// a shape the move query's sphere touches (moveQueryHitCallback): the push and test calls by the owner's class, on the
// velocity of one frame
void cCharacterMovementController::onMoveQueryHit(sVector4* hitSphere, sContactRecord* query) {
    sCollisionShape* otherShape;
    bool near;
    sCollisionShape* const shape = shapeOfSphere(hitSphere);
    cPhysicsObject* owner = shape->mpOwner;
    cMovingUnit* other = static_cast<cMovingUnit*>(static_cast<cEntity*>(owner));    // the same object as a unit
    if (owner->getRenderable()->getShape()->mSolid == 0) {
        return;
    }
    if (owner->isTankCrushable() && !objectIsLive(other)) {
        return;
    }
    otherShape = owner->mpShape;
    f32 distanceSquared = psDistSq3BFirst(query->mCentre, &otherShape->mSphere);
    f32 reach = query->mRadius + otherShape->mSphere.w;
    reach *= reach;
    cMovingUnit* unit = mpUnit;
    near = distanceSquared < reach;
    bool large = otherShape->mSphere.w > 0.1f;
    if (near && other->isKindOf(&cPickup::sClass)) {
        if (gGame.mIsNetworkGame && unit->mRemote) {
            return;
        }
        announceContact(other, query, distanceSquared);
        return;
    }
    psScaleVec4InPlace(&query->mCorrectedVelocity, frameTime());
    bool exempt = mpPassThrough == other;
    if (!unit->mCollidable) {
        exempt = true;
    }
    if (other->isKindOf(&cTroop::sClass)) {
        touchTroop(other, query, distanceSquared, near, !exempt);
    } else if (other->isKindOf(&cSurfaceVehicle::sClass) && other != mpDockUnit) {
        steerTouchSurfaceVehicle(this, other, query, distanceSquared, near, !exempt && large);
    } else if (other->isKindOf(&cDestroyableObject::sClass) || other->isKindOf(&cBuildingImp::sClass)) {
        steerTouchDestroyableOrBuilding(this, other, query, near || !exempt, !exempt && large);
    } else if (other->isKindOf(&cAirVehicle::sClass)) {
        steerTouchAirVehicle(this, other, query, near, !exempt && large);
    } else if (other->isKindOf(&cSceneryCluster::sClass)) {
        touchShape(other, shape, query, near, !exempt && large);
    }
    divideByLength(query->mCorrectedVelocity, gFrameTime);
}

// whether a movement state allows the flags
extern "C" int boundsMoveCrossesSide(u32 state, u32 flags) {
    switch (state) {
    case 1: case 2: case 3: case 4: case 6: case 8: case 9: case 12:
        if ((state & flags) == 0 && (flags & 0x10) == 0) {
            return 1;
        }
        break;
    default:
        return 0;
    }
    return 0;
}

// the point of an axis box in the xz plane that is nearest to a centre. flags: which sides the centre is beyond
// (1 -x, 4 +x, 8 -z, 2 +z), or 0x10 and the nearest face (0x20 -x, 0x40 +x, 0x80 -z, 0x100 +z) when it is inside
extern "C" void boundsNearestPointXZ(const sVector4* centre, const sBounds* box, int* flags, sVectorXZ* nearest) {
    f32 z = centre->z;
    f32 x = centre->x;
    nearest->x = x;
    nearest->z = z;
    if (x <= box->mMin.x) {
        if (z <= box->mMin.z) {
            nearest->x = box->mMin.x;
            nearest->z = box->mMin.z;
            *flags = 9;
        } else if (z >= box->mMax.z) {
            nearest->x = box->mMin.x;
            nearest->z = box->mMax.z;
            *flags = 3;
        } else {
            nearest->x = box->mMin.x;
            nearest->z = z;
            *flags = 1;
        }
    } else if (x >= box->mMax.x) {
        if (z <= box->mMin.z) {
            nearest->x = box->mMax.x;
            nearest->z = box->mMin.z;
            *flags = 12;
        } else if (z >= box->mMax.z) {
            nearest->x = box->mMax.x;
            nearest->z = box->mMax.z;
            *flags = 6;
        } else {
            nearest->x = box->mMax.x;
            nearest->z = z;
            *flags = 4;
        }
    } else if (z <= box->mMin.z) {
        nearest->x = x;
        nearest->z = box->mMin.z;
        *flags = 8;
    } else if (z >= box->mMax.z) {
        nearest->x = x;
        nearest->z = box->mMax.z;
        *flags = 2;
    } else {
        f32 toMinX = x - box->mMin.x;
        f32 toMaxX = box->mMax.x - x;
        f32 toMinZ = z - box->mMin.z;
        f32 toMaxZ = box->mMax.z - z;
        *flags = 0x10;
        if (toMinX < toMaxX) {
            if (toMinX < toMinZ && toMinX < toMaxZ) {
                nearest->x = box->mMin.x;
                nearest->z = z;
                *flags |= 0x20;
            } else if (toMaxZ < toMinZ) {
                nearest->x = centre->x;
                nearest->z = box->mMax.z;
                *flags |= 0x100;
            } else {
                nearest->x = centre->x;
                nearest->z = box->mMin.z;
                *flags |= 0x80;
            }
        } else if (toMaxX < toMinZ && toMaxX < toMaxZ) {
            nearest->x = box->mMax.x;
            nearest->z = z;
            *flags |= 0x40;
        } else if (toMaxZ < toMinZ) {
            nearest->x = centre->x;
            nearest->z = box->mMax.z;
            *flags |= 0x100;
        } else {
            nearest->x = centre->x;
            nearest->z = box->mMin.z;
            *flags |= 0x80;
        }
    }
}

// touchShape's push out of a mesh shape (kind other than 0x96 / 0x97), in the shape's frame: the box's
// x / z sides (boundsNearestPointXZ's regions) against the sphere moved by the push, with half the radius as the reach. A
// sphere resting on the top is pushed off it: down the slope when the top is tilted, else towards the nearer sides. A
// push against normal becomes half of normal; clamp bits 1 / 4 (x) and 2 / 8 (z) keep the push from passing the
// original. standOn: the top holds the sphere (no push off, a step of 0.85). Returns whether it pushed.
// The troop movement controller passes standOn, normal and clamp as 0; the destroyables pass their side mask as clamp;
// contactTreePushSphereOut passes its flat (standOn), its stack vector or 0 (normal) and the same mask.
extern "C" int boundsPushSphereOut(const sVector4* sphere, const sBounds* box, const sMatrix* matrix, sVector4* push,
                           int standOn, int keepOnTop, const sVector4* normal, u32 clamp) {
    f32 step = 0.0f;
    sVector4 centre = psSub3(*sphere, matrix->mRow[3]);
    sVector4 inverse[4];
    inverse[0].x = matrix->mRow[0].x;
    inverse[0].y = matrix->mRow[1].x;
    inverse[0].z = matrix->mRow[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = matrix->mRow[0].y;
    inverse[1].y = matrix->mRow[1].y;
    inverse[1].z = matrix->mRow[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = matrix->mRow[0].z;
    inverse[2].y = matrix->mRow[1].z;
    inverse[2].z = matrix->mRow[2].z;
    inverse[2].w = 0.0f;
    psXformDirWAfter(&inverse[3], &matrix->mRow[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
    f32 radius = sphere->w;
    psXformDirInPlaceWBeforeZ(&centre, &centre, inverse);
    f32 reach = 0.5f * radius;
    sVector4 original;
    psXformDirInPlace(&original, push, inverse);
    sVector4 local = original;
    sVector4 moved = psAdd3(centre, local);
    if (standOn) {
        step = 0.85f;
    }
    f32 speedSquared = psLengthSq3(&local);
    int hit = 0;
    int movedSide = 0;
    sVectorXZ movedNearest;
    int crossed = 0;
    boundsNearestPointXZ(&moved, box, &movedSide, &movedNearest);
    int centreSide = 0;
    sVectorXZ centreNearest;
    boundsNearestPointXZ(&centre, box, &centreSide, &centreNearest);
    if (boundsMoveCrossesSide(centreSide, movedSide)) {
        crossed = 1;
    }
    if ((crossed || (moved.y + radius > box->mMin.y && step + (moved.y - radius) < box->mMax.y)) &&
        (crossed || (moved.z + reach >= box->mMin.z && moved.z - reach <= box->mMax.z)) &&
        (crossed || (moved.x + reach >= box->mMin.x && moved.x - reach <= box->mMax.x))) {
        int corner = 0;
        int alongZ = 0;
        int positive = 0;
        switch (movedSide) {
        case 1:                                         // -x: the defaults
            break;
        case 9:
            corner = 1;
            if (box->mMin.x - moved.x < box->mMin.z - moved.z) {
                alongZ = 1;
            }
            break;
        case 3:
            corner = 1;
            if (box->mMin.x - moved.x < moved.z - box->mMax.z) {
                alongZ = 1;
                positive = 1;
            }
            break;
        case 2:
            alongZ = 1;
            positive = 1;
            break;
        case 6:
            corner = 1;
            positive = 1;
            if (moved.x - box->mMax.x < moved.z - box->mMax.z) {
                alongZ = 1;
            }
            break;
        case 4:
            positive = 1;
            break;
        case 12:
            corner = 1;
            if (moved.x - box->mMax.x < box->mMin.z - moved.z) {
                alongZ = 1;
            } else {
                positive = 1;
            }
            break;
        case 8:
            alongZ = 1;
            break;
        case 0x30:
            alongZ = 0;
            positive = 0;
            break;
        case 0x50:
            alongZ = 0;
            positive = 1;
            break;
        case 0x90:
            alongZ = 1;
            break;
        case 0x110:
            alongZ = 1;
            positive = 1;
            break;
        }
        sVectorXZ offset;
        offset.z = movedNearest.z - moved.z;
        offset.x = movedNearest.x - moved.x;
        int inside = 0;
        if (crossed || (movedSide & 0x10) || (centreSide & 0x10)) {
            inside = 1;
        }
        if (inside || offset.x * offset.x + offset.z * offset.z < reach * reach) {
            if (inside) {
                int onTop = 0;
                if (standOn && keepOnTop && centre.y > box->mMax.y) {
                    onTop = 1;
                }
                if (!onTop) {
                    local.x = centreNearest.x - centre.x;
                    local.z = centreNearest.z - centre.z;
                    if (centreSide & 0x21) {
                        local.x -= reach;
                        hit = 1;
                    } else if (centreSide & 0x44) {
                        local.x += reach;
                        hit = 1;
                    }
                    if (centreSide & 0x88) {
                        local.z -= reach;
                        hit = 1;
                    } else if (centreSide & 0x102) {
                        local.z += reach;
                        hit = 1;
                    }
                }
            }
            if (speedSquared > 1e-6f) {
                if (!hit) {
                    if (corner && alongZ) {
                        local.z = movedNearest.z;
                        local.z += positive ? reach : -reach;
                        local.z -= centre.z;
                        hit = 1;
                    } else if (centre.x <= box->mMin.x) {
                        if (moved.x > box->mMin.x - reach) {
                            f32 travel = moved.x - centre.x;
                            f32 distance = box->mMin.x - reach - centre.x;
                            f32 z;
                            if (std::fabs(travel) > 0.0f) {
                                z = (moved.z - centre.z) * (distance / travel) + centre.z;
                            } else {
                                z = centre.z;
                            }
                            if (z > box->mMin.z - reach && z < box->mMax.z + reach) {
                                local.x = distance;
                                hit = 1;
                            }
                        }
                    }
                    if (centre.x >= box->mMax.x && moved.x < box->mMax.x + reach) {
                        if (corner && alongZ) {
                            local.z = movedNearest.z;
                            local.z += positive ? reach : -reach;
                            local.z -= centre.z;
                            hit = 1;
                        } else {
                            f32 distance = box->mMax.x + reach - centre.x;
                            f32 z;
                            if (std::fabs(moved.x - centre.x) > 0.0f) {
                                z = (moved.z - centre.z) * (distance / (moved.x - centre.x)) + centre.z;
                            } else {
                                z = centre.z;
                            }
                            if (z > box->mMin.z - reach && z < box->mMax.z + reach) {
                                local.x = distance;
                                hit = 1;
                            }
                        }
                    }
                }
                if (!hit) {
                    if (corner && !alongZ) {
                        local.x = movedNearest.x;
                        local.x += positive ? reach : -reach;
                        local.x -= centre.x;
                        hit = 1;
                    } else {
                        if (centre.z <= box->mMin.z && moved.z > box->mMin.z - reach) {
                            local.z = box->mMin.z - reach - centre.z;
                            hit = 1;
                        }
                        if (centre.z >= box->mMax.z && moved.z < box->mMax.z + reach) {
                            local.z = box->mMax.z + reach - centre.z;
                            hit = 1;
                        }
                    }
                }
            }
        }
    }
    int lifted = 0;
    if (!standOn && moved.z >= box->mMin.z - reach && moved.z <= box->mMax.z + reach) {
        if (moved.x >= box->mMin.x - reach && moved.x <= box->mMax.x + reach && centre.y >= box->mMax.y &&
            moved.y < box->mMax.y + radius) {
            sVector4 up = gOrigin;
            if (matrix->mRow[1].y < 0.999f) {
                psCopyVec4(&up, &matrix->mRow[1]);
                up.y -= 1.0f;
                normalise(up);
                sVector4 lift = psScale4(up, 0.25f);
                psCopyVec4(push, &lift);
                if (normal && psDot3(push, normal) < 0.0f) {
                    sVector4 halved = psScale4PairsZwOwn(*normal, 0.5f);
                    psCopyVec4(push, &halved);
                }
                return 1;
            }
            f32 x = moved.x;
            f32 right = box->mMax.x + reach;
            if (x > 0.5f * right) {
                up.x = 1.0f - x / right;
            } else {
                f32 left = box->mMin.x - reach;
                if (x < 0.5f * left) {
                    up.x = -(1.0f - x / left);
                }
            }
            f32 far = box->mMax.z + reach;
            if (moved.z > 0.5f * far) {
                up.z = 1.0f - moved.z / far;
            } else {
                f32 near = box->mMin.z - reach;
                if (moved.z < 0.5f * near) {
                    up.z = -(1.0f - moved.z / near);
                }
            }
            f32 lengthSquared = psLengthSq3(&up);
            if (lengthSquared) {
                psScaleVec4(&up, &up, 0.25f / psSqrtNewton(lengthSquared));
                addTo(local, up);
            }
            hit = 1;
            lifted = 1;
        }
    }
    if (hit) {
        if (clamp & 1) {
            local.x = minByDifference(local.x, original.x);
        }
        if (clamp & 4) {
            local.x = maxByDifference(local.x, original.x);
        }
        if (clamp & 2) {
            local.z = minByDifference(local.z, original.z);
        }
        if (clamp & 8) {
            local.z = maxByDifference(local.z, original.z);
        }
        psXformDirWAfterHigh(push, &local, matrix);
        if (lifted && normal && psDot3(push, normal) < 0.0f) {
            sVector4 halved = psScale4PairsZwOwn(*normal, 0.5f);
            psCopyVec4(push, &halved);
        }
    }
    return hit;
}

// touchShape's push out of a box shape (kind 0x97), in the box's frame: the box as an upright capsule of a
// quarter of its x + z extent, the sphere moved by the push; when they overlap the push grows by the overlap's share
// along the separation. Returns whether they overlapped.
int pushOutOfBox(const sVector4* sphere, const sBounds* box, const sMatrix* matrix, sVector4* push, int unused) {
    int hit = 0;
    sVector4 inverse[4];
    sVector4 centre = psSub3(*sphere, matrix->mRow[3]);
    psCutPad(sphere);
    inverse[0].x = matrix->mRow[0].x;
    inverse[0].y = matrix->mRow[1].x;
    inverse[0].z = matrix->mRow[2].x;
    inverse[0].w = 0.0f;
    inverse[1].x = matrix->mRow[0].y;
    inverse[1].y = matrix->mRow[1].y;
    inverse[1].z = matrix->mRow[2].y;
    inverse[1].w = 0.0f;
    inverse[2].x = matrix->mRow[0].z;
    inverse[2].y = matrix->mRow[1].z;
    inverse[2].z = matrix->mRow[2].z;
    inverse[2].w = 0.0f;
    psXformDirWAfter(&inverse[3], &matrix->mRow[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
    sVector4 localPush;
    psXformDirWAfterHigh(&centre, &centre, inverse);
    psXformDirWAfterHigh(&localPush, push, inverse);
    f32 sphereRadius = sphere->w;
    sVector4 separation;
    sVector4 moved = psAdd3SplitZ(centre, localPush);
    psCopyVec4(&separation, &moved);
    sVector4 extent = psSub3(box->mMax, box->mMin);
    f32 ax = __fabsf(matrix->mRow[1].x);
    f32 ay = __fabsf(matrix->mRow[1].y);
    f32 az = __fabsf(matrix->mRow[1].z);
    sVector4 up; // never read
    up.x = ax;
    up.y = ay;
    up.z = az;
    f32 radius = (extent.x + extent.z) / 4.0f;
    if (moved.y > box->mMax.y - radius) {
        separation.y -= box->mMax.y - radius;
    } else {
        if (moved.y < box->mMin.y + radius) {
            separation.y -= box->mMin.y + radius;
        } else {
            separation.y = 0.0f;
        }
    }
    f32 distanceSquared = psLengthSq3(&separation);
    f32 reach = radius + sphereRadius;
    f32 reachSq = reach * reach;
    if (distanceSquared < reachSq) {
        hit = 1;
        f32 distance = squareRoot(distanceSquared);
        f32 sumMinusDistance = (radius + sphereRadius) - distance;
        addTo(localPush, psScale4(separation, sumMinusDistance / (radius + sphereRadius)));
    }
    if (hit) {
        psXformDirWAfterHigh(push, &localPush, matrix);
    }
    return hit;
}

// a sphere moving by push against the fixed sphere (centre, radius): shortens or bends the push so that the spheres
// do not overlap; 1 when they would
extern "C" int sphereResolveAgainstFixedSphere(const sVector4* sphere, const sVector4* centre, const f32* radius, sVector4* push, int unused) {
    f32 sphereRadius = sphere->w;
    int collided = 0;
    sVector4 target = sumOf(*sphere, *push);
    sVector4 toTarget = differenceOf(target, *centre);
    f32 distanceSquared = vec3SquaredLength(&toTarget);
    if (distanceSquared < (*radius + sphereRadius) * (*radius + sphereRadius)) {
        collided = 1;
        sSphere probe;
        sphereConstruct(&probe);
        assignVector(&probe, *centre);
        probe.w = *radius + sphereRadius;
        sSegment path;
        sSegmentConstruct(&path);
        assignVector(&path.mStart, *sphere);
        assignVector(&path.mEnd, target);
        sVector4 hit;
        __ct__8sVector4Fv(&hit);
        f32 t;
        if (segmentFindSphereHit(&probe, &path, &t, &hit)) {
            f32 pushLength = vec3Length(push);
            sVector4 slide = differenceOf(hit, *sphere);
            f32 remaining = pushLength - vec3Length(&slide);
            if (remaining > 0.0f) {
                sVector4 normal = differenceOf(hit, *centre);
                sVector4 tangent;
                __ct__8sVector4Fv(&tangent);
                sVector4 along;
                __ct__8sVector4Fv(&along);
                vectorCross(push, &normal, &tangent);
                vectorCross(&normal, &tangent, &along);
                vec3Normalize(&along);
                if (pushLength > 0.001f) {
                    f32 cosine = vec3Dot(&along, push) / pushLength;
                    addToLib(slide, scaledLib(scaledLib(along, remaining), cosine));
                }
            }
            f32 length = vec3Length(&slide);
            if (length > 0.001f && length > pushLength) {
                vec4ScaleInPlace(&slide, pushLength / length);
            }
            assignVector(push, slide);
        } else {
            sVector4 away = differenceOf(*sphere, *centre);
            if (vec3SquaredLength(&away) > distanceSquared) {
                f32 awayLength = vec3Length(&away);
                assignVector(&hit, scaledLib(away, (*radius + sphereRadius) / awayLength));
                addToLib(hit, *centre);
                f32 targetLength = vec3Length(&toTarget);
                sVector4 endPoint = scaledLib(toTarget, (*radius + sphereRadius) / targetLength);
                addToLib(endPoint, *centre);
                f32 drop = endPoint.y - hit.y;
                f32 pushLength = vec3Length(push);
                sVector4 slide = differenceOf(hit, *sphere);
                f32 remaining = pushLength - vec3Length(&slide);
                if (remaining > 0.0f) {
                    sVector4 normal = differenceOf(hit, *centre);
                    sVector4 tangent;
                    __ct__8sVector4Fv(&tangent);
                    sVector4 along;
                    __ct__8sVector4Fv(&along);
                    vectorCross(push, &normal, &tangent);
                    vectorCross(&normal, &tangent, &along);
                    vec3Normalize(&along);
                    if (pushLength > 0.001f) {
                        f32 cosine = vec3Dot(&along, push) / pushLength;
                        addToLib(slide, scaledLib(scaledLib(along, remaining), cosine));
                    } else {
                        slide.y -= 0.03f;
                    }
                }
                f32 length = vec3Length(&slide);
                if (length > 0.001f && length > pushLength) {
                    vec4ScaleInPlace(&slide, pushLength / length);
                }
                if (drop < 0.0f && slide.y > drop) {
                    slide.y = drop;
                }
                assignVector(push, slide);
            } else {
                f32 pushLength = vec3Length(push);
                f32 awayLength = vec3Length(&away);
                assignVector(&hit, scaledLib(away, (*radius + sphereRadius) / awayLength));
                addToLib(hit, *centre);
                f32 targetLength = vec3Length(&toTarget);
                sVector4 endPoint = scaledLib(toTarget, (*radius + sphereRadius) / targetLength);
                addToLib(endPoint, *centre);
                sVector4 slide = differenceOf(endPoint, *sphere);
                f32 length = vec3Length(&slide);
                if (length > 0.001f && length > pushLength) {
                    vec4ScaleInPlace(&slide, pushLength / length);
                }
                assignVector(push, slide);
            }
        }
    }
    return collided;
}

// pushes the sphere out of a body of the contact tree and the bodies below it; 1 when one of them pushed. A heavy
// unit also tests the shapes, and a flag of the destroyable object other narrows heavy to bodies at the height of the sphere
extern "C" int contactTreePushSphereOut(cCharacterMovementController* controller, const sVector4* sphere, cMovingUnit* other, sContactNode* body, sVector4* push,
                           int flat, int ownerFlag, int heavy, const sVector4* away) {
    bool hit = false;
    if (body->mpSecond) {
        hit |= contactTreePushSphereOut(controller, sphere, other, body->mpSecond, push, flat, ownerFlag, heavy, away);
    }
    f32 bodyHeight = body->mTransform.mRow[3].y;
    int destroyedSides = 0;                             // side mask, bits as boundsNearestPointXZ's flags
    if (heavy) {
        if (other->isKindOf(&cDestroyableObject::sClass)) {
            cDestroyableObject* object = static_cast<cDestroyableObject*>(static_cast<cScriptable*>(other));
            u32 flags = object->mPickFlags;
            if (flags & 1) {
                heavy = __fabs(bodyHeight - sphere->y) < 0.8f * sphere->w;
            } else if (flags & 0x800) {
                heavy = __fabs(bodyHeight - sphere->y) < gBodyHeightTolerance;
            }
            destroyedSides = object->mBlockedSides;
        }
    }
    while (body) {
        switch (body->mpInfo->mKind) {
        case 0x96:
            hit |= sphereResolveAgainstFixedSphere(sphere, &body->mTransform.mRow[3], &body->mpInfo->mSphereRadius, push, 0);
            if (heavy) {
                controller->testBox(other, reinterpret_cast<const sAxisBox*>(&body->mpInfo->mBox), asMatrix(&body->mTransform), 0);
            }
            break;
        case 0x97:
            hit |= pushOutOfBox(sphere, &body->mpInfo->mBox, &body->mTransform, push, 0);
            if (heavy) {
                controller->testBoxPlain(other, reinterpret_cast<const sAxisBox*>(&body->mpInfo->mBox), asMatrix(&body->mTransform), 0);
            }
            break;
        case 1:
        case 0x1F:
            hit |= boundsPushSphereOut(sphere, &body->mpInfo->mBox, &body->mTransform, push, flat, ownerFlag, away, destroyedSides);
            if (heavy) {
                controller->testShape(other, reinterpret_cast<const sShapeData*>(&body->mpInfo->mBox), asMatrix(&body->mTransform), 0);
            }
            break;
        }
        body = body->mpFirst;
    }
    return hit;
}

void cCharacterMovementController::setUnitPlacement(const sMatrix* placement) {
    cMovementController::setUnitPlacement(placement);
    mbJustLanded = 0;
}

// called under this name from other files, so it stays a function of its own (this as the first argument)
extern "C" void characterControllerSetVelocityAndTurn(cCharacterMovementController* controller, const sVector4* vector, f32 value) {
    moveGoalSetMode1(&controller->mGoal.mMode);
    storeValueAndVector(controller, *vector, value);
}

void cCharacterMovementController::stopMotion() {
    characterControllerSetVelocityAndTurn(this, &gOrigin, 0.0f);
}

// turns the unit about y by this frame's share of the turn rate
void cCharacterMovementController::applyTurnRate() {
    f32 zero = 0.0f;
    f32 rate = mTurnRate;
    if (rate != zero) {
        cMovingUnit* unit = mpUnit;
        f32 angle = rate * gFrameTime;
        f32 sine = sin(angle);
        f32 cosine = cos(angle);
        psRotateY(&unit->mRight, sine, cosine);
        mpUnit->mFlags |= 0x60000;
    }
}

void cCharacterMovementController::setTurnRateAndVelocity(f32 value, const sVector4& vector) {
    mTurnRate = value;
    psCopyVec4(&mMoveVelocity, &vector);
}

// the shapes the unit's model sphere touches when it moves one frame by the velocity (moveQueryHitCallback sees each),
// then the velocity is kept in mMoveVelocity
void cCharacterMovementController::queryMove(const sVector4* velocity, f32 margin) {
    moveUnitListClear(this);
    if (isZero3(velocity)) {
        return;
    }
    sContactRecord query;
    query.mpUnit = mpUnit;
    psCopyVec4(&query.mVelocity, velocity);
    psCopyVec4(&query.mCorrectedVelocity, velocity);
    psCopyVec4HiFirst(sphereOf(&query), &boundingSphereOf(query.mpUnit->getModel()));
    query.mRadius = mpUnit->getCollisionSphereRadius();
    query.mCentre[1] += mpUnit->getCollisionSphereOffsetY();
    if (isSwimming()) {
        query.mCentre[1] -= query.mRadius;
    }
    sVector4 swept = *sphereOf(&query);
    f32 dt = gFrameTime;
    sVector4 step = psScale4XyFirst(query.mCorrectedVelocity, dt);
    psAddVec3ToPairs(&swept, &step);
    swept.w += margin;                     // the copy's w is the radius
    u32 mask = mpUnit->getTouchShapeMask();
    mbTouchedVehicle = 0;
    mbTouchedStructure = 0;
    worldQuerySphere(gWorld, &swept, mask, moveQueryHitCallback, &query, 3);
    moveWatchCountFramesOfController(&mMoveWatch, this);
    psCopyVec4(&mMoveVelocity, &query.mCorrectedVelocity);
}

// a unit without a player that waits for its animation and is out of sight is put on the
// spot its animation has moved it to (the same as state 12's exit)
extern "C" void steerPlaceUnitOutOfSight(cCharacterMovementController* controller) {
    sMoveWatch* block;
    int active = 0;
    if (controller->mbPlacingOutOfSight) {
        if ((controller->mpUnit->mDrawFlags & 1) == 0 && controller->mbCanPlaceOutOfSight) {
            active = 1;
        }
    } else {
        block = &controller->mMoveWatch;
        if (moveWatchCountersExceeded(block)) {
            switch (moveWatchNextStep(block)) {
            case 2:
                if ((controller->mpUnit->mDrawFlags & 1) == 0 && controller->mbCanPlaceOutOfSight) {
                    controller->mbPlacingOutOfSight = 1;
                    block->mStuckTime = 0.0f;
                }
                // falls through
            case 0:
                return;
            case 1:
                moveEndCurrentOrder(controller, 1);
                return;
            case 3:                                     // a 4th state: nothing
                break;
            }
        }
    }
    if (active) {
        block = &controller->mMoveWatch;
        if (block->mStuckTime < 15.0f) {
            cMovingUnit* unit = controller->mpUnit;
            sMatrix placement;
            placement.mRow[0] = unit->mRight;
            placement.mRow[1] = unit->mUp;
            placement.mRow[2] = unit->mForward;
            placement.mRow[3] = unit->mPosition;
            f32 elapsed;
            f32 radius = unit->getModel()->mBoundingRadius;
            if (!isSphereVisible(&placement.mRow[3], 1, radius)) {
                elapsed = block->mStuckTime;
                f32 speed = unit->getTypeData()->mForwardSpeed;
                if (moveFindClearPositionAlongOrder(controller, &placement.mRow[3], radius, elapsed * speed)) {
                    controller->setUnitPlacement(&placement);
                    controller->resumeGoalMode();
                    moveWatchClearCounters(block);
                    controller->mbPlacingOutOfSight = 0;
                }
                f32 frame = gFrameTime;
                block->mStuckTime += frame;
            } else {
                controller->mbPlacingOutOfSight = 0;
                block->mStuckTime += 30.0f;
            }
        }
    }
}

// the query for a shape placed by a matrix: the nearest point of the shape to the unit's model (in the
// shape's frame, boundsNearestPointXZ), back in the world, with a radius of 0.1
void cCharacterMovementController::testShape(cMovingUnit* other, const sShapeData* shape, const cMatrix4x4* matrix, int unused) {
    cAnimatedModel* model = mpUnit->getModel();
    sVector4 centre = psSub3(boundingSphereOf(model), rowOf(matrix, 3));
    sVector4 inverse[4];
    inverse[0].x = matrix->m[0][0];
    inverse[0].y = matrix->m[1][0];
    inverse[0].z = matrix->m[2][0];
    inverse[0].w = 0.0f;
    inverse[1].x = matrix->m[0][1];
    inverse[1].y = matrix->m[1][1];
    inverse[1].z = matrix->m[2][1];
    inverse[1].w = 0.0f;
    inverse[2].x = matrix->m[0][2];
    inverse[2].y = matrix->m[1][2];
    inverse[2].z = matrix->m[2][2];
    inverse[2].w = 0.0f;
    psXformDirWAfter(&inverse[3], matrix->m[3], inverse);
    inverse[3].x = -inverse[3].x;
    inverse[3].y = -inverse[3].y;
    inverse[3].z = -inverse[3].z;
    psXformDirAzPtr(&centre, &centre, inverse);
    int flags = 0;
    sVectorXZ nearest;
    boundsNearestPointXZ(&centre, reinterpret_cast<const sBounds*>(shape), &flags, &nearest);     // sShapeData is an sBounds (it stays in testShape's mangled name)
    sVector4 point(nearest.x, 0.0f, nearest.z, 1.0f);
    psXformDirWAfterHigh(&point, &point, matrix);
    psAddVec3(&point, &point, matrix->m[3]);
    sVector4 sphere;
    psCopyVec4Pairs(sphere, &point);
    sphere.w = 0.1f;
    steerPushAwayFromSphere(this, other, &sphere, 0);
}

// the same query without the flag
void cCharacterMovementController::testBoxPlain(cMovingUnit* other, const sAxisBox* box, const cMatrix4x4* matrix, int unused) {
    testBox(other, box, matrix, 0);
}

// a query with the sphere that holds the box: centred on the translation of the matrix, the mean half extent as radius
void cCharacterMovementController::testBox(cMovingUnit* other, const sAxisBox* box, const cMatrix4x4* matrix, int unused) {
    sVector4 sphere;
    psCopyVec4Pairs(sphere, matrix->m[3]);
    sVector4 extent = psSub3(box->mMax, box->mMin);
    sphere.w = (extent.x + extent.y + extent.z) / 6.0f;
    steerPushAwayFromSphere(this, other, &sphere, 0);
}

// the other unit (or the sphere) is near the model of the controller's unit: the controller's push moves
// away from it, the more the nearer it is
extern "C" void steerPushAwayFromSphere(cCharacterMovementController* controller, cMovingUnit* other, const sVector4* sphere, int unused) {
    cAnimatedModel* model = controller->mpUnit->getModel();
    sVector4 flat = psSub3(boundingSphereOf(model), *sphere);
    flat.y = 0.0f;
    f32 distance = lengthOfAssigned(flat);
    if (distance <= 0.0f) {
        return;
    }
    if (moveIsObjectPickable(controller)) {
        if (other->mPosition.y < boundingSphereOf(model).y - model->mBoundingRadius - 1.0f) {
            return;
        }
    }
    int kind = 0;
    int wanted = 1;
    if (other->isKindOf(&cUnit::sClass)) {
        kind = controller->getUnitKind(other);
        if (kind == 1) {
            if (unitGetOrderRelation(controller->mpUnit, other) == 1) {
                wanted = 0;
            }
        }
    }
    if (wanted) {
        f32 nearness = maxf(distance - model->mBoundingRadius - sphere->w, 0.0f);
        f32 avoidMargin = controller->mAvoidMargin;
        f32 range = sContactSteerWeights[kind].mRange;
        f32 closeness = mathRemapRange(1, nearness, 0.0f, range * avoidMargin, 1.0f, 0.0f);
        f32 pull = maxf(0.2f * (1.0f / (0.2f + nearness) - 1.0f / (0.2f + valueOf(controller->mAvoidMargin))), 0.0f);
        f32 amount = closeness * sContactSteerWeights[kind].mNear + pull * sContactSteerWeights[kind].mFar;
        sVector4 step = flat;
        psScaleVec4PairsOwnInPlace(step, amount / distance);
        psAddVec3To(&controller->mAvoidancePush, &step);
        if (sContactSteerWeights[kind].mSide > 0.0f) {
            steerAround(reinterpret_cast<sSteerState*>(&controller->mSpeedLimit), &flat, amount * sContactSteerWeights[kind].mSide);
        }
    }
}

// the contact message's handler: pushes the controller's avoidance (mAvoidancePush) away from the other unit, sideways
// of its course for a surface vehicle (more the faster it comes), straight away from it for anything else
void cCharacterMovementController::avoidUnit(const cMovingUnit* other) {
    cMovingUnit* self = const_cast<cMovingUnit*>(other);   // isPlayerUnit (its calls take the unit) and the virtual getCollisionModel
    sVector4 offset = psSub3(mpUnit->mPosition, other->mPosition);
    sVector4 course = other->mVelocity;
    f32 speed = vecLengthZLate(&course);
    f32 minSpeed = other->mRemote ? 5.0f : 1.0f;
    if (speed < minSpeed) {
        speed = minSpeed;
    }
    normaliseNewton(course);
    bool player = isPlayerUnit(self);
    f32 ahead;
    f32 across;
    steerAheadAcross(&offset, &course, &ahead, &across);
    f32 push = 1.0f;
    sVector4 direction;
    if (other->isKindOf(&cSurfaceVehicle::sClass)) {
        psCopyVec4Ref(&direction, crossOf(gAxisY, course));
        cAnimatedModel* model = self->getCollisionModel();
        f32 clearance = 2.0f + model->mBoundingRadius - absf(across);
        if (ahead > 0.0f) {
            if (player && speed > 1.0f) {
                f32 d = speed - 10.0f;
                if (d < 0.0f) {
                    speed = 10.0f;
                }
            }
            push = clearance * (speed * speed) / (2.0f * (ahead * ahead));
        }
    } else {
        cAnimatedModel* model = self->getCollisionModel();
        psCopyVec4(&direction, &offset);
        direction.y = 0.0f;
        f32 reach = 2.0f + model->mBoundingRadius;
        across = 1.0f;
        f32 distance = vecLengthZLate(&direction);
        push = -(distance - reach);
        if (direction.x == 0.0f) {
            direction.x = 0.01f;
        }
        normaliseNewton(direction);
    }
    push *= 5.0f;
    f32 strength = maxf(push, 0.0f);
    sVector4 shove = psScale4PairsZwOwn(psScale4XyFirst(direction, strength), across < 0.0f ? -1 : 1);
    shove.y = 0.0f;
    psAddVec3(&mAvoidancePush, &mAvoidancePush, &shove);
    if (strength > 0.5f) {
        mbAvoidingUnit = 1;
    }
}

f32 cCharacterMovementController::getPushLengthSq() {
    return psLengthSq3(&mAvoidancePush);
}

// a character's controller: takes mProbe.mAim as the heading while its y is low enough, then asks
// for the speed along the heading and a turn towards it, at most the type's turn rate; true when mProbe.mAim points too high
bool cCharacterMovementController::steerToHeading(f32 speed) {
    f32 limit = mpUnit->getTypeData()->mMaxSlope;
    sVector4 direction = mProbe.mAim;
    if (direction.y <= limit + 0.05f) {
        direction.y = 0.0f;
        normaliseNewton(direction);
        psCopyVec4(mHeadingDirection, &direction);
    }
    f32 angle = 0.05f * mathAcosClamped(psDot3(mHeadingDirection, &mpUnit->mForward));
    f32 frame = gFrameTime;
    f32 rate = mpUnit->getTypeData()->mMaxTurnRate;
    f32 frameRate = gFrameRate;
    f32 maxTurn = rate * frame;
    if (maxTurn == 0.0f) {
        maxTurn = 0.1f;
    }
    if (angle > maxTurn) {
        angle = maxTurn;
    }
    if (psDot3BzEarly(mHeadingDirection, &mpUnit->mRight) < 0.0f) {
        angle = -angle;
    }
    sVector4 velocity = psScale4XyFirst(vectorOf(mHeadingDirection), speed);
    characterControllerSetVelocityAndTurn(this, &velocity, angle * frameRate);
    return mProbe.mAim.y > limit;
}

int cCharacterMovementController::hasArrivedAtTarget() {
    return mbNotArrived == 0;
}

// the speed as vecLengthZLate
f32 cCharacterMovementController::getSpeed() {
    return vecLengthZLate(&mDesiredVelocity);
}

void cCharacterMovementController::startJump(int arg, cMovingUnit* value) {
    mbJumping = 1;
    mJumpKind = arg;
    mpDockUnit = value;
    mbJumpAirborne = 0;
}

void cCharacterMovementController::onStopped() {
}

f32 gMaxTurnToVelocity = 0.05235988f;                  // 3 degrees a frame
f32 gMaxTurnToDock = 0.17453292f;                      // 10 degrees a frame
f32 gBodyHeightTolerance = 5.0f;                               // tunable
