// the unit movement controller base
#include "game/net/cMoveFailedMessage.h"
#include "game/sPathObstacleProbe.h"
#include "game/cMovingUnit.h"
#include "game/cDestroyableObject.h"
#include "game/cReflectionManager.h"
#include "game/net/cGame.h"
#include "game/cAnimatedModel.h"
#include "game/cWorld.h"
#include "game/cWaterVehicleBase.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleNetState.h"
// the event type ids this file numbers first (event_ids.h: an inline's id and guard)
s32 gMoveFailedMessageTypeId;
s8 gMoveFailedMessageTypeIdGuard;
#include "game/net/cNetProjectileShotMessage.h"
#include "game/net/cNetWaterVehicleStateMessage.h"
#include "game/net/event_ids.h"
#include "game/net/cOrder.h"
#include "game/net/cNetDamageMessage.h"
#include "game/net/cObjectInReachMessage.h"
#include "game/cAirVehicle.h"
#include "game/cDamagedMessage.h"
#include "game/net/cMissionEndMessage.h"
#include "game/cFollowerList.h"
#include "game/sControlOrder.h"
#include "game/cSceneryCluster.h"
#include "game/cSceneRenderer.h"
#include "game/cTroop.h"
#include "game/collision_tests.h"
#include "game/cPickup.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/cMovementController.h"
#include "game/cPathSearch.h"
#include "game/pathTileGrid.h"
#include "game/cWorldQuadtree.h"
#include "game/cGroundProbe.h"
#include "game/cUnit.h"
#include "game/cPathRequestQueue.h"

extern u32 gGameFrame;                        // the frame counter
extern const f32 kWaterDepthShallow;                  // the depth limits of: ground below the water level
extern const f32 kWaterDepthMedium;
extern const f32 kWaterDepthDeep;

f32 movementScaleToFixed(f32 value) {
    return value * 4096.0f;
}

// a 0.0 constant no function reads
extern const f32 kMovementControllerZero;
__declspec(export) const f32 kMovementControllerZero = 0.0f;

extern "C" {
int unitHasLocalPlayer(cUnit* unit);
int unitFindFirstActionAnswer(cUnit* unit, int, int);
int unitsActTogether(cMovingUnit* unit, cPhysicsObject* object);
int isGroundState__21cAirVehicleControllerFv(sAirMovementControl* controller);
int sprintf(char* buffer, const char* format, ...);
unsigned long strlen(const char* string);
}

static inline f32 differenceOf(f32 b, f32 a) {
    f32 d = b - a;
    return d;
}
static inline f32 wayFraction(f32 length, f32 distance) {
    f32 fraction = length / distance;
    if (differenceOf(fraction, 0.5f) >= 0.0f) {
        return 0.5f;
    }
    return fraction;
}

// a comparison kept as a value (mfcr, extrwi.) before it is tested
static inline bool isPositive(f32 x) {
    return x > 0.0f;
}

// a 16-byte vector assignment as paired singles
static inline void assignVec4(sVector4& dst, const sVector4& src) {
    psCopyVec4(&dst, &src);
}

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, psSqrtNewton(psLengthSq3(&v)));
}

// the query at the origin, then the orders released
inline sOrderFollower::sOrderFollower() : mQuery(gOrigin, 1.0f, 4, 0, 4) {
    orderFollowerReleaseOrders(this);
}

// cGroundProbe()'s body (the id stored twice, mEnd through clearEnd)
static inline void moveProbeBuilt(cGroundProbe* probe) {
    probe->mHit.reset(15);
    probe->mObjectId = gNoObject[0];
    probe->clearEnd();
    probe->mObjectId = gNoObject[0];
    probe->mScale = 1.0f;
    probe->mFlag = 0;
    probe->mpOwner = 0;
    probe->mSurface = -1;
    psCopyVec4HiFirstCut(&probe->mStart, &gOrigin);
    probe->mStart.y = -1.0f;
    psCopyVec4HiFirst(&probe->mAim, &gAxisY);
}

// the members are built in declaration order (the goal state, the probe, the follower with its query, then
// sMoveWatch after mpUnit)
cMovementController::cMovementController(cMovingUnit* unit)
    : mStopDistance(1.0f), mProbe(cGroundProbe::kOutOfLine), mPathTimer((moveProbeBuilt(&mProbe), 0.0f)), mLastDistanceSq(-1.0f), mbHasSteerTarget(0),
      mSteerTarget(gOrigin), mLegIndex(0), mStepAheadMode(2), mStepAheadDistance(0.0f), mpDockUnit(0), mpPassThrough(0), mpUnit(unit) {
    mMoveWatch.mGroundLayer = 0;
    mMoveWatch.mWaterLayer = 0;
    mMoveWatch.mProbedPosition.x = -10000.0f;
    mMoveWatch.mProbedPosition.y = -1.0f;
    mMoveWatch.mProbedPosition.z = 0.0f;
    mMoveWatch.mProbedPosition.w = 1.0f;
    mMoveWatch.mGroundTile.mpTile = 0;
    mMoveWatch.mGroundTile.mSubTile = 0;
    mMoveWatch.mpGroundEdge = 0;
    mGroundProbeResult = 0;
    recordInBoundsPosition();
    moveWatchClearAll(&mMoveWatch);
    moveGoalReset(&mGoal.mMode);
    moveUnitListClear(this);
}

cMovementController::~cMovementController() {
}

// the unit's slot 238 / 239 / 237 (ints)
int cMovementController::getMinWaterDepth() {
    return mpUnit->getPathFindingMinWaterDepth();
}

int cMovementController::getMaxWaterDepth() {
    return mpUnit->getPathFindingMaxWaterDepth();
}

int cMovementController::getMaxGradient() {
    return mpUnit->getPathFindingMaxGradient();
}

void cMovementController::updateTurning() {
}

void cMovementController::resetMovement() {
    mLegIndex = 0;
    mStopDistance = 0.0f;
    moveEndCurrentOrder(this, 1);
    moveWatchClearFlags(&mMoveWatch, -1);
    moveGoalReset(&mGoal.mMode);
    mPathTimer = 0.0f;
}

// goes to state 3 with the arguments, unless it already is
extern "C" void moveSetGoalAndEnterState3(cMovementController* controller, int arg, const sVector4* position, f32 value) {
    if (arg) {
        int state = controller->mGoal.mMode;
        moveGoalSetTarget(&controller->mGoal.mMode, arg, position, value);
        if (state != 3) {
            moveEndCurrentOrder(controller, 1);
            moveWatchClearAll(&controller->mMoveWatch);
            controller->goalChanged();
        }
    }
}

// a goal at a position; 0 when the one it has already serves
int cMovementController::goToPosition(const sVector4* position, int faceDestination, int preferWaypointLinks, int targetObject, int steerMode, f32 value28, f32 value2C, f32, f32 reachDistance) {
    f32 dx = mGoal.mDestination.x - position->x;
    f32 distanceSq = dx * dx + (mGoal.mDestination.z - position->z) * (mGoal.mDestination.z - position->z);
    f32 limit = 0.010000001f;
    if ((u32)moveWatchTestFlags(&mMoveWatch, 0x3D) == 1) {
        limit = 64.0f;
    }
    int farOff = std::fabs(mGoal.mDestination.y - position->y) > 3.0f;
    if (mGoal.mMode != 2 || steerMode != 0 || steerMode != mGoal.mSteerMode || distanceSq > limit || value2C != mGoal.mSpeed || farOff) {
        moveGoalSetGoToPosition(&mGoal.mMode, position, faceDestination, preferWaypointLinks, targetObject, steerMode, value28, value2C);
        mGoal.mReachSq = reachDistance * reachDistance;
        moveWatchClearFlags(&mMoveWatch, -1);
        mStepAheadDistance = 0.0f;
        goalChanged();
        return 1;
    }
    resumeGoalMode();
    mGoal.mReachSq = reachDistance * reachDistance;
    return 0;
}

extern "C" void moveGoToOwnPositionZMinus10(cMovementController* controller) {
    sVector4 position = controller->mpUnit->mPosition;
    position.z -= 10.0f;
    f32 radius = controller->mpUnit->getForwardSpeed();
    moveGoalSetGoToPosition(&controller->mGoal.mMode, &position, 1, 0, 0, 0, 4.0f, radius);
    moveWatchClearFlags(&controller->mMoveWatch, -1);
    controller->mStepAheadDistance = 0.0f;
    controller->goalChanged();
    moveQueryTravelFromOwnPosition(controller);
}

void cMovementController::turnTowardsPosition(const sVector4* position) {
    stop();
    moveGoalSetTurnTowards(&mGoal.mMode, &mpUnit->mPosition, position);
    goalChanged();
}

extern "C" void moveSetPlacement(cMovementController* controller, const sMatrix* placement) {
    moveGoalSetMode0(&controller->mGoal.mMode);
    controller->setUnitPlacement(placement);
}

void cMovementController::setUnitPlacement(const sMatrix* placement) {
    mpUnit->setPlacement(placement);
}

int cMovementController::hasReachedFinalGoal() {
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mDestination);
    flat.y = 0.0f;
    f32 radius = mGoal.mStopRadius;
    return psLengthSq3(&flat) <= radius * radius;
}

int cMovementController::hasReachedGoal() {
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mCurrentTarget);
    flat.y = 0.0f;
    f32 radius = mGoal.mStopRadius;
    mLastDistanceSq = psLengthSq3(&flat);
    return mLastDistanceSq <= radius * radius;
}

int cMovementController::hasReachedGoalWithSize() {
    sVector4 flat = psSub3Pairs(mpUnit->mPosition, mGoal.mCurrentTarget);
    flat.y = 0.0f;
    mLastDistanceSq = psLengthSq3(&flat);
    cAnimatedModel* model = mpUnit->getModel();
    f32 reach = mGoal.mStopRadius + model->mBoundingRadius;
    return mLastDistanceSq <= reach * reach;
}

extern "C" int moveIsObjectPickable(const cMovementController* controller) {
    if (controller->mProbe.mObjectId != gNoObject[0]) {
        const cObjectId* id = reinterpret_cast<const cObjectId*>(&controller->mProbe.mObjectId);      // one word
        cObjectHeader* header = cReflectionManager::get().findObject(*id);
        cDestroyableObject* object = header ? static_cast<cDestroyableObject*>(header) : 0;
        if (object->isKindOf(&cDestroyableObject::sClass) && (object->mPickFlags & 1)) {
            return 1;
        }
    }
    return 0;
}

// the controller's current order
extern "C" sControlOrder* moveGetCurrentOrder(cMovementController* controller) {
    if (controller->mOrderFollower.mCurrent > -1) {
        return controller->mOrderFollower.mpOrders[controller->mOrderFollower.mCurrent];
    }
    return 0;
}

extern "C" int moveIsCurrentOrderTravel(cMovementController* controller) {
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (order) {
        return order->mKind == 2;
    }
    return 0;
}

extern "C" void moveEndCurrentOrder(cMovementController* controller, int arg) {
    if (arg) {
        sControlOrder* order = controller->mOrderFollower.mCurrent > -1 ? controller->mOrderFollower.mpOrders[controller->mOrderFollower.mCurrent] : 0;
        if (order) {
            orderFollowerFlagKind2Order(&controller->mOrderFollower);
        }
        if (!controller->isJumping()) {
            moveGoalSetModeFromTarget(&controller->mGoal.mMode);
        }
    } else {
        orderFollowerReleaseOrders(&controller->mOrderFollower);
        controller->resetPathProgress();
    }
}

// the travel order's last leg (path type 3)
static inline int isFinalLeg(sControlOrder* order) {
    int result = 0;
    if (order->mKind == 2) {
        if (order->mPath.mType == 3) {
            result = 1;
        }
    }
    return result;
}

// the unit's travel query from its position to the position, kept in the follower with the ground costs clamped by its order list
extern "C" void moveQueryTravelToPosition(cMovementController* controller, const sVector4* position, s8 a, s8 b, s8 c) {
    cMovingUnit* unit = controller->mpUnit;
    if (!(unit->mFlags & 0x100000)) {
        if (unit->State) {
            if (unit->mOrderLink.mpFollowers) {
                cFollowerList* list = unit->mOrderLink.mpFollowers;
                a = a > list->mMinWaterDepth ? a : list->mMinWaterDepth;
                b = b < list->mMaxWaterDepth ? b : list->mMaxWaterDepth;
                c = c < list->mMaxGradient ? c : list->mMaxGradient;
            }
            cPathWorldQuery query(unit->mPosition, *position, unit->getCollisionModel()->mpResource->mSize, c, a, b);
            sTileRef cell = controller->mMoveWatch.mGroundTile;
            query.mStartTile = cell;
            query.mpStartEdge = reinterpret_cast<sPathGraphEdge*>(controller->mMoveWatch.mpGroundEdge);
            sMoveGoal* goal = &controller->mGoal;
            if (goal->mbPreferWaypointLinks) {
                query.mbPreferWaypointLinks = 1;
            }
            if (unit->isKindOf(&cCharacter::sClass)) {
                if (terrainGetWaterDepthClass(gTileGrid, &query.mStart)) {
                    querySetWaterMode(&query, 1);
                } else {
                    f32 reach = unit->getMaxTimeInWater();
                    f32 scale = unit->getSwimSpeed();
                    query.mMaxWaterRunDistance = scale * reach;
                    if (goal->mpTargetObject && reinterpret_cast<cUnit*>(goal->mpTargetObject)->isKindOf(&cCharacter::sClass)
                        && isPositive(reinterpret_cast<cCharacter*>(goal->mpTargetObject)->mTimeInWater)) {
                        querySetWaterMode(&query, 1);
                    } else {
                        querySetWaterMode(&query, 2);
                    }
                }
            } else {
                query.mbAllowBlockedByObject = 1;
            }
            if (!pathWorldTestTileFlag4(gGame.mpPathWorld, &unit->mPosition) || unitIgnoresBounds(unit)) {
                query.mbIgnoreBounds = 1;
            }
            bool hasGroundQuery = unit->getInfo()->mIgnoreNogo != 0;
            if (hasGroundQuery) {
                query.mbIgnoreNogo = 1;
            }
            query.mReachSq = controller->mGoal.mReachSq;
            int mode = 0;
            if (unitHasLocalPlayer(unit) && unitFindFirstActionAnswer(unit, 0, 0) == 2) {
                mode = 20;
            } else if ((unit->getCollisionModel()->mFlags & 0x3C) && unit->mUpdateLod < 2) {
                mode = 10;
            }
            orderFollowerCopyQuery(&controller->mOrderFollower, &query, mode);
        }
    }
}

// the follower's query from the unit's own position
extern "C" void moveQueryTravelFromOwnPosition(cMovementController* controller) {
    cMovingUnit* unit = controller->mpUnit;
    if (unit->mFlags & 0x100000) {
        return;
    }
    moveEndCurrentOrder(controller, 1);
    int maxWaterDepth = controller->getMaxWaterDepth();
    int minWaterDepth = controller->getMinWaterDepth();
    int maxGradient = controller->getMaxGradient();
    cPathWorldQuery query(unit->mPosition, unit->getCollisionModel()->mpResource->mSize, maxGradient, minWaterDepth, maxWaterDepth);
    query.mbNoDestination = 1;
    orderFollowerCopyQuery(&controller->mOrderFollower, &query, 0);
}

// returns 1 while the order goes on
extern "C" int moveRequeryTravelToAim(cMovementController* controller, const sVector4* position, const sVector4* aim, u8 arg1, u8 arg2, u8 arg3) {
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (order) {
        sVector4 goalOff = psSub3Fn<sVector4>(order->mQuery.mRequestedEnd, *aim);
        goalOff.y = 0.0f;
        f32 goalLengthSq = psLengthSq3(&goalOff);
        sVector4 toAim = psSub3XyStoredPairs(*aim, *position);
        toAim.y = 0.0f;
        f32 aimLengthSq = vecLengthSq(&toAim);
        f32 limit = 4.0f;
        f32 aimDistance = fastSqrtAssigned(aimLengthSq);
        f32 slack = 0.25f * aimDistance;
        limit += slack;
        if (goalLengthSq > limit) {
            moveQueryTravelToPosition(controller, aim, arg1, arg2, arg3);
        }
    }
    order = moveGetCurrentOrder(controller);
    if (order) {
        if (order->mKind == 2) {
            int finalLeg = 0;
            if (order->mKind == 2) {
                if (order->mPath.mType == 3) {
                    finalLeg = 1;
                }
            }
            if (!finalLeg) {
                return 1;
            }
        }
        return 0;
    }
    sVector4 off;
    psCopyVec4(&off, &psSub3Pairs(*position, *aim));
    f32 reachSq = 1.0f;
    if (psLengthSq3(&off) > reachSq) {
        moveQueryTravelToPosition(controller, aim, arg1, arg2, arg3);
    }
    return 0;
}

int cMovementController::getNextPathPosition(sVector4* position) {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (order && order->mKind == 2) {
        if (isFinalLeg(order)) {
            moveEndCurrentOrder(this, 1);
            return 0;
        }
        cMovingUnit* unit = mpUnit;
        f32 reach = unit->mpModel->mBoundingRadius;
        mLegIndex = orderSelectNextLeg(order, mLegIndex, &unit->mPosition, reach * reach, 0.0f);
        orderGetPathPosition(order, position, mLegIndex, 0, 0);
        return 1;
    }
    return 0;
}

// the shape whose bounding sphere the world's sphere query reports
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

// the controller of a moving unit (its slot 162)
static inline cMovementController* controllerOf(cMovingUnit* unit) {
    return reinterpret_cast<cMovementController*>(unit->getMoveController());
}

// the overlap test is the sphere-against-sphere distance (psDistSq3BFirst, as cCharacterMovementController::onMoveQueryHit), the radii summed in place
// used by moveAdvanceSphereRecordAlongWay, moveProbeStepAhead and; the record is the query's sphere, its first word the unit that moves
extern "C" bool sphereQueryCountPathObstacles(sVector4* sphere, void* user) {
    sPathObstacleProbe* record = static_cast<sPathObstacleProbe*>(user);
    cMovingUnit* unit = static_cast<cMovingUnit*>(record->mpObject);
    cPhysicsObject* object = shapeOfSphere(sphere)->mpOwner;
    if (controllerOf(unit)->mpPassThrough == reinterpret_cast<cMovingUnit*>(object)) {
        return true;
    }
    if (object->isKindOf(&cCharacter::sClass) == 1) {
        return true;
    }
    if (object->isKindOf(&cUnit::sClass) && unitsActTogether(unit, object)) {
        return true;
    }
    u32 flags = shapeOfSphere(sphere)->mFlags;
    if (flags & 0x8) {
        return true;
    }
    if (flags & 0x400000) {
        return true;
    }
    if (object->isKindOf(&cDestroyableObject::sClass) && (static_cast<cDestroyableObject*>(static_cast<cReflect*>(object))->mPickFlags & 0x800)) {
        return true;
    }
    if (object->isKindOf(&cPickup::sClass)) {
        return true;
    }
    if (object->isKindOf(&cAirVehicle::sClass) && !isGroundState__21cAirVehicleControllerFv(reinterpret_cast<cOrderUnit*>(object)->getAirController())) {
        return true;
    }
    if (static_cast<cObjectHeader*>(static_cast<cReflect*>(object))->mId != static_cast<cObjectHeader*>(static_cast<cReflect*>(record->mpObject))->mId) {
        f32 extent = 0.0f;
        int hit = 0;
        cWorldObject* world = reinterpret_cast<cWorldObject*>(object);
        if (object->isKindOf(&cSceneryCluster::sClass)) {
            sVector4 probe = record->mPosition;
            if (reinterpret_cast<sSphereTest*>(world->getHitTestInterface())->touchesSphere(&probe, sphere)) {
                hit = 1;
            }
        } else {
            if (reinterpret_cast<sSphereTest*>(world->getHitTestInterface())->touchesSphere(&record->mPosition, sphere)) {
                hit = 1;
            }
        }
        if (hit) {
            sVector4 goal;
            psCopyVec4(&goal, &controllerOf(unit)->mGoal.mCurrentTarget);
            goal.w = controllerOf(unit)->mGoal.mStopRadius;
            cPhysicsObject* body = reinterpret_cast<cPhysicsObject*>(object->getBody());
            const sVector4& bodySphere = body->getModel()->mSphere;
            goal.y = bodySphere.y;
            f32 distanceSq = psDistSq3BFirst(&goal, &bodySphere);
            f32 reach = goal.w + bodySphere.w;
            f32 reachSq = reach * reach;
            bool touching = distanceSq < reachSq;
            if (touching) {
                moveWatchSetFlags(&controllerOf(unit)->mMoveWatch, 0x800);
            }
            if (unit->isKindOf(&cSurfaceVehicle::sClass) && object->isKindOf(&cSurfaceVehicle::sClass)) {
                if (record->mPosition.w - psSqrtNewton(extent) < 2.0f) {
                    return true;
                }
            }
            record->mObstacleCount++;
        }
    }
    return true;
}

int cMovementController::getLegDirections(u16 leg, f32* before, f32* after) {
    sControlOrder* order = moveGetCurrentOrder(this);
    if (!order || !isTravelOrder(order) || order->mPath.mCount == 1) {
        return 0;
    }
    orderGetLegDirections(order, &mpUnit->mPosition, leg, before, after);
    return 1;
}

// one step along the way to the target: the length goes to *step (at most limit) and on to *travelled, the position moves
// by it along the direction on the ground; 0 when the unit is closer than radius (or at the order's end)
extern "C" int moveStepAlongWayToTarget(cMovementController* controller, f32 radius, f32 limit, f32* step, f32* travelled, int onOrder, sControlOrder* order, u16* index, sVector4* position, const sVector4* target) {
    int result = 1;
    if (onOrder) {
        *step = orderWalkAlongPath(order, position, index, 0, limit);
        *travelled += *step;
    } else {
        sVector4 diff = psSub3Pairs(*target, *position);
        *step = fastSqrtAssigned(lengthSqXZ(diff));
        if (*step < 0.01f) {
            *step = 0.0f;
        } else {
            if (*step < radius * radius) {
                result = 0;
            }
            if (*step > limit) {
                *step = limit;
            }
            diff.y = 0.0f;
            normalise(diff);
            position->x = *step * diff.x + position->x;
            position->z = *step * diff.z + position->z;
            *travelled += *step;
        }
    }
    return result;
}

// moves the sphere record along the unit's way to its aim in steps of a fraction of the way (at most half), while the
// record still reports a shape (mObstacleCount != 0), i.e. until a step meets no shape; the aim is where the step ended
extern "C" int moveAdvanceSphereRecordAlongWay(cMovementController* controller, sPathObstacleProbe* record, sControlOrder*, f32 length, f32 radius) {
    sVector4 target = controller->mGoal.mCurrentTarget;
    sVector4 position;
    psCopyVec4(&position, &controller->mpUnit->mPosition);
    sVector4 diff = psSub3Pairs(position, target);
    diff.y = 0.0f;
    f32 distance = fastSqrtAssigned(psLengthSq3(&diff));
    f32 travelled = 0.0f;
    if (travelled != distance) {
        f32 fraction = wayFraction(length, distance);
        psScaleVec4PairsOwnInPlace(diff, fraction);
        while (travelled < 1.0f && record->mObstacleCount != 0) {
            travelled += fraction;
            psAddVec3(&target, &target, &diff);
            psCopyVec4(&record->mPosition, &target);
            sphereRecordSnapToGround(record);
            record->mPosition.w = radius;
            u32 mask = controller->mpUnit->getTouchShapeMask();
            record->mObstacleCount = 0;
            worldQuerySphere(gWorld, &record->mPosition, mask & ~0x104, sphereQueryCountPathObstacles, record, 3);
        }
        if (record->mObstacleCount) {
            psCopyVec4HiFirst(&controller->mGoal.mCurrentTarget, &target);
            moveEndCurrentOrder(controller, 1);
            return 0;
        }
        psCopyVec4HiFirst(&controller->mGoal.mCurrentTarget, &target);
        moveEndCurrentOrder(controller, 1);
    } else {
        return 0;
    }
    return 1;
}

// an order's kind read as isTravelOrder reads it
static inline int orderKind(const sControlOrder* order) { return order->mKind; }

// the unit steps ahead along its order (or to the controller's aim) and asks the world whether a shape is in the way
extern "C" int moveProbeStepAhead(cMovementController* controller, f32 radius) {
    if (controller->mStepAheadMode == 0) {
        return 0;
    }
    if ((u32)moveIsObjectPickable(controller) == 1) {
        return 0;
    }
    f32 period = controller->mpUnit->isKindOf(&cCharacter::sClass) ? 16.0f : 24.0f;
    if (controller->mStepAheadDistance < period) {
        controller->mStepAheadDistance += 0.5f;
    } else {
        controller->mStepAheadDistance = 0.0f;
    }
    u16 index = controller->mLegIndex;
    int onOrder = 0;
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (order) {
        if (!isTravelOrder(order)) {
            return 0;
        }
        if (orderKind(order) == 2 && order->mPath.mCount >= 2) {    // the kind isTravelOrder reads
            onOrder = 1;
        }
    }
    sVector4 position = controller->mpUnit->mPosition;
    f32 travelled = 0.0f;
    f32 step = 0.0f;
    if (!moveStepAlongWayToTarget(controller, radius, controller->mStepAheadDistance, &step, &travelled, onOrder, order, &index, &position, &controller->mGoal.mCurrentTarget)) {
        return 0;
    }
    sPathObstacleProbe record;
    sphereRecordInit(&record, controller->mpUnit, &position, radius);
    moveWatchClearFlags(&controller->mMoveWatch, 0x800);
    u32 mask = controller->mpUnit->getTouchShapeMask();
    worldQuerySphere(gWorld, &record.mPosition, mask & ~0x104, sphereQueryCountPathObstacles, &record, 3);
    if (record.mObstacleCount) {
        if (moveWatchGetFlags(&controller->mMoveWatch) & 0x800) {
            moveAdvanceSphereRecordAlongWay(controller, &record, order, 2.0f, radius);
        } else {
            moveEndCurrentOrder(controller, 1);
            return 0;
        }
    }
    return 0;
}

// walks the unit's order path ahead in steps of the radius (at most 10 steps and maxDistance along it); gives the first
// position that is out of sight and clear of shapes (1), or 0 when a step fails or none is found
extern "C" int moveFindClearPositionAlongOrder(cMovementController* controller, sVector4* position, f32 radius, f32 maxDistance) {
    u16 index = controller->mLegIndex;
    sControlOrder* order = moveGetCurrentOrder(controller);
    if (order) {
        if (order->mKind != 2) {
            return 0;
        }
        if (!(order->mKind == 2 && order->mPath.mCount >= 2)) {     // the inlined onOrder test of moveProbeStepAhead
            return 0;
        }
    } else {
        return 0;
    }
    psCopyVec4(position, &controller->mpUnit->mPosition);
    f32 travelled = 0.0f;
    f32 step = 0.0f;
    for (u32 i = 0; (f32)i < 10.0f && travelled < maxDistance && index < order->mPath.mCount; i++) {
        if (!moveStepAlongWayToTarget(controller, radius, radius, &step, &travelled, 1, order, &index, position, &controller->mGoal.mCurrentTarget)) {
            return 0;
        }
        if (!isSphereVisible(position, 1, radius)) {
            sPathObstacleProbe record;
            sphereRecordInit(&record, controller->mpUnit, position, radius);
            moveWatchClearFlags(&controller->mMoveWatch, 0x800);
            u32 mask = controller->mpUnit->getTouchShapeMask();
            worldQuerySphere(gWorld, &record.mPosition, mask & ~0x104, sphereQueryCountPathObstacles, &record, 3);
            if (record.mObstacleCount == 0) {
                return 1;
            }
        }
    }
    return 0;
}

// the unit works every frame, or every second / third by its mode
extern "C" int moveIsUpdateFrame(cMovementController* controller) {
    if (controller->isJumping()) {
        return 1;
    }
    int period;
    switch (controller->mpUnit->mUpdateLod) {
    case 1:
        period = 2;
        break;
    case 2:
        period = 3;
        break;
    case 0:
    default:
        return 1;
    }
    return gGameFrame % period == 0;
}

// the unit's slide into the other object: bisects between the unit's position and its last free place (mLastFreePosition) for ten
// steps while the shapes touch, then leaves the unit at the last free place with the direction it was blocked along in mBlockedDirection
void cMovementController::resolveContact(cPhysicsObject* unit, cPhysicsObject* other, int, sContact* contact) {
    sMatrix* matrix = &unit->getBody()->mMatrix;
    sVector4& position = matrix->mRow[3];
    sVector4 diff;
    sVector4 start = position;
    sVector4 blocked = position;
    sVector4 free = unit->mLastFreePosition;
    int touching = 1;
    u32 i = 0;
    if (!other->isKindOf(&cWorldObject::sClass)) {
        return;
    }
    if (!other->getModel() || !other->getModel()->mSolid) {
        return;
    }
    do {
        if (touching) {
            psCopyVec4(&blocked, &position);
            assignVec4(diff, psSub3Pairs(free, position));
        } else {
            psCopyVec4(&free, &position);
            assignVec4(diff, psSub3Pairs(blocked, position));
        }
        f32 lengthSq = psLengthSq3(&diff);
        if (!(lengthSq > 1.0f || (touching && lengthSq > 0.001f))) {
            break;
        }
        psAddVec3(&position, &position, &psScale4XyFirst(diff, 0.5f));
        worldPlaceModel(gWorld, reinterpret_cast<cAnimatedModel*>(unit->mpShape), matrix->mRow, 1);
        reinterpret_cast<cAnimatedModel*>(unit->mpShape)->placeJoints();
        int isCluster = other->isKindOf(&cSceneryCluster::sClass);
        touching = collisionShapeVsShape(unit->mpShape, contact, other->getModel(), isCluster);
        i++;
    } while (i < 10);
    if (touching) {
        sVector4 pushed = psScale4XyFirst(psSub3Pairs(start, unit->mLastFreePosition), 6.0f);
        assignVec4(position, psAdd3(start, pushed));
        position.w = 1.0f;
        worldPlaceModel(gWorld, reinterpret_cast<cAnimatedModel*>(unit->mpShape), matrix->mRow, 1);
        reinterpret_cast<cAnimatedModel*>(unit->mpShape)->placeJoints();
        int isCluster = other->isKindOf(&cSceneryCluster::sClass);
        if (collisionShapeVsShape(unit->mpShape, contact, other->getModel(), isCluster)) {
            psCopyVec4(&free, &unit->mLastFreePosition);
        } else {
            psCopyVec4(&free, &start);
        }
    }
    psCopyVec4(&position, &free);
    assignVec4(unit->mBlockedDirection, psSub3Pairs(blocked, free));
    f32 lengthSq = vecLengthSq(&unit->mBlockedDirection);
    if (lengthSq) {
        f32 length = squareRoot(lengthSq);
        psScaleVec4(&unit->mBlockedDirection, &unit->mBlockedDirection, unit->mpShape->mpBody->mSize / length);
        psAddVec3(&unit->mBlockedDirection, &unit->mBlockedDirection, &position);
    }
}

void cMovementController::resumeGoalMode() {
    if (mpUnit->mpPlayer == 0) {
        moveGoalSetModeFromTarget(&mGoal.mMode);
    }
}

void cMovementController::stop() {
    moveEndCurrentOrder(this, 0);
    stopMotion();
}

void cMovementController::endOrder() {
    moveEndCurrentOrder(this, 0);
}

// the position through the unit's placement matrix, as cCharacterMovementController::followOrderPath
extern "C" void moveRequeryTravel(cMovementController* controller) {
    int blocked = moveWatchTestFlags(&controller->mMoveWatch, 0x3D);
    if (controller->hasReachedGoal() == 0 && blocked == 0 && controller->mGoal.mSpeed > 0.0f && !(controller->mpUnit->mFlags & 0x100000)) {
        sControlOrder* order = moveGetCurrentOrder(controller);
        moveProbeStepAhead(controller, controller->mpUnit->getModel()->mBoundingRadius);
        controller->mbHasSteerTarget = 0;
        const sMatrix& placement = *reinterpret_cast<const sMatrix*>(&controller->mpUnit->mRight);
        if (moveRequeryTravelToAim(controller, &placement.mRow[3], &controller->mGoal.mCurrentTarget, controller->getMinWaterDepth(), controller->getMaxWaterDepth(), controller->getMaxGradient())) {
            if (order) {
                if (isTravelOrder(order)) {
                    controller->mbHasSteerTarget = controller->getNextPathPosition(&controller->mSteerTarget);
                }
            }
        }
    }
}

// the callback of the move query: lets the mover's controller see each shape it touches
extern "C" bool moveQueryHitCallback(sVector4* hitSphere, void* user) {
    cMovingUnit* owner;
    sContactRecord* query;
    cMovingUnit* mover;
    cMovementController* controller;
    owner = static_cast<cMovingUnit*>(static_cast<cEntity*>(shapeOfSphere(hitSphere)->mpOwner));
    query = static_cast<sContactRecord*>(user);
    mover = query->mpUnit;
    if (mover && owner && mover != owner && !(owner->mFlags & 0x1000)) {
        controller = reinterpret_cast<cMovementController*>(mover->getMoveController());
        if (owner == mover->mpExitedCarrier) {
            return true;
        }
        if (owner == controller->mpDockUnit && controller->isJumping() && mover->mVelocity.y < 0.0f) {
            return true;
        }
        controller->onMoveQueryHit(hitSphere, query);
    }
    return true;
}

extern "C" void moveUnitListAppend(cMovementController* controller, cMovingUnit* other) {
    if (controller->mTouchedCount < 6) {
        controller->mpTouchedUnits[controller->mTouchedCount] = other;
        controller->mTouchedCount++;
    }
}

extern "C" void moveUnitListClear(cMovementController* controller) {
    controller->mTouchedCount = 0;
    for (int i = 0; i < 6; i++) {
        controller->mpTouchedUnits[i] = 0;
    }
}

void cMovementController::resetPathProgress() {
    mLegIndex = 0;
    mbHasSteerTarget = 0;
}

// x from the range inLow..inHigh onto outLow..outHigh, held inside the output range when clamp is set
extern "C" f32 mathRemapRange(int clamp, f32 x, f32 inLow, f32 inHigh, f32 outLow, f32 outHigh) {
    f32 t = (x - inLow) / (inHigh - inLow);
    t = t * (outHigh - outLow) + outLow;
    if (clamp) {
        if (outLow < outHigh) {
            t = t <= outHigh ? t : outHigh;
            t = t >= outLow ? t : outLow;
        } else {
            t = t <= outLow ? t : outLow;
            t = t >= outHigh ? t : outHigh;
        }
    }
    return t;
}

// reach is not read; flag bits: 0x100 the slope is steeper than the controller's reach (slot 20),
// 0x200 the ground's depth under the water or its tile does not suit the unit, 0x400 a kind 1 tile when the unit's info has no word for it
// (a hit in the world's picking gives 0); the ground height goes to *height (-1 when there is none)
extern "C" u32 moveProbeTerrainFlags(cMovementController* controller, f32 x, f32 z, f32 reach, f32* height) {
    u32 flags = 0;
    f32 xz[2];
    xz[0] = x;
    xz[1] = z;
    if (height) {
        *height = -1.0f;
    }
    if (!pickEntity(xz)) {
        cProbeHit hit;
        worldProbeTerrainAt(gWorld, xz, &hit);
        if (hit.isHit()) {
            f32 normalY = hit.mNormal.y;
            u32 tileKind = pathWorldTestTileFlag2(gGame.mpPathWorld, &hit.mPosition);
            if (normalY < controller->getMinSlopeNormalY()) {
                flags |= 0x100;
            }
            f32 depth = gWorld->mWaterLevel - hit.mPosition.y;
            int kind;
            if (depth < kWaterDepthShallow) {
                kind = 0;
            } else if (depth < kWaterDepthMedium) {
                kind = 1;
            } else if (depth < kWaterDepthDeep) {
                kind = 2;
            } else {
                kind = 3;
            }
            if (kind < controller->getMinWaterDepth() || kind > controller->getMaxWaterDepth()) {
                flags |= 0x200;
            } else if (controller->mpUnit->isKindOf(&cTroop::sClass) && kind != 0) {
                sTileRef tile;                    // copied member by member: the two flag bits merge into tile's halfword (rlwimi)
                sTileRef found = pathGridGetTileAtPosition(gTileGrid, &hit.mPosition);
                tile.mpTile = found.mpTile;
                tile.mSubTile = found.mSubTile;
                if (tile.mpTile) {
                    if (!(static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags & kTileFordMasks[tile.mSubTile])) {
                        flags |= 0x200;
                    }
                }
            }
            if (tileKind == 1) {
                bool hasWord = controller->mpUnit->getInfo()->mIgnoreNogo != 0;
                if (!hasWord) {
                    flags |= 0x400;
                }
            }
            if (height) {
                *height = hit.mPosition.y;
            }
        }
    }
    return flags;
}

int cMovementController::recordInBoundsPosition() {
    if (pathWorldTestTileFlag4(gGame.mpPathWorld, &mpUnit->mPosition)) {
        psCopyVec4(&mMoveWatch.mInBoundsPosition, &mpUnit->mPosition);
        return 1;
    }
    return 0;
}

extern "C" void moveGoalReset(int* state) {
    sMoveGoal* goal = reinterpret_cast<sMoveGoal*>(state);
    goal->mMode = 0;
    psCopyVec4(&goal->mDestination, &gOrigin);
    psCopyVec4(&goal->mCurrentTarget, &gOrigin);
    goal->mStopRadius = 0.0f;
    goal->mSpeed = 0.0f;
    goal->mbFaceDestination = 0;
    goal->mTarget = 0;
    psCopyVec4(&goal->mTargetPosition, &gOrigin);
    goal->mbFacePending = 0;
    psCopyVec4(&goal->mFacePosition, &gOrigin);
    goal->mSteerMode = 0;
    goal->mpTargetObject = 0;
    goal->mReachSq = 0.0f;
}

// mode 2, go to a position
extern "C" void moveGoalSetGoToPosition(int* state, const sVector4* position, int flag30, int flag54, int targetObject, int steerMode, f32 value28, f32 value2C) {
    sMoveGoal* goal = reinterpret_cast<sMoveGoal*>(state);
    moveGoalReset(state);
    goal->mMode = 2;
    psCopyVec4(&goal->mDestination, position);
    psCopyVec4(&goal->mCurrentTarget, position);
    goal->mStopRadius = value28;
    goal->mSpeed = value2C;
    goal->mbFaceDestination = flag30;
    goal->mbPreferWaypointLinks = flag54;
    goal->mSteerMode = steerMode;
    goal->mpTargetObject = targetObject;
    goal->mReachSq = 0.0f;
}

// mode 4, turn towards a position
extern "C" void moveGoalSetTurnTowards(int* state, const sVector4* from, const sVector4* to) {
    sMoveGoal* goal = reinterpret_cast<sMoveGoal*>(state);
    moveGoalReset(state);
    goal->mMode = 4;
    goal->mSpeed = 0.0f;
    goal->mbFaceDestination = 1;
    psCopyVec4(&goal->mDestination, to);
    psCopyVec4(&goal->mCurrentTarget, to);
    goal->mStopRadius = 0.5f;
}

// mode 3
extern "C" void moveGoalSetTarget(int* state, int arg, const sVector4* position, f32 value) {
    sMoveGoal* goal = reinterpret_cast<sMoveGoal*>(state);
    moveGoalReset(state);
    goal->mSpeed = value;
    goal->mMode = 3;
    goal->mTarget = arg;
    psCopyVec4(&goal->mTargetPosition, position);
}

extern "C" void moveGoalSetMode1(int* state) {
    *state = 1;
}

extern "C" void moveGoalSetMode0(int* state) {
    *state = 0;
}

// mode 3 when there is a target, else 2
extern "C" void moveGoalSetModeFromTarget(int* state) {
    sMoveGoal* goal = reinterpret_cast<sMoveGoal*>(state);
    if (goal->mTarget) {
        goal->mMode = 3;
    } else {
        goal->mMode = 2;
    }
}

// builds a record from an object, a position and a value
extern "C" sPathObstacleProbe* sphereRecordInit(sPathObstacleProbe* record, void* object, const sVector4* position, f32 value) {
    record->mpObject = object;
    record->mObstacleCount = 0;
    psCopyVec4(&record->mPosition, position);
    sphereRecordSnapToGround(record);
    record->mPosition.w = value;
    return record;
}

// the record's height: the ground under its position, at least the water level
extern "C" void sphereRecordSnapToGround(sPathObstacleProbe* record) {
    f32 waterLevel = gWorld->mWaterLevel;
    cGroundProbe probe;
    psCopyVec4Pairs(probe.mStart, &record->mPosition);
    probe.trace(static_cast<cWorldObject*>(record->mpObject));
    f32 height = probe.mStart.y;
    f32 d = height - waterLevel;
    record->mPosition.y = d >= 0.0f ? height : waterLevel;
}

sMoveWatch::sMoveWatch() {
    mFlags = 0;
    mStopFrames = 0;
    mLastPosition = gOrigin;
    mAccumulated = 0.0f;
    mFramesLeft = 0;
    mStepCount0 = 0;
    mStepCount1 = 0;
    mStepCount2 = 0;
    mStuckTime = 0.0f;
    mObstacleContactCount = 0;
    mVehicleContactCount = 0;
    mFramesSinceContact = 0;
}

sMoveWatch::~sMoveWatch() {
}

extern "C" void moveWatchClearAll(sMoveWatch* block) {
    block->mFlags = 0;
    block->mStopFrames = 0;
    psCopyVec4(&block->mLastPosition, &gOrigin);
    block->mObstacleContactCount = 0;
    block->mVehicleContactCount = 0;
    block->mFramesLeft = 0;
    block->mAccumulated = 0.0f;
    block->mStepCount0 = 0;
    block->mStepCount1 = 0;
    block->mStepCount2 = 0;
    block->mStuckTime = 0.0f;
    block->mFramesSinceContact = 0;
}

extern "C" u32 moveWatchGetFlags(sMoveWatch* block) {
    return block->mFlags;
}

extern "C" void moveWatchSetFlags(sMoveWatch* block, u32 mask) {
    block->mFlags |= mask;
}

extern "C" void moveWatchClearFlags(sMoveWatch* block, u32 mask) {
    block->mFlags &= ~mask;
}

extern "C" int moveWatchTestFlags(sMoveWatch* block, int id) {
    return (block->mFlags & id) != 0;
}

// (the out-of-line copy)
inline void cMoveFailedMessage::dispatch(void* queue) {
    msgQueueDispatch(queue, this, getEventTypeId(gMoveFailedMessageTypeIdGuard, gMoveFailedMessageTypeId));
}

// the stop watch of the unit's move: the flag 1 is set when the order is at its last leg; the unit's step since the last
// call (squared) above the limit restarts the frame counts; mStopFrames counts the frames flag 0x3D is up (the debug text is built, never
// shown); past 30 of them with flag 1 the move is dropped: flags 0x20000 set, 0xFFFF cleared, the controller reset, the unit's
// network queue told (cMoveFailedMessage)
extern "C" int moveWatchUpdate(sMoveWatch* block, cMovementController* controller) {
    if (!moveWatchTestFlags(block, 1)) {
        sControlOrder* order = moveGetCurrentOrder(controller);
        if (order) {
            if (isFinalLeg(order)) {
                moveWatchSetFlags(block, 1);
            }
        }
    }
    sVector4 position = controller->mpUnit->mPosition;
    f32 limit = controller->mpUnit->isKindOf(&cCharacter::sClass) ? 0.05f : 0.2f;
    sVector4 above;
    sVector4 moved = psSub3Pairs(position, block->mLastPosition);
    if (psLengthSq3(&moved) > limit * limit) {
        moveWatchClearCounters(block);
    }
    psCopyVec4(&block->mLastPosition, &position);
    char text[256] = "Frame counts";
    if ((u32)moveWatchTestFlags(block, 0x3D) == 1) {
        block->mStopFrames++;
        sprintf(text + strlen(text), ",Cond.StopMov %d", block->mStopFrames);
    } else {
        block->mStopFrames = 0;
    }
    cMovingUnit* unit = controller->mpUnit;
    above = unit->mPosition;
    above.y += 1.0f;
    if ((u32)block->mStopFrames > 30 && moveWatchTestFlags(block, 1)) {
        moveWatchSetFlags(block, 0x20000);
        moveWatchClearFlags(block, 0xFFFF);
        block->mStopFrames = 0;
        moveEndCurrentOrder(controller, 1);
        cMovingUnit* owner = controller->mpUnit;
        cMoveFailedMessage message;
        message.dispatch(&static_cast<cMsgQueue&>(*owner));
        return 1;
    }
    return 0;
}

// the next step of the 2, 0, 1 cycle (one counter each); 3 when all are used up
extern "C" int moveWatchNextStep(sMoveWatch* block) {
    if (block->mStepCount2 < 2) {
        block->mStepCount2++;
        return 2;
    }
    if (block->mStepCount0 < 5) {
        block->mStepCount0++;
        return 0;
    }
    if (block->mStepCount1 < 2) {
        block->mStepCount1++;
        return 1;
    }
    block->mStepCount0 = 0;
    block->mStepCount1 = 0;
    block->mStepCount2 = 0;
    return 3;
}

// counts frames; the two input flags of the unit's physics controller raise the counters by 3 and reset the frame count
extern "C" void moveWatchCountFrames(sMoveWatch* block, cMovingUnit* unit) {
    cSurfaceVehiclePhysics* physics = unit->getPhysicsController();
    block->mFramesSinceContact++;
    if (physics->mFlagB0) {
        block->mFramesSinceContact = 0;
        block->mObstacleContactCount += 3;
    } else if (block->mObstacleContactCount) {
        block->mObstacleContactCount--;
    }
    if (physics->mFlagB1) {
        block->mFramesSinceContact = 0;
        block->mVehicleContactCount += 3;
    } else if (block->mVehicleContactCount) {
        block->mVehicleContactCount--;
    }
}

extern "C" void moveWatchCountFramesOfController(sMoveWatch* block, cCharacterMovementController* controller) {
    block->mFramesSinceContact++;
    if (controller->mbTouchedStructure) {
        block->mFramesSinceContact = 0;
        block->mObstacleContactCount += 3;
    } else if (block->mObstacleContactCount) {
        block->mObstacleContactCount--;
    }
    if (controller->mbTouchedVehicle) {
        block->mFramesSinceContact = 0;
        block->mVehicleContactCount += 3;
    } else if (block->mVehicleContactCount) {
        block->mVehicleContactCount--;
    }
}

// the frame counts below were tuned for 30 frames a second
extern f32 gFrameRate;                        // the frame rate

extern "C" void moveWatchClearCounters(sMoveWatch* block) {
    block->mObstacleContactCount = 0;
    block->mVehicleContactCount = 0;
    u16 period = (u16)(500.0f * (gFrameRate / 30.0f));
    if (period == block->mFramesSinceContact) {
        block->mStepCount0 = 0;
        block->mStepCount1 = 0;
        block->mStepCount2 = 0;
    }
}

extern "C" int moveWatchCountersExceeded(const sMoveWatch* block) {
    u8 limit24 = (u8)(80.0f * (gFrameRate / 30.0f));
    u8 limit25 = (u8)(80.0f * (gFrameRate / 30.0f));
    if (block->mVehicleContactCount > limit25 || block->mObstacleContactCount > limit24) {
        return 1;
    }
    return 0;
}

extern "C" void moveWatchReset(sMoveWatch* block) {
    block->mFramesLeft = (u32)(60.0f * (gFrameRate / 30.0f));
    block->mAccumulated = 0.0f;
    block->mObstacleContactCount = 0;
    block->mVehicleContactCount = 0;
}

extern "C" void moveWatchAccumulate(sMoveWatch* block, f32 value) {
    block->mAccumulated += value;
    if (block->mFramesLeft != 0) {
        block->mFramesLeft--;
    }
}

extern "C" int moveWatchIsExpired(sMoveWatch* block) {
    if (block->mAccumulated > 4.0f || block->mFramesLeft == 0) {
        return 1;
    }
    return 0;
}

// cMoveFailedMessage::dispatch, defined inline above moveWatchUpdate
