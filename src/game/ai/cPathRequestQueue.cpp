// The order followers and the owner of the movement orders (cPathRequestQueue, its pool of requests).
#include "game/cAnimatedModel.h"        // before script_calls.h, whose partial cAnimatedModel yields to it
#include "game/cObject.h"
#include "game/pathTileGrid.h"
#include "game/net/cPathWorld.h"
#include "game/net/cGame.h"
#include "game/gNoObject.h"
#include "game/cMovementController.h"
#include "game/cPhysicsObject.h"
#include "game/msgQueue.h"
#include "game/cWorldObject.h"
#include "game/cScriptManager.h"
#include "game/cUnit.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cPathRequestQueue.h"
#include "game/net/placement_new.h"
#include "game/cPathWorldQuery.h"
#include "game/sControlOrder.h"
#include "game/cDestroyableObject.h"
#include "game/sDestroyBase.h"
#include "game/cProbeHit.h"
#include "game/cGroundProbe.h"
#include "game/cWorld.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/script_calls.h"
#include "MSL/cmath"
#include "game/cXmlReader.h"
#include "game/cGUIListBoxLine.h"
#include "game/cWaypoint.h"
#include "game/cPathObjectPoolEntry.h"
#include "game/cPathObjectPool.h"
#include "game/sNodeTagQuery.h"
#include "game/cPathSearchNode.h"
#include "game/cLog.h"
#include "game/cFilePath.h"
#include "game/cFxString8Buf.h"
#include "game/cMapZone.h"
#include "game/cCoastZone.h"
#include "game/cNogoHintZone.h"
#include "game/cZonePoolEntry.h"
#include "game/cSceneryCluster.h"
#include "game/sSceneryPiece.h"
#include "game/cGrowPoolLists.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cSceneryClusterPoolEntry.h"
#include "game/cCapturePoint.h"
#include "game/cCapturePointBase.h"
#include "game/collision_tests.h"
#include "game/sSegment.h"
#include "game/sCapsule.h"
#include "game/zoneProjection.h"
#include "game/sSphere.h"
#include "game/sHeapArena.h"
#include "game/sTileMarker.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/pathSearchShared.h"
#include "game/cPathSearch.h"

extern "C" void orderFollowerReleaseOrders(sOrderFollower* follower) {
    for (int i = 0; i < 2; i++) {
        if (follower->mpOrders[i]) {
            pathWorldReleaseOrder(gGame.mpPathWorld, follower->mpOrders[i]);
            follower->mpOrders[i] = 0;
            follower->mbOrderEnding[i] = 0;
        }
    }
    follower->mCurrent = -1;
    follower->mRequestArg = 0;
    follower->mbHasQuery = 0;
}

// getters of an order's path
static inline sOrderPath* pathOfOrder(sControlOrder* order) {
    return &order->mPath;
}

static inline sControlOrder* orderInSlot(sOrderFollower* follower, int slot) {
    return follower->mpOrders[slot];
}

// the order is a move order (kind 2) along a path of type 2
static inline bool isMoveAlongType2(const sControlOrder* order) {
    return order->mKind == 2 && order->mPath.mType == 2;
}

// true when the current order was given up for the other
extern "C" int orderFollowerUpdatePosition(sOrderFollower* const follower, u16 index, const sVector4* position, const sVector4* aim, const sTileRef* ground, int arg) {
    cPathWorldQuery* query = &follower->mQuery;
    if (follower->mbHasQuery) {
        sTileRef tile = *ground;
        psCopyVec4HiFirst(&query->mStart, position);
        query->mStartTile = tile;
        query->mpStartEdge = reinterpret_cast<sPathGraphEdge*>(arg);
    }
    for (int i = 0; i < 2; i++) {
        sControlOrder* order = follower->mpOrders[i];
        if (order && order->mKind == 0) {
            sTileRef copy = *ground;
            orderSetPositionAndTile(order, position, &copy, arg);
        }
    }
    int current = follower->mCurrent;
    if (current == -1) {
        if (follower->mbHasQuery) {
            orderFollowerRenewSlotOrder(follower, 0);
            follower->mCurrent = 0;
            return 1;
        }
        return 0;
    }
    int other = current == 0 ? 1 : (current == 1 ? 0 : -1);
    sControlOrder* otherOrder = orderInSlot(follower, other);
    if (otherOrder && !follower->mbOrderEnding[other]) {
        if (isTravelOrder(otherOrder) || isMoveAlongType2(otherOrder)) {
            orderFollowerReleaseSlot(follower, current);
            follower->mCurrent = other;
            return 1;
        }
    }
    sControlOrder* order = orderInSlot(follower, current);
    if (order) {
        if (isMoveAlongType2(order)) {
            if (order->mbPathReachesDestination) {
                sVector4 here = *position;
                u16 leg = index;
                f32 range = 120.0f;
                f32 walked = orderWalkAlongPath(follower->mpOrders[follower->mCurrent], &here, &leg, 0, range);
                if (walked < range - 0.1f) {
                    follower->mbOrderEnding[follower->mCurrent] = 1;
                }
            } else {
                sVector4 last;
                pathItemGetPosition(pathOfOrder(order)->getLastItem(), &last, 0);
                sVector4 delta = psSub3(*position, last);
                f32 radius = query->mRadius;
                f32 reach = 16.0f + radius;
                if (delta.x * delta.x + delta.z * delta.z < reach * reach) {
                    follower->mbOrderEnding[follower->mCurrent] = 1;
                }
            }
        }
        if (follower->mbOrderEnding[follower->mCurrent]) {
            orderFollowerRenewSlotOrder(follower, other);
        } else if (!pathQueryIsPositionNearDestination(queryOfOrder(follower->mpOrders[follower->mCurrent]), 8.0f, aim)) {
            orderFollowerRenewSlotOrder(follower, other);
        }
    } else {
        orderFollowerRenewSlotOrder(follower, current);
    }
    return 0;
}

extern "C" void orderFollowerFlagKind2Order(sOrderFollower* follower) {
    u32 current = follower->mCurrent;
    if (current > 1) {
        return;
    }
    if (follower->mpOrders[current]->mKind != 2) {
        return;
    }
    follower->mbOrderEnding[current] = 1;
}

// also sets mbHasQuery (ready for orders) and the argument for pathWorldRequestOrder
extern "C" void orderFollowerCopyQuery(sOrderFollower* follower, const cPathWorldQuery* query, int arg) {
    follower->mQuery = *query;
    follower->mbHasQuery = 1;
    follower->mRequestArg = arg;
}

static inline int orderSlot(int index) {
    index = index < 2 ? index : 2;
    return index > 0 ? index : 0;
}

extern "C" void orderFollowerRenewSlotOrder(sOrderFollower* follower, int index) {
    int slot = orderSlot(index);
    sControlOrder* order = follower->mpOrders[slot];
    if (!order || order->mKind == 2) {
        orderFollowerReleaseSlot(follower, slot);
        follower->mpOrders[slot] = pathWorldRequestOrder(gGame.mpPathWorld, &follower->mQuery, follower->mRequestArg);
        follower->mbOrderEnding[slot] = 0;
    }
}

extern "C" void orderFollowerReleaseSlot(sOrderFollower* follower, int index) {
    int slot = orderSlot(index);
    sControlOrder* order = follower->mpOrders[slot];
    if (order) {
        pathWorldReleaseOrder(gGame.mpPathWorld, order);
        follower->mpOrders[slot] = 0;
        follower->mbOrderEnding[slot] = 0;
    }
}

// ---- the owner of the movement orders and its pool ----

// the owner of the movement orders: two empty lists and a pool of 100 orders
cPathRequestQueue::cPathRequestQueue() : mpCurrent(0) {
    cMemTag heap;
    heap.mValue = reinterpret_cast<sAllocHeader*>(this)[-1].mHeap;
    int count = 100;
    u32 size = sizeof(cPathRequest);
    u32 align = 0x10;
    mPool.mAlignment = align;
    mPool.mElementSize = (sizeof(sPoolNode) + size + mPool.mAlignment) & ~mPool.mAlignment;
    sPoolNode* node = 0;
    int i;
    char* block;
    u32 bytes;
    bytes = count * mPool.mElementSize;
    heapAlignTop(align, heap.mValue, 10);
    block = (char*)operator new[](bytes, heap, 1);
    mPool.mpNodes = (sPoolNode*)block;
    for (i = 0; i < count;) {
        node = (sPoolNode*)block;
        if (node) {
            u32 step = mPool.mElementSize;
            node->mpNext = (sPoolNode*)(block + step);
            node->mpPrev = (sPoolNode*)(block - step);
            node->mpOwner = &mPool;
            node->mSize = size;
        }
        i++;
        block += mPool.getElementSize();
    }
    sPoolNode* first = mPool.mpNodes;
    sPoolNode* freeRing = &mPool.mRing.mFree;
    mPool.mRing.mFree.mpPrev = node;
    mPool.mRing.mFree.mpNext = first;
    first->mpPrev = freeRing;
    mPool.mRing.mFree.mpPrev->mpNext = freeRing;
    mPool.mRing.mUsed.mpNext = &mPool.mRing.mUsed;
    mPool.mRing.mUsed.mpPrev = &mPool.mRing.mUsed;
    mPool.mRing.mpBegin = freeRing;
    mPool.mRing.mpEnd = freeRing;
    mPool.mTotal = count;
    mPool.mCount = 0;
}

extern "C" sControlOrder* orderOwnerCreateOrder(cPathRequestQueue* owner, cPathWorldQuery* query, int age) {
    cPathRequest* element = new (owner->mPool.alloc(sizeof(cPathRequest))) cPathRequest(query, age);
    if (element) {
        orderOwnerPushWaiting(owner, element);
        return &element->mOrder;
    }
    return 0;
}

extern "C" void orderOwnerReleaseOrder(cPathRequestQueue* owner, sControlOrder* order) {
    cPathRequest* current = owner->mpCurrent;
    if (current && &current->mOrder == order) {
        delete current;
        owner->mpCurrent = 0;
    } else if (!orderOwnerDeleteFromList(owner, order, &owner->mListB)) {
        orderOwnerDeleteFromList(owner, order, &owner->mListA);
    }
}

extern "C" void orderOwnerPushWaiting(cPathRequestQueue* owner, cPathRequest* element) {
    cPathRequest* first = owner->mListA.mpNext;
    element->mpNext = first;
    element->mpPrev = reinterpret_cast<cPathRequest*>(owner);
    owner->mListA.mpNext = element;
    first->mpPrev = element;
}

extern "C" int orderOwnerDeleteFromList(cPathRequestQueue* owner, sControlOrder* order, sOrderNodeList* list) {
    cPathRequest* node = list->mpNext;
    if (reinterpret_cast<sOrderNodeList*>(&node->mpNext) == list) {
        node = 0;
    }
    while (node) {
        if (&node->mOrder == order) {
            cPathRequest* next = node->mpNext;
            node->mpPrev->mpNext = next;
            next->mpPrev = node->mpPrev;
            node->mpNext = 0;
            node->mpPrev = 0;
            delete node;
            return 1;
        }
        node = node->mpNext;
        if (reinterpret_cast<sOrderNodeList*>(&node->mpNext) == list) {
            node = 0;
        }
    }
    return 0;
}

extern "C" sControlOrder* orderOwnerTakeNextWaiting(cPathRequestQueue* owner) {
    cPathRequest* first = owner->mListA.mpNext;
    if (first == reinterpret_cast<cPathRequest*>(owner)) {
        return 0;
    }
    sOrderNodeList* links = reinterpret_cast<sOrderNodeList*>(&first->mpNext);
    cPathRequest* oldest = links == &owner->mListA ? 0 : first;
    cPathRequest* marked = 0;
    cPathRequest* node = links == &owner->mListA ? 0 : first;
    while (node) {
        if (node->mOrder.mQuery.mbIgnoreNogo) {
            marked = node;
        }
        if (node->mAge > oldest->mAge) {
            oldest = node;
        }
        node->mAge++;
        node = node->mpNext;
        if (reinterpret_cast<sOrderNodeList*>(&node->mpNext) == &owner->mListA) {
            node = 0;
        }
    }
    if (marked) {
        oldest = marked;
    }
    cPathRequest* next = oldest->mpNext;
    oldest->mpPrev->mpNext = next;
    next->mpPrev = oldest->mpPrev;
    oldest->mpNext = 0;
    oldest->mpPrev = 0;
    owner->mpCurrent = oldest;
    return &oldest->mOrder;
}

extern "C" void orderOwnerMoveCurrentToListB(cPathRequestQueue* owner) {
    cPathRequest* first;
    cPathRequest* current = owner->mpCurrent;
    first = owner->mListB.mpNext;
    current->mpNext = first;
    current->mpPrev = reinterpret_cast<cPathRequest*>(reinterpret_cast<u8*>(owner) + 8);
    owner->mListB.mpNext = current;
    first->mpPrev = current;
    owner->mpCurrent = 0;
}

inline cPathRequestPool::~cPathRequestPool() {
    if (mpNodes) {
        deleteAll();
    }
}

void cPathRequestPool::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cPathRequest* element = (cPathRequest*)mRing.mpBegin;
        delete element;
    }
}

cPathRequest::~cPathRequest() {
}

u32 cPathRequestPool::getElementSize() {
    return mElementSize;
}

template class cFixedPoolList<cPathRequest>;

cPathRequestQueue::~cPathRequestQueue() {
}
