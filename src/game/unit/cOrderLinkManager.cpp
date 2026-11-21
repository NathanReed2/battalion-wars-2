// cOrderLinkManager (the pools of the order lists) and the joining of orders.
#include "game/sUnitGroup.h"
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
#include "game/net/cOrder.h"
#include "game/pathTileGrid.h"
#include "game/fxMath.h"
#include "game/cLevelLoader.h"

struct sIdleContext;

extern "C" {
void* unitGetMovement(cUnit* unit);
void animTurnNodeTowardsPoint(cTroopAnimationStateMachine* animation);
void slotSetBlendTrackMovements(sSlotSet* set, u32 node, u32 count, const u32* ids, const f32* times, const f32* weights, sVector4* out);
bool unitIsRemote(cUnit* unit);
// the vector class's out-of-line operators (as physics_calls.h, which this file cannot include: unitGetActions differs)
f32 physicsGetGravityStep();
int unitIsInSensorBand(cUnit* unit, cUnit* other);
void* unitGetActions(cUnit* unit);                              // the unit's actions (script_calls.h)
int unitHasLocalPlayer(cUnit* unit);                                // cPlayerSettings
int animJointPoseFromClip(sAnimPose* pose, u32 node, int id, f32 time, u32 first, u8* blockA, u8* blockB);   // (cAnimatedModel)
// the key times of a clip
void keyTimesAdvanceTime(sKeyTimes* keys, int loop, u8* pending, u32* index, f32* time, void (*callback)(void*, void*, u32), void* data,
                         void* owner, f32 delta);
}
extern struct cTileGrid* gTileGrid;                  // the tile grid (pathTileGrid)
extern cLog* gActiveLog;
// the default range of unitsAreWithinRange and a follow distance (cOccupySeatOrder)
f32 kDefaultWithinRange = 10.0f;
f32 gFollowRangeExtra = 15.0f;

// What slot 162 of a unit returns, as the join code reads it
struct sUnitSensorKind {
  u8 pad_00[8];
  int mKind;
  u8 pad_0C[0x20 - 0xC];
  sVector4 mPoint;                              // the successor of a list of kind 2 is the nearest to it
};

// the list and vector inlines of cFollowLink.cpp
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

// ---- the pools of the order lists (cOrderLinkManager) ----

extern cMemTag gLevelTag;                                 // the level's memory tag (cGame allocates the lists' owner with it)

// the pools start empty
inline cFollowerPoolList::cFollowerPoolList() {
    clear();
}

inline cTargetNodePoolList::cTargetNodePoolList() {
    clear();
}

// cFixedPoolListBase::create (inline in cPageManager) with the level's memory tag: count nodes of size bytes, all free.
static inline void orderPoolCreate(cFixedPoolListBase& list, int count, u32 size) {
    list.mAlignment = 0x10;
    list.mElementSize = (sizeof(sPoolNode) + size + list.mAlignment) & ~list.mAlignment;
    u32 bytes = count * list.mElementSize;
    heapAlignTop(list.mAlignment, gLevelTag.mValue, 10);
    char* block = (char*)operator new[](bytes, gLevelTag, 0);
    list.mpNodes = (sPoolNode*)block;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            u32 stride = list.mElementSize;
            node->mpNext = (sPoolNode*)(block + stride);
            node->mpPrev = (sPoolNode*)(block - stride);
            node->mpOwner = &list;
            node->mSize = size;
        }
        i++;
        block += list.getElementSize();
    }
    sPoolNode* first = list.mpNodes;
    sPoolNode* freeRing = &list.mRing.mFree;
    list.mRing.mFree.mpPrev = node;
    list.mRing.mFree.mpNext = first;
    first->mpPrev = freeRing;
    list.mRing.mFree.mpPrev->mpNext = freeRing;
    list.mRing.mUsed.mpNext = &list.mRing.mUsed;
    list.mRing.mUsed.mpPrev = &list.mRing.mUsed;
    list.mRing.mpBegin = freeRing;
    list.mRing.mpEnd = freeRing;
    list.mTotal = count;
    list.mCount = 0;
}

// the pools' owner (cGame::mpOrderLinkManager, made by cGame): 20 lists of followers, 100 waypoints; ten units a call for
// orderLinksUpdate
cOrderLinkManager::cOrderLinkManager() : mpCursor(0) {
    orderPoolCreate(mFollowerPool, 20, sizeof(cFollowerList));
    orderPoolCreate(mNodePool, 100, sizeof(sTargetNode));
    mUnitsPerFrame = 10;
    mStamp = 0;
}

inline cFollowerPoolList::~cFollowerPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cFollowerPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cFollowerList* element = (cFollowerList*)mRing.mpBegin;
        delete element;
    }
}

inline cTargetNodePoolList::~cTargetNodePoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cTargetNodePoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cTargetNodePoolItem* element = (cTargetNodePoolItem*)mRing.mpBegin;
        delete element;
    }
}

u32 cFollowerPoolList::getElementSize() {
    return mElementSize;
}

u32 cTargetNodePoolList::getElementSize() {
    return mElementSize;
}

cOrderLinkManager::~cOrderLinkManager() {
    mFollowerPool.deleteAll();
    mNodePool.deleteAll();
}

cFollowerList* cOrderLinkManager::createFollowers(cFollowLink* owner) {
    return new (mFollowerPool.alloc(sizeof(cFollowerList))) cFollowerList(owner);
}

// (the node's inline constructor: sTargetNode::reset, cMovementController.h)
sTargetNode* cOrderLinkManager::createNode() {
    return new (mNodePool.alloc(sizeof(sTargetNode))) sTargetNode;
}

// whether the unit may lead or follow an order list: alive, in a state, not a player's, not linked, a character or a
// surface vehicle but not group type 8 or flag 2E8 bit 0, a carrier only by its seats' slot 345, and with a bottom
// action that takes followers (isLinkable)
extern "C" int unitCanLinkOrders(void* self, cUnit* unit) {
    if (unit->getHealth() <= 0.0f) {
        return 0;
    }
    if (!unit->State) {
        return 0;
    }
    if (unit->mpPlayer) {
        return 0;
    }
    if (unit->mOrderLink.mJoinDelay) {
        return 0;
    }
    if (!unit->isKindOf(&cCharacter::sClass) && !unit->isKindOf(&cSurfaceVehicle::sClass)) {
        return 0;
    }
    if (unit->getGroupType() == 8) {
        return 0;
    }
    if (unit->mFlags2E8 & 1) {
        return 0;
    }
    if (unit->isKindOf(&cUnitCarrier::sClass) && !unit->getSeats()->hasDriver()) {
        return 0;
    }
    cOrder* action = actionStackFindBottomAction((cActionStack*)unitGetActions(unit));
    if (!action || !action->isLinkable()) {
        return 0;
    }
    return 1;
}

template class cFixedPoolList<cTargetNodePoolItem>;
template class cFixedPoolList<cFollowerList>;

void cOrderLinkManager::reset() {
    mStamp = 0;
    mpCursor = 0;
}

// the world list's objects as the linking reads them
struct sListedUnit : public cListedObject {
    cUnit* mpUnit;
};

static inline cListedObject* nextListed(cListedObject* object) {
    return linkOf(object)->mNext->object();
}

// the cursor at the list's end
static inline bool cursorAt(const cOrderLinkManager* links, const cListedObject* end) { return links->mpCursor == end; }

// the world list's end
static inline cListedObject* worldListEnd() { return gUnitPoolList.mpEnd; }

// takes up to mUnitsPerFrame linkable units from the world list and tries every pair, then the rest of the list
// against them; the walk goes on from there in the next call
extern "C" void orderLinksUpdate(cOrderLinkManager* links) {
    int count = 0;
    if (!links->mpCursor || links->mStamp != gUnitPoolList.mStamp) {
        links->mpCursor = gUnitPoolList.mpFirst;
        links->mStamp = gUnitPoolList.mStamp;
    }
    cUnit* units[50];
    cUnit* unit;
    cUnit* other;
    cListedObject* end = worldListEnd();
    while (count < links->mUnitsPerFrame) {
        if (links->mpCursor == end) {
            break;
        }
        unit = static_cast<sListedUnit*>(links->mpCursor)->mpUnit;
        if (unit && (u32)unit->mOrderLink.getLinkKind() <= 1 && unitCanLinkOrders(links, unit)) {
            units[count++] = unit;
        }
        links->mpCursor = nextListed(links->mpCursor);
    }
    for (int i = 0; i < count - 1; i++) {
        unit = units[i];
        for (int j = i + 1; j < count; j++) {
            other = units[j];
            if (unit->mOrderLink.getLinkKind() != 2 && other->mOrderLink.getLinkKind() != 2) {
                links->tryLink(unit, other);
            }
        }
    }
    if (!cursorAt(links, end)) {
        cListedObjectIterator it(links->mpCursor);
        do {
            other = static_cast<sListedUnit*>(*it)->mpUnit;
            ++it;
            if (other && (u32)other->mOrderLink.getLinkKind() <= 1 && unitCanLinkOrders(links, other)) {
                for (int j = 0; j < count; j++) {
                    unit = units[j];
                    if (unit->mOrderLink.getLinkKind() != 2 && other->mOrderLink.getLinkKind() != 2 && other != unit) {
                        links->tryLink(unit, other);
                    }
                }
            }
        } while (*it != end);
    } else {
        links->mpCursor = gUnitPoolList.mpFirst;
    }
}

// ---- joining orders: the units' order links ----

// links two units' orders when they act together, both exist for each other and the line between them can be
// travelled (tileGridGetHighestCostOnLine under FLT_MAX): two free orders make a list, a free one joins the other's
// list (orderJoinList, unless unitOtherStandsAboveOnObject holds), two leaders merge (orderMergeLists)
void cOrderLinkManager::tryLink(cUnit* a, cUnit* b) {
    if (unitsActTogether(a, b)) {
        cFollowLink* linkA = &a->mOrderLink;
        cFollowLink* linkB = &b->mOrderLink;
        if (unitIsInSensorBand(a, a) && unitIsInSensorBand(b, b) && unitIsInSensorBand(a, b) && unitIsInSensorBand(b, a)) {
            int kindA = linkA->getLinkKind();
            int kindB = linkB->getLinkKind();
            cPathWorldQuery query(a->getPosition(), b->getPosition(), a->getModel()->mpResource->mSize, a->getPathFindingMaxGradient(), a->getPathFindingMinWaterDepth(), a->getPathFindingMaxWaterDepth());
            if (tileGridGetHighestCostOnLine(gTileGrid, &query, &a->getPosition(), &b->getPosition()) != 3.402823466e+38f) {
                if (kindA == 0) {
                    if (kindB == 0) {
                        orderLinkLeaderAndFollower(this, a, b);
                    } else if (kindB == 1) {
                        if (!unitOtherStandsAboveOnObject(a, b)) {
                            orderJoinList(this, a, b);
                        }
                    }
                } else if (kindB == 0) {
                    if (!unitOtherStandsAboveOnObject(b, a)) {
                        orderJoinList(this, b, a);
                    }
                } else if (kindB == 1) {
                    orderMergeLists(this, a, b);
                }
            }
        }
    }
}

extern "C" int unitsAreAllied(cNetObject* a, cNetObject* b) {
    return unitOwnersAreAllied(a, b);
}

// the same unit, or allies under the same leader, or allies whose first real actions are of one kind 3..5 on close targets
extern "C" int unitsActTogether(cUnit* a, cUnit* b) {
    if (a == b) {
        return 1;
    }
    if (!unitsAreAllied(reinterpret_cast<cNetObject*>(a), reinterpret_cast<cNetObject*>(b))) {
        return 0;
    }
    if (a->mOrderLink.mpFollowing) {
        a = a->mOrderLink.mpFollowing->mpOwner->mpUnit;
    }
    if (b->mOrderLink.mpFollowing) {
        b = b->mOrderLink.mpFollowing->mpOwner->mpUnit;
    }
    if (a == b) {
        return 1;
    }
    cOrder* actionA = actionStackFindFirstVf60NotOne(unitGetActionStack(a));
    cOrder* actionB = actionStackFindFirstVf60NotOne(unitGetActionStack(b));
    if (!actionA || !actionB) {
        return 0;
    }
    int kind = actionA->getLinkGroup();
    if (kind == actionB->getLinkGroup()) {
        if ((kind == 3 || kind == 4 || kind == 5) && targetRefsAreClose(&actionA->mTarget, &actionB->mTarget)) {
            return 1;
        }
        return 0;
    }
    return 0;
}

// whether the units' ground distance is under distance (negative: the default) plus their spheres and extents
extern "C" int unitsAreWithinRange(cUnit* a, cUnit* b, f32 distance) {
    if (distance < 0.0f) {
        f32 defaultRange = kDefaultWithinRange;
        distance = defaultRange;
    }
    sFlatPoint positionA(a->mPosition.x, a->mPosition.z);
    sFlatPoint positionB(b->mPosition.x, b->mPosition.z);
    sVectorXZ offset;
    offset = positionA - positionB;
    f32 radiusA = a->getCollisionModel()->mBoundingRadius;
    f32 radii = radiusA + b->getCollisionModel()->mBoundingRadius;
    f32 extentA = a->getExtraRadius();
    f32 range = distance + mathTwiceAPlusB(radii, extentA + b->getExtraRadius());
    return offset.x * offset.x + offset.z * offset.z < range * range;
}

extern "C" int orderHasNearFollowerOfSensorKind3(cFollowLink* order, sOrderList* list) {
    int found = 0;
    cFollowLink* node = list->mpNext;
    if (&node->mLinks == list) {
        node = 0;
    }
    while (node && !found) {
        if (unitsAreWithinRange(order->mpUnit, node->mpUnit, -1.0f)) {
            if (((sUnitSensorKind*)node->mpUnit->getMoveController())->mKind == 3) {
                found = 1;
            }
        }
        node = node->mLinks.mpNext;
        if (&node->mLinks == list) {
            node = 0;
        }
    }
    return found;
}

// whether a leads b: a player-led unit (unitHasLocalPlayer) before the others, then the lower group priority, then the one
// nearer to the target of a's bottom action
extern "C" int orderIsFirstUnitLeader(void* self, cUnit* a, cUnit* b) {
    if (unitHasLocalPlayer(a) && !unitHasLocalPlayer(b)) {
        return 1;
    }
    if (!unitHasLocalPlayer(a) && unitHasLocalPlayer(b)) {
        return 0;
    }
    int priorityA = getOrderPriority(a->getGroupType());
    int priorityB = getOrderPriority(b->getGroupType());
    if (priorityA < priorityB) {
        return 1;
    }
    if (priorityA == priorityB) {
        sFlatPoint positionA(a->mPosition.x, a->mPosition.z);
        sFlatPoint positionB(b->mPosition.x, b->mPosition.z);
        const sVector4* where = targetRefGetPosition(&actionStackFindBottomAction((cActionStack*)unitGetActions(a))->mTarget);
        sFlatPoint goal(where->x, where->z);
        sVectorXZ offsetA = positionA - goal;
        sVectorXZ offsetB = positionB - goal;
        return offsetA.x * offsetA.x + offsetA.z * offsetA.z < offsetB.x * offsetB.x + offsetB.z * offsetB.z;
    }
    return 0;
}

extern "C" void orderLinkLeaderAndFollower(void* self, cUnit* a, cUnit* b) {
    if (unitsAreWithinRange(a, b, -1.0f)) {
        cFollowLink* leader;
        cFollowLink* follower;
        if (orderIsFirstUnitLeader(self, a, b)) {
            leader = &a->mOrderLink;
            follower = &b->mOrderLink;
        } else {
            leader = &b->mOrderLink;
            follower = &a->mOrderLink;
        }
        leader->createFollowers();
        follower->follow(leader);
    }
}

extern "C" void orderJoinList(void* self, cUnit* a, cUnit* b) {
    int near = unitsAreWithinRange(a, b, -1.0f);
    bool join = near | orderHasNearFollowerOfSensorKind3(&a->mOrderLink, &b->mOrderLink.mpFollowers->mListB);
    if (join) {
        if (orderIsFirstUnitLeader(self, a, b)) {
            a->mOrderLink.createFollowers();
            b->mOrderLink.replaceWith(&a->mOrderLink);
        } else {
            a->mOrderLink.follow(&b->mOrderLink);
        }
    }
}

// the bool kept as orderJoinList's
extern "C" void orderMergeLists(void* self, cUnit* a, cUnit* b) {
    cFollowLink* first;
    cFollowLink* second;
    if (orderIsFirstUnitLeader(self, a, b)) {
        first = &a->mOrderLink;
        second = &b->mOrderLink;
    } else {
        first = &b->mOrderLink;
        second = &a->mOrderLink;
    }
    int near = unitsAreWithinRange(a, b, -1.0f);
    bool merge = near | orderHasNearFollowerOfSensorKind3(second, &first->mpFollowers->mListB);
    if (merge) {
        second->replaceWith(first);
    }
}
