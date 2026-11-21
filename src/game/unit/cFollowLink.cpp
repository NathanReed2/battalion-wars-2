// The rest of sUnitGroupData, cFollowerList (the orders that follow a unit's order) and cFollowLink (a unit's order link).
#include "game/sUnitGroup.h"
#include "game/sUnitGroupData.h"
#include "game/cUnitGroupItem.h"
#include "game/cUnitGroupFilter.h"
#include "game/cUnit.h"
#include "game/cFollowLink.h"
#include "game/cFollowerList.h"
#include "game/cMovementController.h"
#include "game/cOrderPoolLists.h"
#include "game/net/cGame.h"
#include "game/net/cOrderLinkManager.h"
#include "game/net/placement_new.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cTroopAnimationSet.h"
#include "game/net/cFollowLeaderOrderMessage.h"
#include "game/net/cPlayerJumpOrder.h"
#include "game/net/event_ids.h"
#include "game/net/relation_calls.h"
#include "game/cAnimatedModel.h"
#include "game/sNodeTagQuery.h"
#include "game/cPhysicsObject.h"
#include "game/cLog.h"
#include "game/kuju_ps.h"
#include "game/frame_time.h"
#include "game/cMovingUnit.h"
#include "game/net/cObjectPoolList.h"
#include "game/cCharacter.h"
#include "game/cSurfaceVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cUnitCarrier.h"
#include "game/cJoint.h"
#include "game/net/cActionStack.h"
#include "game/msl_math_calls.h"
#include "game/cAnimationTriggeredEffectManager.h"
#include "game/net/cOrderUnit.h"
#include "game/cPathWorldQuery.h"
#include "game/cMemTag.h"
#include "game/sHeapArena.h"
#include "game/collision_box_calls.h"
#include "game/vector_matrix_calls.h"
#include "game/turn_rate.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cBlendNode.h"
#include "game/cCamera.h"
#include "game/cCutsceneSkip.h"
#include "game/cWeapon.h"
#include "game/fxString.h"
#include "game/fxMath.h"
#include "game/cLevelLoader.h"

struct sIdleContext;

extern "C" {
void* unitGetMovement(cUnit* unit);
int unitStopMovement(void* block, int reset);
void animTurnNodeTowardsPoint(cTroopAnimationStateMachine* animation);
void slotSetBlendTrackMovements(sSlotSet* set, u32 node, u32 count, const u32* ids, const f32* times, const f32* weights, sVector4* out);
bool unitIsRemote(cUnit* unit);
// the vector class's out-of-line operators (as physics_calls.h, which this file cannot include: unitGetActions differs)
f32 physicsGetGravityStep();
int unitIsInSensorBand(cUnit* unit, cUnit* other);
void* unitGetActions(cUnit* unit);                              // the unit's actions (script_calls.h)
int animJointPoseFromClip(sAnimPose* pose, u32 node, int id, f32 time, u32 first, u8* blockA, u8* blockB);   // (cAnimatedModel)
// the key times of a clip
void keyTimesAdvanceTime(sKeyTimes* keys, int loop, u8* pending, u32* index, f32* time, void (*callback)(void*, void*, u32), void* data,
                         void* owner, f32 delta);
}
extern struct cTileGrid* gTileGrid;                  // the tile grid (pathTileGrid)
extern cLog* gActiveLog;
// the places of one waypoint (10)
int gWaypointPlaceCount = 10;

// What slot 162 of a unit returns, as the join code reads it
struct sUnitSensorKind {
  u8 pad_00[8];
  int mKind;
  u8 pad_0C[0x20 - 0xC];
  sVector4 mPoint;                              // the successor of a list of kind 2 is the nearest to it
};

// The priority of a unit's order among the followers of a list, by the unit's group type.
static int sGroupTypePriority[26] = {
    -1, -1, -1, -1, -1, 1, 1, 1, 1, 1, 3, 3, 5, 2, 2, 4, 3, 5, 1, 3, 3, 1, 1, 1, 1, -1,
};

// The places of a waypoint (of gWaypointPlaceCount) a follower of each group type takes.
static int sGroupTypeNodeShare[26] = {
    -1, -1, -1, -1, -1, 10, 10, 10, 10, 10, 10, 5, 5, 10, 5, 5, 5, 5, 2, 2, 2, 2, 2, 2, 2, -1,
};

// ---- sUnitGroupData, continued from sUnitGroupData ----

u8 sUnitGroupData::getHealthPercentage() {
    int total = 0;
    for (cUnit* unit = getFirst(); unit; unit = getNext()) {
        int health = unit->getHealthPercent();
        total += health < 0 ? 0 : health;
    }
    if (total < 0) {
        total = 0;
    }
    return total / getCount();
}

cUnitGroupItem* sUnitGroupData::find(cUnit* unit) {
    for (cUnitGroupItem* item = mpFirst; item; item = item->mpNext) {
        if (item->mId == unit->mId) {
            return item;
        }
    }
    return 0;
}

cUnit* sUnitGroupData::getFirst() {
    mpCursor = mpFirst;
    if (mpCursor) {
        return mpCursor->mpUnit;
    }
    return 0;
}

cUnit* sUnitGroupData::getNext() {
    if (mpCursor) {
        mpCursor = mpCursor->mpNext;
        if (mpCursor) {
            return mpCursor->mpUnit;
        }
    }
    return 0;
}

u32 sUnitGroupData::applyFilter(cUnitGroupFilter* filter, int keep) {
    cUnitGroupItem* item;
    u32 matches = 0;
    for (item = mpFirst; item; item = item->mpNext) {
        if (!filter->matches(item->mpUnit)) {
            if (!keep) {
                delete item;                                // not unlinked: the loop reads the item's next afterwards
            }
        } else {
            matches++;
        }
    }
    return matches;
}

void sUnitGroupData::setScript(int value) {
    mpScript = value;
}

// ---- cFollowerList: the list of orders that follow a unit's order ----

cFollowerList::cFollowerList(cFollowLink* owner) {
    mListA.mpNext = (sTargetNode*)this;
    mListA.mpPrev = (sTargetNode*)this;
    cFollowLink* end = (cFollowLink*)&mListA.mpPrev;
    mListB.mpNext = end;
    mListB.mpPrev = end;
    mMaxGradient = 4;
    mMinWaterDepth = 0;
    mMaxWaterDepth = 4;
    mSpacing = 0.0f;
    mAnySurfaceVehicle = 0;
    mAnyCharacter = 0;
    mAnyWaterVehicle = 0;
    mGroupSpeed = 0.0f;
    mOffset.x = 0.0f;
    mOffset.z = 0.0f;
    mpOwner = owner;
    mChanged = 0;
}

cFollowerList::~cFollowerList() {
    deleteFrom(0);
}

void cFollowerList::insertSorted(cFollowLink* order) {
    int priority = getOrderPriority(order->mpUnit->getGroupType());
    cFollowLink* node = mListB.mpNext;
    if (&node->mLinks == &mListB) {
        node = 0;
    }
    while (node) {
        if (sGroupTypePriority[node->mpUnit->getGroupType()] > priority) {
            cFollowLink* before = node->mLinks.mpPrev;
            order->mLinks.mpNext = node;
            order->mLinks.mpPrev = before;
            before->mLinks.mpNext = order;
            node->mLinks.mpPrev = order;
            mChanged = 1;
            return;
        }
        node = node->mLinks.mpNext;
        if (&node->mLinks == &mListB) {
            node = 0;
        }
    }
    cFollowLink* last = mListB.mpPrev;
    order->mLinks.mpNext = (cFollowLink*)&mListA.mpPrev;
    order->mLinks.mpPrev = last;
    last->mLinks.mpNext = order;
    mListB.mpPrev = order;
    mChanged = 1;
}

void cFollowerList::remove(cFollowLink* order) {
    cFollowLink* next = order->mLinks.mpNext;
    order->mLinks.mpPrev->mLinks.mpNext = next;
    next->mLinks.mpPrev = order->mLinks.mpPrev;
    order->mLinks.mpNext = 0;
    order->mLinks.mpPrev = 0;
    mChanged = 1;
}

// list A ends at the list object itself: a node whose links are mListA's is the end
inline sTargetNode* cFollowerList::getFirstA() {
    sTargetNode* node = mListA.mpNext;
    return &node->mpNext == &mListA.mpNext ? 0 : node;
}

inline sTargetNode* cFollowerList::getNextA(sTargetNode* node) {
    sTargetNode* next = node->mpNext;
    return &next->mpNext == &mListA.mpNext ? 0 : next;
}

inline sTargetNode* cFollowerList::getPrevA(sTargetNode* node) {
    sTargetNode* prev = node->mpPrev;
    return &prev->mpNext == &mListA.mpNext ? 0 : prev;
}

inline sTargetNode* cFollowerList::getLastA() {
    sTargetNode* last = mListA.mpPrev;
    return &last->mpNext == &mListA.mpNext ? 0 : last;
}

// the order after node in a ring of orders, 0 at the ring's end
static inline cFollowLink* nextOrderIn(sOrderList* ring, cFollowLink* node) {
    cFollowLink* next = node->mLinks.mpNext;
    return &next->mLinks == ring ? 0 : next;
}
inline cFollowLink* cFollowerList::getNextB(cFollowLink* node) {
    return nextOrderIn(&mListB, node);
}

// the vector library's inline max and min
static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    return (d >= 0.0f) ? a : b;
}

static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    return (d >= 0.0f) ? a : b;
}

// the first order of list B, read through the list's own member
static inline cFollowLink* firstOrderOf(cFollowerList* list) {
    cFollowLink* order = list->mListB.mpNext;
    return &order->mLinks == &list->mListB ? 0 : order;
}

// the list's summary from its leader and followers: the smallest / largest of the sensors' slots 16-18, the largest
// spacing (mSpacing), which kinds follow, the smallest slot 231 (or 0.3 of the way up its range when boats follow) and the
// farthest follower's offset; 1 when a follower has no waypoint yet
int orderListUpdateSummary(cFollowerList* list) {
    f32 farthest;
    f32 highest;
    f32 lowest;
    int unplaced = 0;
    cUnit* leader = list->mpOwner->mpUnit;
    list->mMaxGradient = leader->getNavigationController()->getMaxGradient();
    list->mMinWaterDepth = leader->getNavigationController()->getMinWaterDepth();
    list->mMaxWaterDepth = leader->getNavigationController()->getMaxWaterDepth();
    list->mSpacing = 0.0f;
    list->mGroupSpeed = leader->getForwardSpeed();
    highest = list->mGroupSpeed;
    lowest = highest;
    list->mAnySurfaceVehicle = 0;
    list->mAnyCharacter = 0;
    list->mAnyWaterVehicle = 0;
    farthest = 0.0f;
    list->mOffset.z = farthest;
    list->mOffset.x = farthest;
    for (cFollowLink* order = firstOrderOf(list); order; order = list->getNextB(order)) {
        if (order->mCurrentWaypointIndex == -1) {
            unplaced = 1;
        }
        cUnit* unit = order->mpUnit;
        unit->getMoveController();                                          // called once more, the result unused
        int stat = unit->getMoveController()->getMaxGradient();
        list->mMaxGradient = list->mMaxGradient < stat ? list->mMaxGradient : stat;
        stat = unit->getMoveController()->getMinWaterDepth();
        list->mMinWaterDepth = list->mMinWaterDepth > stat ? list->mMinWaterDepth : stat;
        stat = unit->getMoveController()->getMaxWaterDepth();
        list->mMaxWaterDepth = list->mMaxWaterDepth < stat ? list->mMaxWaterDepth : stat;
        f32 radius = unit->getModel()->mBoundingRadius;                     // the bounding sphere's radius
        f32 extra = unit->getExtraRadius();
        list->mSpacing = maxf(list->mSpacing, mathTwiceAPlusB(2.0f * radius, 2.0f * extra));
        list->mAnyCharacter |= unit->isKindOf(&cCharacter::sClass);
        list->mAnySurfaceVehicle |= unit->isKindOf(&cSurfaceVehicle::sClass);
        list->mAnyWaterVehicle |= unit->isKindOf(&cWaterVehicle::sClass);
        f32 value = unit->getForwardSpeed();
        list->mGroupSpeed = minf(list->mGroupSpeed, value);
        highest = maxf(highest, value);
        lowest = minf(lowest, value);
        sVectorXZ offset;
        offset.z = unit->mPosition.z - leader->mPosition.z;
        offset.x = unit->mPosition.x - leader->mPosition.x;
        f32 distance = offset.x * offset.x + offset.z * offset.z;
        if (distance > farthest) {
            farthest = distance;
            list->mOffset.x = offset.x;
            list->mOffset.z = offset.z;
        }
    }
    if (list->mAnyWaterVehicle) {
        list->mGroupSpeed = lowest + 0.3f * (highest - lowest);
    }
    return unplaced;
}

// the xz arithmetic of the vector library, as the order code uses it
static inline sVectorXZ operator-(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x - b.x;
    r.z = a.z - b.z;
    return r;
}

// a ground point built from two floats
struct sFlatPoint : public sVectorXZ {
    sFlatPoint(f32 px, f32 pz) {
        x = px;
        z = pz;
    }
};

static inline sVectorXZ operator+(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ r;
    r.x = a.x + b.x;
    r.z = a.z + b.z;
    return r;
}

// a new waypoint at the end of list A, 0 when the pool is empty: the first one at the leader's position plus the
// list's offset, facing the leader's goal (its bottom action's target), the others behind the last one
sTargetNode* orderListAddWaypoint(cFollowerList* list) {
    cUnit* unit = list->mpOwner->mpUnit;
    sTargetNode* node = gGame.mpOrderLinkManager->createNode();
    if (node) {
        sFlatPoint position(unit->mPosition.x, unit->mPosition.z);
        sVectorXZ to;
        sVectorXZ forward;
        sVectorXZ start = position + list->mOffset;
        node->moveTo(to, start);
        if (list->mListA.mpNext == (sTargetNode*)list) {
            const sVector4* goal = targetRefGetPosition(&actionStackFindBottomAction((cActionStack*)unitGetActions(unit))->mTarget);
            sVector4 dir = psSub3(*goal, unit->mPosition);
            f32 length = psSqrtNewton(psLengthSq3(&dir));
            if (length > 1e-6f) {
                f32 inverse = 1.0f / length;
                dir.x *= inverse;
                dir.y *= inverse;
                dir.z *= inverse;
            } else {
                dir.x = dir.y = dir.z = 0.0f;
            }
            forward.z = dir.z;
            forward.x = dir.x;
            list->placeNode(node, &position, &forward, list->mSpacing, -1.0f);
        } else {
            sTargetNode* last = list->getLastA();
            list->placeNode(node, &last->mPlace.mPos, &last->mPlace.mDir, list->mSpacing, -1.0f);
        }
        sTargetNode* prev = list->mListA.mpPrev;
        node->mpNext = (sTargetNode*)list;
        node->mpPrev = prev;
        prev->mpNext = node;
        list->mListA.mpPrev = node;
    }
    return node;
}

void cFollowerList::deleteFrom(sTargetNode* first) {
    sTargetNode* node = first ? first : getFirstA();
    while (node) {
        sTargetNode* next = getNextA(node);
        sNodeLinks* links = reinterpret_cast<sNodeLinks*>(&node->mpNext);   // the node's links (+4 / +8), unlinked as a pair
        sTargetNode* after = links->mpNext;
        links->mpPrev->mpNext = after;
        after->mpPrev = links->mpPrev;
        node->mpNext = 0;
        node->mpPrev = 0;
        delete node;
        node = next;
    }
}

// hands the followers of list B out to the waypoints of list A (mListA): the free follower of the lowest priority
// (sGroupTypePriority), the nearest to the waypoint among equals, takes its share of the waypoint's places; when they run out
// the next waypoint (a new one at the end) takes over; the waypoints left over are deleted
void orderListAssignWaypoints(cFollowerList* list) {
    u32 count;
    cFollowLink* order;
    sTargetNode* node;
    int index;
    int places;
    u32 placed;
    cFollowLink* best;
    int bestPriority;
    list->mChanged = 0;
    if (list->isEmptyB()) {
        return;
    }
    if (list->mListA.mpNext == (sTargetNode*)list) {
        if (!orderListAddWaypoint(list)) {
            return;
        }
    }
    node = list->getFirstA();
    places = gWaypointPlaceCount;
    index = 0;
    count = circularListCount(&list->mListB, 4);
    placed = 0;
    for (order = firstOrderOf(list); order; order = list->getNextB(order)) {
        order->mCurrentWaypointIndex = -1;
    }
    while (placed != count) {
        best = 0;
        f32 bestDistance = 3.402823466e+38f;
        bestPriority = 1000;
        for (order = firstOrderOf(list); order; order = list->getNextB(order)) {
            if (order->mCurrentWaypointIndex == -1) {
                cUnit* unit = order->mpUnit;
                sFlatPoint position(unit->mPosition.x, unit->mPosition.z);
                sVectorXZ offset = position - node->mPlace.mPos;
                f32 distanceSq = offset.x * offset.x + offset.z * offset.z;
                f32 distance = squareRoot(distanceSq);
                int priority = sGroupTypePriority[unit->getGroupType()];
                if (priority < bestPriority || (distance < bestDistance && priority == bestPriority)) {
                    bestDistance = distance;
                    best = order;
                    bestPriority = priority;
                }
            }
        }
        int share = sGroupTypeNodeShare[best->mpUnit->getGroupType()];
        if (share < 0) {
            share = 0;
        }
        if (share <= places) {
            best->mCurrentWaypointIndex = index;
            places -= share;
            placed++;
        } else {
            node = list->getNextA(node);
            index++;
            if (!node) {
                node = orderListAddWaypoint(list);
                if (!node) {
                    return;
                }
            }
            places = gWaypointPlaceCount;
            placed++;
            best->mCurrentWaypointIndex = index;
            places -= share;
        }
    }
    if (node) {
        sTargetNode* next = list->getNextA(node);
        if (next) {
            list->deleteFrom(next);
        }
    }
}

f32 cFollowerList::clampDistance(const sVectorXZ* to, sVectorXZ* from, sVectorXZ* direction, f32 maxDistance) {
    sVectorXZ offset;
    offset = *to - *from;
    f32 distance = sqrtOf(offset.x * offset.x + offset.z * offset.z);
    f32 result = distance;
    if (distance > maxDistance) {
        result = maxDistance;
        f32 scale = 1.0f / distance * maxDistance;
        offset.x *= scale;
        offset.z *= scale;
        *from = *to - offset;
    }
    if (direction) {
        *direction = offset;
    }
    return result;
}

// the step through set: its arguments are evaluated right to left (z's difference first), stored x first
void cFollowerList::placeNode(sTargetNode* node, const sVectorXZ* to, const sVectorXZ* direction, f32 maxDistance, f32 time) {
    sVectorXZ step;
    sVectorXZ position;
    position.x = node->mPlace.mPos.x;
    position.z = node->mPlace.mPos.z;
    f32 distance = clampDistance(to, &position, &step, maxDistance);
    f32 z = position.z;
    f32 x = position.x;
    if (time > 0.0f) {
        sVectorXZ diff;
        diff.set(x - node->mPlace.mPos.x, z - node->mPlace.mPos.z);
        node->mPlace.mSpeed = sqrtOf(diff.lengthSq()) / time;
    } else {
        node->mPlace.mSpeed = 0.0f;
    }
    node->mPlace.mPos.x = x;
    node->mPlace.mPos.z = z;
    if (distance < 0.001f) {
        node->mPlace.mDir = *direction;
    } else {
        f32 scale = 1.0f / distance;
        step.x *= scale;
        step.z *= scale;
        node->mPlace.mDir = step;
    }
}

void cFollowerList::updateNodes() {
    cUnit* unit = mpOwner->mpUnit;
    f32 speed = unit->getMoveController()->getSpeed();
    for (sTargetNode* node = getFirstA(); node; node = getNextA(node)) {
        sTargetNode* ahead = getPrevA(node);
        if (node->mbSkipPlacement == 0) {
            if (ahead == 0) {
                sFlatPoint position(unit->mPosition.x, unit->mPosition.z);
                sFlatPoint forward(unit->mForward.x, unit->mForward.z);
                f32 frame = gFrameTime;
                placeNode(node, &position, &forward, getNodeSpacing(0, node), frame);
            } else {
                f32 frame = gFrameTime;
                placeNode(node, &ahead->mPlace.mPos, &ahead->mPlace.mDir, getNodeSpacing(ahead, node), frame);
            }
        } else {
            node->mbSkipPlacement = 0;
        }
        node->mPlace.mLeaderSpeed = speed;
    }
}

sTargetNode* cFollowerList::getAt(int index) {
    if (index >= 0) {
        int i = 0;
        sTargetNode* node = mListA.mpNext;
        if (&node->mpNext == &mListA.mpNext) {
            node = 0;
        }
        while (node) {
            if (i == index) {
                return node;
            }
            node = node->mpNext;
            if (&node->mpNext == &mListA.mpNext) {
                node = 0;
            }
            i++;
        }
        return 0;
    }
    return 0;
}

int getOrderPriority(int groupType) {
    int type = groupType >= 27 ? 27 : groupType;                 // 26 and 27 read past sGroupTypeNodeShare into the table after it
    type = type > 0 ? type : 0;
    int priority = sGroupTypePriority[type];
    return priority > 0 ? priority : 0;
}

f32 cFollowerList::getNodeSpacing(sTargetNode* ahead, sTargetNode* node) {
    f32 radiusAhead = 0.0f;
    f32 extraAhead = radiusAhead;
    f32 radius = radiusAhead;
    f32 extra = radiusAhead;
    for (cFollowLink* order = firstOrderOf(this); order; order = getNextB(order)) {
        f32 orderRadius = order->mpUnit->getModel()->mBoundingRadius;              // the bounding sphere's radius
        f32 orderExtra = order->mpUnit->getExtraRadius();
        if (ahead) {
            if (order->getCurrentWaypoint() == ahead) {
                radiusAhead = radiusAhead < orderRadius ? orderRadius : radiusAhead;
                {   // the larger of the two as a select on their difference (fsel)
                    f32 d = extraAhead - orderExtra;
                    extraAhead = d >= 0.0f ? extraAhead : orderExtra;
                }
            }
        } else if (node) {
            if (order->getCurrentWaypoint() == node) {
                {
                    f32 dr, de;
                    dr = radius - orderRadius;
                    de = extra - orderExtra;
                    radius = dr >= 0.0f ? radius : orderRadius;
                    extra = de >= 0.0f ? extra : orderExtra;
                }
            }
        }
    }
    return mathTwiceAPlusB(radiusAhead + radius, extraAhead + extra);
}

extern "C" f32 mathTwiceAPlusB(f32 a, f32 b) {
    return 2.0f * a + b;
}

cFollowLink* cFollowerList::findNearestFollower() {
    cUnit* unit = mpOwner->mpUnit;
    cUnit* other;
    int priority = getOrderPriority(unit->getGroupType());
    int team = unit->mOwnerArmy;
    cUnit* nearest = 0;
    f32 nearestSq = 3.402823466e+38f;
    for (cFollowLink* order = getFirstB(); order; order = getNextB(order)) {
        other = order->mpUnit;
        if (team == other->mOwnerArmy) {
            int otherPriority = getOrderPriority(other->getGroupType());
            if (otherPriority != priority) {
                if (nearest) {
                    return &nearest->mOrderLink;
                }
                priority = otherPriority;
            }
            sVector4 offset = psSub3(other->mPosition, unit->mPosition);
            f32 distanceSq = offset.x * offset.x + offset.z * offset.z;
            if (distanceSq < nearestSq) {
                nearest = other;
                nearestSq = distanceSq;
            }
        }
    }
    if (nearest) {
        return &nearest->mOrderLink;
    }
    return 0;
}

// the follower that takes the list over from its leader (handOver): the leader itself unless the list holds water
// vehicles and the leader's sensor is of kind 2; then the follower of the lowest priority, the nearest to the sensor's point
// among equals (the leader counts with its squared distance less 900.0)
cFollowLink* orderListPickSuccessor(cFollowerList* list) {
    cUnit* unit;
    sOrderList* orders;
    cFollowLink* best = list->mpOwner;
    if (!list->mAnyWaterVehicle) {
        return best;
    }
    sUnitSensorKind* sensor = (sUnitSensorKind*)best->mpUnit->getMoveController();
    if (sensor->mKind != 2) {
        return best;
    }
    int priority = getOrderPriority(best->mpUnit->getGroupType());
    sVector4 offset = psSub3Pairs(best->mpUnit->mPosition, sensor->mPoint);
    f32 bestSq = maxf(0.0f, psLengthSq3(&offset) - 900.0f);
    const sVector4& point = sensor->mPoint;
    for (cFollowLink* order = list->getFirstB(); order; order = nextOrderIn(orders, order)) {
        unit = order->mpUnit;
        int orderPriority = getOrderPriority(unit->getGroupType());
        sVector4 d = psSub3Pairs(unit->mPosition, point);
        f32 distanceSq = psLengthSq3(&d);
        orders = &list->mListB;
        if (orderPriority < priority || (distanceSq < bestSq && orderPriority == priority)) {
            bestSq = distanceSq;
            best = order;
            priority = orderPriority;
        }
    }
    return best;
}

// ---- cFollowLink: the unit's order link ----

cFollowLink::cFollowLink(cUnit* unit) {
    mLinks.mpNext = 0;
    mLinks.mpPrev = 0;
    mpUnit = unit;
    mpFollowers = 0;
    mpFollowing = 0;
    mCurrentWaypointIndex = -1;
    mRefreshCountdown = 10;
    mJoinDelay = 0;
}

cFollowLink::~cFollowLink() {
    leave();
}

// a leader updates its list (orderListUpdateSummary / orderListAssignWaypoints: when the list changed or every 10 calls), a follower
// disbands when its leader is gone or out of reach, a free order counts mJoinDelay down
void cFollowLink::update() {
    switch (getLinkKind()) {
    case 0:
        if (mJoinDelay) {
            mJoinDelay--;
        }
        break;
    case 2: {
        cUnit* leader = mpFollowing->mpOwner->mpUnit;
        if (!unitIsInSensorBand(leader, mpUnit) || !unitIsInSensorBand(leader, leader) || unitOtherStandsAboveOnObject(mpUnit, leader)) {
            disband();
            break;
        }
        sTargetNode* waypoint = getCurrentWaypoint();
        if (waypoint) {
            sVectorXZ offset;
            offset.z = waypoint->mPlace.mPos.z - mpUnit->mPosition.z;
            offset.x = waypoint->mPlace.mPos.x - mpUnit->mPosition.x;
            f32 distanceSq = offset.lengthSq();
            if (!unitsAreWithinRange(mpUnit, leader, -1.0f) && !orderHasNearFollowerOfSensorKind3(this, &mpFollowing->mListB)) {
                disband();
            }
        }
        break;
    }
    case 1: {
        u8 hadCharacter;
        u8 hadSurfaceVehicle = mpFollowers->mAnySurfaceVehicle;
        hadCharacter = mpFollowers->mAnyCharacter;
        int result = orderListUpdateSummary(mpFollowers);
        int changed = 0;
        if (hadSurfaceVehicle != mpFollowers->mAnySurfaceVehicle) {
            changed = 1;
        }
        if (hadCharacter != mpFollowers->mAnyCharacter) {
            changed = 1;
        }
        if (changed) {
            moveEndCurrentOrder(reinterpret_cast<cMovementController*>(mpUnit->getMoveController()), 1);
        }
        if (mpFollowers->mAnyWaterVehicle) {
            mRefreshCountdown--;
        } else {
            mRefreshCountdown = 10;
        }
        if (mpFollowers->mChanged || result || mRefreshCountdown <= 0) {
            orderListAssignWaypoints(mpFollowers);
            mRefreshCountdown = 10;
        }
        break;
    }
    }
}

void cFollowLink::disband() {
    if (mpFollowing) {
        unitSendBottomOrderTo(mpFollowing->mpOwner->mpUnit, mpUnit);
    }
    leave();
    unitStopMovement(unitGetMovement(mpUnit), 0);
}

void cFollowLink::handOver() {
    switch (getLinkKind()) {
    case 1: {
        cOrder* action = ((cActionStack*)unitGetActions(mpUnit))->mpCurrent;
        if (action && action->allowsFollowerUpdate()) {
            mpFollowers->updateNodes();
        }
        cFollowLink* successor = orderListPickSuccessor(mpFollowers);
        if (successor != this) {
            successor->disband();
            successor->createFollowers();
            replaceWith(successor);
        }
        break;
    }
    case 0:
    case 2:
        break;
    }
}

bool cFollowLink::createFollowers() {
    cFollowerList* list = gGame.mpOrderLinkManager->createFollowers(this);
    if (list) {
        mpFollowers = list;
        return true;
    }
    return false;
}

void cFollowLink::follow(cFollowLink* leader) {
    mpFollowing = leader->mpFollowers;
    mCurrentWaypointIndex = -1;
    if (mpFollowing) {
        mpFollowing->insertSorted(this);
        cFollowLeaderOrderMessage message;
        message.mpLeader = leader;
        message.mpTarget = (cOrderUnit*)mpUnit;
        message.mGroup = gEmptyUnitGroup;
        cMsgQueue* queue = &static_cast<cMsgQueue&>(*mpUnit);
        msgQueueDispatch(queue, &message, getEventTypeId(gFollowLeaderOrderMessageTypeIdGuard, gFollowLeaderOrderMessageTypeId));
    }
}

void cFollowLink::leave() {
    if (getLinkKind()) {
        detach();
    }
}

void cFollowLink::detach() {
    int kind = getLinkKind();
    if (kind == 1) {
        cFollowLink* leader = mpFollowers->findNearestFollower();
        if (leader) {
            leader->detach();
            unitSendBottomOrderTo(mpUnit, leader->mpUnit);
            leader->createFollowers();
            moveFollowers(leader);
        } else {
            while (!mpFollowers->isEmptyB()) {
                mpFollowers->getFirstB()->disband();
            }
        }
        delete mpFollowers;
        mpFollowers = 0;
    } else if (kind == 2) {
        cFollowerList* list = mpFollowing;
        mpFollowing = 0;
        list->remove(this);
    }
}

int cFollowLink::getLinkKind() {
    if (mpFollowers) {
        return 1;
    }
    int kind = 0;
    if (mpFollowing) {
        kind = 2;
    }
    return kind;
}

void cFollowLink::moveFollowers(cFollowLink* other) {
    cFollowLink* node = mpFollowers->getFirstB();
    while (node) {
        node->detach();
        node->follow(other);
        node = mpFollowers->getFirstB();
    }
}

void cFollowLink::replaceWith(cFollowLink* other) {
    moveFollowers(other);
    detach();
    follow(other);
}

void cFollowLink::releaseFollowers(int mode) {
    if (getLinkKind()) {
        if (mpFollowers) {
            cFollowLink* node = mpFollowers->getFirstB();
            while (node) {
                node->detach();
                switch (mode) {
                case 1: {
                    cOrder* order = node->mpUnit->createDefaultOrder(0);
                    cActionStack* actions = (cActionStack*)unitGetActions(node->mpUnit);
                    actionStackPopAll(actions, actions);
                    actionStackPushAction((cActionStack*)unitGetActions(node->mpUnit), order);
                    break;
                }
                case 0:
                    break;
                }
                node = mpFollowers->getFirstB();
            }
        }
        detach();
    }
}

sTargetNode* cFollowLink::getCurrentWaypoint() {
    if (mpFollowing) {
        return mpFollowing->getAt(mCurrentWaypointIndex);
    }
    return 0;
}
