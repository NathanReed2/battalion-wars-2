// cTakeCoverOrder: a behaviour that takes a unit to a spot behind an obstacle, out of sight of an object, and faces the object
// there; coverFindSpotBehindObstacle finds the obstacle and the spot (its sphere-query callback is sphereQueryFindCoverSpot); the static initialiser registers the
// handlers of the two messages it answers.
#include "game/cObject.h"
#include "game/cUnitBrain.h"
#include "game/net/cMsgNode.h"

// The node form that takes its type id from M itself (msgTypeId: a specialisation per message class, with the nodes).
template <class M>
s32 msgTypeId();

template <class T, class M>
inline cMsgNode<T, M>::cMsgNode(cMsgClassId& list, tHandler handler) : cMsgHandler(msgTypeId<M>()), mHandler(handler) {
    msgClassPushHandler(&list, this);
}

#include "game/net/cTakeCoverOrder.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cPathWorld.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/cHillSlideOrder.h"
#include "game/net/cNetObject.h"
#include "game/net/cGame.h"
#include "game/cMovementController.h"
#include "game/cCharacterMovementController.h"
#include "game/cPathWorldQuery.h"
#include "game/cDamagedMessage.h"
#include "game/cAnimatedModel.h"
#include "game/cLevelSettings.h"
#include "game/cDestroyableObject.h"
#include "game/cBuildingImp.h"
#include "game/cPhysicsObject.h"
#include "game/cWorld.h"
#include "game/cUnit.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/sDestroyBase.h"
#include "game/cUnitBase.h"
#include "game/findObject.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/sCollideGroups.h"
#include "game/cUnitObjectTable.h"
#include "game/vec_ops.h"
#include "game/pathTileGrid.h"

extern "C" {
cActionStack* unitGetActions(cNetObject* object);                              // the unit's action list (net6_calls.h: another result type)
void* unitGetMovement(cOrderUnit* unit);
void* unitGetAnimation(cOrderUnit* unit);
int unitGetAnimationState(void* block);
void unitStopMovement(void* block, int value);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 other, cReflect* object);
int weaponIsEffectiveAgainstTarget(cAttachedWeapon* attached, cReflect* object);
struct sTileGridCell;
}

#define NET_OBJECT(unit) static_cast<cNetObject*>(static_cast<cReflect*>(unit))

// tunables
static int sEntryMask = 15;                     // the second mask of the registered-object iterator
static f32 sWaitTime = 15.0f;                   // how long the unit waits behind the obstacle
static f32 sSpotScale = 1.25f;                  // how far behind the obstacle the spot lies

// xyz scaled to length 1
static inline void normalise(sVector4& v) {
    divideByLength(v, psSqrtNewton(psLengthSq3(&v)));
}

cTakeCoverOrder::cTakeCoverOrder(cOrderUnit* owner, const sVector4* position, cOrderUnit* object, const cObjectId* id)
    : cOrder(owner, 0, 0), mpThreat(object), mbAtSpot(0), mbDamagedInCover(0) {
    psCopyVec4(&mThreatStartPosition, &object->mPosition);
    mObstacleId.mValue = id->mValue;
    psCopyVec4(&mOriginalGoal, &mpOwner->mPosition);
    cOrder* current = unitGetActions(NET_OBJECT(mpOwner))->mpCurrent;
    int kind = current->getOrderType();
    if (kind == 1 || kind == 2) {
        psCopyVec4(&mOriginalGoal, targetRefGetPosition(&current->mTarget));
    }
    f32 wait = sWaitTime;
    mfPhaseEnd = wait + orderGetTime(this);
    targetRefSetPosition(&mTarget, position, 1.5f);
}

cTakeCoverOrder::~cTakeCoverOrder() {
    resetAnimation();
}

void cTakeCoverOrder::resetAnimation() {
    int state = unitGetAnimationState(unitGetAnimation(mpOwner));
    if (state == 0x1C || state == 0x1D) {
        unitPlayAnimation(unitGetAnimation(mpOwner), 0x1B);
    }
}

// node 0, the message answers while the unit hides: the order stops and the unit faces the object
bool cTakeCoverOrder::onMoveFailedMessage(cMoveFailedMessage*) {
    resetAnimation();
    actionStackStopCurrent(mpActions);
    brainPushAttackOrder(mpOwner->mpAnim, mpThreat, 0, 1);
    return false;
}

// node 1
bool cTakeCoverOrder::onDamagedMessage(cDamagedMessage*) {
    if (mbAtSpot == 1) {
        mbDamagedInCover = 1;
    }
    return true;
}

bool cTakeCoverOrder::update(f32 dt) {
    if (mpOwner->getMoveController()->isSwimming() || mbDamagedInCover || !objectIsLive(reinterpret_cast<cObject*>(mpThreat))) {
        resetAnimation();
        return true;
    }
    bool expired = mfPhaseEnd <= orderGetTime(this);
    if (expired) {
        resetAnimation();
        sVector4 moved = psSub3Pairs(mpThreat->mPosition, mThreatStartPosition);
        if (lengthSqXZ(moved) < 100.0f) {
            actionStackStopCurrent(mpActions);
            cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
            sVector4 toSpot = psSub3Pairs(mOriginalGoal, mpThreat->mPosition);
            f32 distanceSq = lengthSqXZ(toSpot);
            f32 reach = mpOwner->getInfo()->mDefensiveRadius;
            if (attached) {
                reach += attached->mpInfo->mMaxRange;
            }
            if (distanceSq < reach * reach) {
                brainPushAttackOrder(mpOwner->mpAnim, mpThreat, 0, 0);
            } else {
                brainPushAttackOrder(mpOwner->mpAnim, mpThreat, 0, 1);
            }
            return false;
        }
        return true;
    }
    cReflect* obstacle = findObject(mObstacleId);
    if (!obstacle || !objectIsLive(reinterpret_cast<cObject*>(obstacle))) {
        resetAnimation();
        return true;
    }
    const sVector4* spot = targetRefGetPosition(&mTarget);
    int arrival = unitHeadForPosition(unitGetMovement(mpOwner), spot, 1.5f, -1.0f, 0);
    if (arrival == 1) {
        mbAtSpot = 1;
        unitStopMovement(unitGetMovement(mpOwner), 0);
        if (mpThreat->canWeaponHitTarget(unitSelectWeapon(mpThreat, 1), mpOwner, 0, 0)) {
            resetAnimation();
            return true;
        }
        int mask = sEntryMask;
        sUnitObjectSearch entries(unitGetObjectTable(mpOwner), 0, 1, mask, -1.0f);
        sWeaponInfo* info;
        cAttachedWeapon* attached = unitSelectWeapon(mpOwner, 1);
        info = attached->mpInfo;
        f32 reach = (info->mMaxRange + mpOwner->getInfo()->mDefensiveRadius) * (info->mMaxRange + mpOwner->getInfo()->mDefensiveRadius);
        for (objectTableSearchFirst(&entries); entries.mIndex != -1; objectTableSearchNext(&entries)) {
            sUnitObjectEntry* entry = entries.current();
            cOrderUnit* other;
            if (entry && (entry->mFlagsA | 1)) {  // always true
                other = static_cast<cOrderUnit*>(entry->mpObject);
            } else {
                other = 0;
            }
            if (attached && weaponIsEffectiveAgainstTarget(attached, other)) {
                sVector4 toOther = psSub3Pairs(mOriginalGoal, other->mPosition);
                if (lengthSqXZ(toOther) < reach) {
                    resetAnimation();
                    return true;
                }
            }
        }
        int state = mpOwner->getAnimationStateMachine()->mState;
        if (state != 0x1C && state != 0x1D) {
            unitPlayAnimation(unitGetAnimation(mpOwner), 0x1C);
        }
    }
    if (arrival == 2) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        resetAnimation();
        return true;
    }
    sActionData* data = getActionData();
    if (!brainEngageThreat(mpOwner->mpAnim, data, &mTarget)) {
        brainCheckPickupsAndMarkers(mpOwner->mpAnim, data);
    }
    return false;
}

// action data 0x2C, its second argument 1 when the spot is farther than the owner's model reaches
sActionData* cTakeCoverOrder::getActionData() const {
    sVector4 toSpot = psSub3Pairs(mpOwner->mPosition, *targetRefGetPosition(&mTarget));
    f32 distanceSq = lengthSqXZ(toSpot);
    cNodeHierarchy* model = mpOwner->getModel()->mpResource;
    f32 ownerSize = mpOwner->getModel()->mpResource->mSize;
    f32 reach = (1.5f + ownerSize) * (1.5f + model->mSize);
    if (distanceSq > reach) {
        return gLevelSettings->getActionData(0x2C, 1);
    }
    return gLevelSettings->getActionData(0x2C, 0);
}

// what worldQuerySphere hands its callback: the bounding sphere of a collision shape
static inline sCollisionShape* shapeOfSphere(sVector4* sphere) {
    return reinterpret_cast<sCollisionShape*>(reinterpret_cast<u8*>(sphere) - offsetof(sCollisionShape, mSphere));
}

// the user data of coverFindSpotBehindObstacle's sphere query
struct sCoverQuery {
  const cOrderUnit* mpUnit;
  cOrderUnit* mpThreat;
  sVector4 mSpot;                  // the best spot so far
  cReflect* mpFound;               // the obstacle it lies behind
  f32 mBestDistanceSq;             // from the unit to the spot
};

extern "C" cReflect* coverFindSpotBehindObstacle(const cOrderUnit* unit, cOrderUnit* other, sVector4* position) {
    sVector4 sphere;
    psCopyVec4Pairs(sphere, &unit->mPosition);
    sCoverQuery query;
    sphere.w = unit->getInfo()->mDefensiveRadius;
    query.mpThreat = other;
    query.mpUnit = unit;
    psCopyVec4(&query.mSpot, &gOrigin);
    f32 radius = unit->getInfo()->mDefensiveRadius;
    f32 reach = radius;
    reach *= 2.0f;
    query.mpFound = 0;
    query.mBestDistanceSq = reach * reach;
    worldQuerySphere(gWorld, &sphere, COL_SOLID | COL_BLOCKSPATHFINDING | COL_BACKGROUND | COL_INFANTRY | COL_AIRCRAFT | COL_VEHICLE, sphereQueryFindCoverSpot, &query, 3);
    psCopyVec4(position, &query.mSpot);
    return query.mpFound;
}

extern "C" bool sphereQueryFindCoverSpot(sVector4* sphere, void* user) {
    sCoverQuery* query = static_cast<sCoverQuery*>(user);
    const cOrderUnit* unit = query->mpUnit;
    cOrderUnit* threat = query->mpThreat;
    sCollisionShape* shape = shapeOfSphere(sphere);
    if (shape) {
        cOrderUnit* hit = static_cast<cOrderUnit*>(static_cast<cReflect*>(shape->mpOwner));
        cAnimatedModel* model;
        if (hit == unit || hit == threat || (hit->isKindOf(&cUnit::sClass) && !hit->isKindOf(&cBuildingImp::sClass))
            || (model = unit->getReachModel(), shape->mSphere.w <= model->mBoundingRadius)) {
            return true;
        }
        sVector4 corner;
        boundsGetHighestCornerThroughMatrix(&shape->mpBody->mBounds.mMin, &hit->mRight, &corner);
        f32 top = corner.y + hit->mPosition.y;
        model = unit->getReachModel();
        if (top < 1.5f * model->mBoundingRadius + unit->mPosition.y) {
            return true;
        }
        if (!objectIsLive(reinterpret_cast<cObject*>(hit))) {
            return true;
        }
        if (hit->isKindOf(&cDestroyableObject::sClass) && (static_cast<cDestroyableObject*>(static_cast<cReflect*>(hit))->mpShape->ObjFlags & 0x2000)) {
            return true;
        }
        f32 extent = squareRoot(lengthSqXZ(shape->mpBody->mBounds.mMax));
        sVector4 away = psSub3Pairs(shape->mSphere, threat->mPosition);
        normalise(away);
        sVector4 spot = psAdd3(shape->mSphere, psScale4(psScale4(away, extent + unit->getReachModel()->mBoundingRadius), sSpotScale));
        spot.y = unit->getReachModel()->mWorldEntry[1];
        cMovementController* controller = unit->getUnitSensor();
        int maxWaterDepth = controller->getMaxWaterDepth();
        int minWaterDepth = controller->getMinWaterDepth();
        int maxGradient = controller->getMaxGradient();
        cPathWorldQuery ray(spot, unit->getReachModel()->mpResource->mSize, maxGradient, minWaterDepth, maxWaterDepth);
        sTileRef cell;
        sTileRef tile = pathGridGetTileAtPosition(gTileGrid, &spot);
        cell.mpTile = tile.mpTile;
        cell.mSubTile = tile.mSubTile;
        if (3.402823466e+38f == tileGetCrossingCost(static_cast<sTileGridCell*>(cell.mpTile), cell.mSubTile, &ray)) {
            return true;
        }
        f32 distanceSq = psLengthSq3(&psSub3Pairs(unit->mPosition, spot));
        if (distanceSq < query->mBestDistanceSq) {
            psCopyVec4(&query->mSpot, &spot);
            query->mBestDistanceSq = distanceSq;
            query->mpFound = hit;
        }
    }
    return true;
}

int cTakeCoverOrder::getOrderType() const {
    return 0x2C;
}

int cTakeCoverOrder::getLinkGroup() {
    return 0;
}

void* cTakeCoverOrder::getClassId() {
    return &gTakeCoverOrderMsgClassId;
}

extern s8 gMoveFailedMessageTypeIdGuard;                         // guard of the type id of cMoveFailedMessage
extern s32 gMoveFailedMessageTypeId;                        // its id
template <> inline s32 msgTypeId<cMoveFailedMessage>() { return getMsgTypeId(gMoveFailedMessageTypeIdGuard, gMoveFailedMessageTypeId); }
template <> inline s32 msgTypeId<cDamagedMessage>() { return cDamagedMessage::typeId(); }

// the handler list and the nodes of the two handlers
cMsgClassId gTakeCoverOrderMsgClassId(&gOrderMsgClassId);
static cMsgNode<cTakeCoverOrder, cMoveFailedMessage> sMoveFailedMessageNode(gTakeCoverOrderMsgClassId, &cTakeCoverOrder::onMoveFailedMessage);
static cMsgNode<cTakeCoverOrder, cDamagedMessage> sDamagedMessageNode(gTakeCoverOrderMsgClassId, &cTakeCoverOrder::onDamagedMessage);

