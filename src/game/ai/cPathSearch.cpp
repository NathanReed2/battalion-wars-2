// The path search of the AI (cPathSearch, its nodes and lists) and the movement orders (sControlOrder, its vtable
// gOrderVtable). cPathWorld and the order followers / cPathRequestQueue are files of their own.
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
#include "game/cLevelLoader.h"
#include "game/fxString.h"
#include "game/pathSearchKeys.h"
#include "game/pathTileCostCache.h"

void* gOrderVtable[3] = {0, 0, (void*)orderDestruct}; // the vtable of the order class (slot 0: orderDestruct)

cPathSearch::cPathSearch() {
    mpOrder = 0;
    mpBest = 0;
    mBestCost = 0.0f;
    emptyKey(mStartKey);
    emptyKey(mGoalKey);
    mSteps = 0;
    mbLandOnly = 0;
    mpPool = new (gLevelTag, 1) sPathSearchNodePool(0x2EE0);
    mpOpen = new (gLevelTag, 1) sPathSearchList(mpPool);
    mpClosed = new (gLevelTag, 1) sPathSearchHashTable(500, mpPool);
    mpFree = new (gLevelTag, 1) sPathSearchList(mpPool);
    mpFree->fillFromPool();
}

cPathSearch::~cPathSearch() {
    delete mpOpen;
    delete mpClosed;
    delete mpFree;
    delete mpPool;
}

extern "C" void pathSearchForgetOrder(cPathSearch* holder, sControlOrder* order) {
    if (order == holder->mpOrder) {
        holder->mpOrder = 0;
    }
}

extern "C" int pathSearchStartOrRun(cPathSearch* holder, sControlOrder* order, int arg) {
    if (order != holder->mpOrder && pathSearchStart(holder, order)) {
        return 1;
    }
    return pathSearchRun(holder, arg);
}

// returns 1 when the search ended at once
extern "C" int pathSearchStart(cPathSearch* holder, sControlOrder* __restrict order) {
    pathSearchListDrainInto(holder->mpOpen, holder->mpFree);
    pathSearchListTableDrainInto(holder->mpClosed, holder->mpFree);
    holder->mpOrder = order;
    holder->mpBest = 0;
    holder->mBestCost = 0.0f;
    holder->mSteps = 0;
    cPathWorldQuery* query = orderGetQuery(order);
    pathSearchMakeKeyOfQueryPosition(holder, &holder->mStartKey, query);
    if (!pathKeyIsSet(&holder->mStartKey)) {
        pathSearchEnd(holder, 3, 0, 0);
        return 1;
    }
    cPathSearchNode* node = pathSearchListPopFront(holder->mpFree);
    if (queryHasNoDestination(orderGetQuery(holder->mpOrder)) != 1) {
        pathSearchNodeInit(node, &holder->mStartKey, holder->mpPool, 0, 0.0f, queryGetDestination(query));
        orderSetPathReachesDestination(holder->mpOrder, pathSearchMakeKeyOfQueryDestination(holder, &holder->mGoalKey, query));
        if (pathKeyIsEqual(&holder->mStartKey, &holder->mGoalKey)) {
            pathSearchCloseNode(holder, node);
            pathSearchEnd(holder, 1, node, 0);
            return 1;
        }
        if (pathKeyIsTile(&holder->mStartKey) && pathKeyIsTile(&holder->mGoalKey)) {
            cPathWorldQuery probe(*orderGetQuery(holder->mpOrder));
            querySetAvoidPathNodeTiles(&probe, 1);
            cTileGrid* grid = tileGridGetGlobal();
            sVector4 goal;
            pathItemGetPosition((sPathItem*)&holder->mGoalKey, &goal, 1);
            if (tileGridGetQueryLineCost(static_cast<sZoneSet*>(grid), &probe, 0, &goal) != 3.402823466e+38f) {
                pathSearchNodeInit(node, &holder->mGoalKey, holder->mpPool, 0, 0.0f, 0);
                pathSearchCloseNode(holder, node);
                pathSearchEnd(holder, 1, node, 0);
                return 1;
            }
        }
        holder->mbLandOnly = !queryGetWaterMode(orderGetQuery(order));
    } else {
        pathSearchNodeInit(node, &holder->mStartKey, holder->mpPool, 0, 0.0f, 0);
        holder->mbLandOnly = 0;
    }
    pathSearchListPushFront(holder->mpOpen, node);
    return 0;
}

sPathKey gPathSearchNeighbours[12];  // the neighbours of the node being expanded (pathSearchRun)
s8 gPathNeighbourKeysCleared; // they are emptied (sbss)

// returns 1 when the search ended
extern "C" int pathSearchRun(cPathSearch* holder, int budget) {
    if (!holder->mpOrder) {
        return 1;
    }
    cPathWorldQuery* query = orderGetQuery(holder->mpOrder);
    int done = 0;
    while (budget-- > 0) {
        cPathSearchNode* node = pathSearchListPopFront(holder->mpOpen);
        pathSearchCloseNode(holder, node);
        sPathKey* key = pathSearchNodeGetKey(node);
        if (queryHasNoDestination(query) == 1) {
            if (!pathKeyGetClass(key)) {
                pathSearchEnd(holder, 1, node, 0);
                done = 1;
                break;
            }
        } else if (pathKeyIsEqual(&holder->mGoalKey, key) || pathKeyIsNearQueryDestination(key, query, 0.0f)) {
            pathSearchEnd(holder, 1, node, 0);
            done = 1;
            break;
        }
        if (!gPathNeighbourKeysCleared) {
            sPathKey* slot = gPathSearchNeighbours;
            do {
                pathKeyClear(slot);
                slot++;
            } while (slot < gPathSearchNeighbours + 12);
            gPathNeighbourKeysCleared = 1;
        }
        int count = pathKeyGetNeighbours(pathSearchNodeGetKey(node), gPathSearchNeighbours);
        u32 work = 0;
        for (int i = 0; i < count; i++) {
            int cost = 0;
            sPathKey* neighbour = &gPathSearchNeighbours[i];    // one pointer for the const and the plain parameters
            f32 stepCost = pathKeyGetStepCost(neighbour, pathSearchNodeGetKey(node), query, &cost);
            work += cost;
            if (3.402823466e+38f == stepCost) {
                continue;
            }
            if (pathSearchListTableFindKey(holder->mpClosed, neighbour)) {
                continue;
            }
            cPathSearchNode* queued = pathSearchListFindKey(holder->mpOpen, neighbour);
            if (queued) {
                f32 total = stepCost + pathSearchNodeGetCost(node);
                if (!(total < pathSearchNodeGetCost(queued))) {
                    continue;
                }
                pathSearchListRecycleNode(holder->mpOpen, queued, holder->mpFree);
            }
            cPathSearchNode* next = pathSearchListPopFront(holder->mpFree);
            if (!next) {
                if (!pathSearchListIsEmpty(holder->mpOpen)) {
                    pathSearchListRecycleNode(holder->mpOpen, pathSearchListGetBack(holder->mpOpen), holder->mpFree);
                    next = pathSearchListPopFront(holder->mpFree);
                } else {
                    if (holder->mpBest) {
                        pathSearchEnd(holder, 2, holder->mpBest, 0);
                    } else {
                        pathSearchEnd(holder, 3, 0, 0);
                    }
                    done = 1;
                    break;
                }
            }
            if (queryHasNoDestination(orderGetQuery(holder->mpOrder)) != 1) {
                pathSearchNodeInit(next, neighbour, holder->mpPool, node, stepCost, queryGetDestination(query));
            } else {
                pathSearchNodeInit(next, neighbour, holder->mpPool, node, stepCost, 0);
            }
            pathSearchListInsertSorted(holder->mpOpen, next);
        }
        if (done) {
            break;
        }
        budget -= work / 200;
        if (pathSearchListIsEmpty(holder->mpOpen)) {
            if (holder->mpBest) {
                pathSearchEnd(holder, 1, holder->mpBest, 1);
            } else {
                pathSearchEnd(holder, 3, 0, 0);
            }
            done = 1;
            break;
        }
    }
    holder->mSteps++;
    if (!done && holder->mSteps > 90) {
        if (holder->mpBest) {
            pathSearchEnd(holder, 2, holder->mpBest, 0);
        } else {
            pathSearchEnd(holder, 3, 0, 0);
        }
        done = 1;
    }
    return done;
}

// status 1 found, 2 partial, 3 none
extern "C" inline void pathSearchEnd(cPathSearch* holder, int status, cPathSearchNode* last, int flag) {
    sOrderPath* path;
    sControlOrder* order = holder->mpOrder;
    if (order) {
        path = &order->mPath;
        int count = 0;
        if (status != 3) {
            if (order->mQuery.mbNoDestination != 1) {
                for (cPathSearchNode* node = last; node;) {
                    node = holder->mpPool->at(node->mParentIndex);
                    count++;
                }
                int total = count;
                if ((int)(u16)count > 60) {
                    status = 2;
                    count = 60;
                }
                int reached;
                if (status == 2) {
                    reached = sameKey(last->mKey, holder->mStartKey);
                } else {
                    reached = (flag | order->mQuery.mbEndClipped) != 0;
                }
                path->mItems[60].mType = reached;
                cPathSearchNode* node;
                int index = (u16)total - 1;
                for (node = last; node;) {
                    if (index < 60) {
                        orderPathSetItemKey(path, index, &node->mKey);
                    }
                    node = holder->mpPool->at(node->mParentIndex);
                    index--;
                }
            } else {
                count = 1;
                orderPathSetItemKey(path, 0, &last->mKey);
                path->mItems[60].mType = 0;
            }
        }
        u8 length = count;
        if (length > 60) {
            length = 60;
        }
        path->mCount = length;
        path->mType = status;
        if (status != 3 && order->mQuery.mbNoDestination != 1) {
            orderShortenPath(holder->mpOrder);
        }
    }
    holder->mpOrder = 0;
}

extern "C" inline void pathSearchMakeKeyOfQueryPosition(cPathSearch* holder, sPathKey* key, const cPathWorldQuery* query) {
    sTileRef tile;
    tile.mpTile = 0;
    tile.mSubTile = 0;
    sPathGraphEdge* edge = 0;
    f32 water = gWorld->mWaterLevel;
    f32 ground = getTerrainHeight(0, query->mStart.x, query->mStart.z);
    f32 surface = ground - water >= 0.0f ? ground : water;
    bool useStart;
                                // (`= false` here 98.82)
    bool low = query->mStart.y < surface + 3.0f;
    useStart = false;
    sTileRef start = valueOf(query->mStartTile);
    if (start.mpTile && low) {
        useStart = true;
    }
    if (useStart) {
        sTileRef copy = start;
        tile = copy;
    } else if (query->mpStartEdge) {
        edge = query->mpStartEdge;
    } else {
        if (low) {
            sTileRef found;
            sTileRef near = tileGridFindCrossableTileNear(gTileGrid, query, 4.0f, &query->mStart);
            found.mpTile = near.mpTile;
            found.mSubTile = near.mSubTile;
            tile = found;
        }
        if (!tile.mpTile) {
            edge = pathGraphFindEdgeNearForQuery(gPathGraph, 5.0f, &query->mStart, query);
        }
        if (!edge) {
            sTileRef found;
            f32 radius = query->mRadius;
            sTileRef near = tileGridFindCrossableTileNear(gTileGrid, query, 10.0f + radius, &query->mStart);
            found.mpTile = near.mpTile;
            found.mSubTile = near.mSubTile;
            tile = found;
            if (!tile.mpTile) {
                sTileRef fallback = query->mStartTile;
                tile = fallback;
            }
        }
    }
    if (valueOf(tile.mpTile)) {
        key->mId = keyOfTile(tile);
        key->mType = 1;
    } else if (edge) {
        key->mId = indexOfNode(pathEdgeChooseNearerNode(edge, &query->mEnd));
        key->mType = 2;
    } else {
        key->mType = 0;
        key->mId = -1;
    }
}

// returns 1 when the destination lies in the key's tile
extern "C" inline bool pathSearchMakeKeyOfQueryDestination(cPathSearch* holder, sPathKey* key, cPathWorldQuery* query) {
    sTileRef destination;
    sTileRef tile;
    if (!query->mbIgnoreNogo) {
        sVector4 from = query->mStart;
        sVector4 to = query->mEnd;
        if (nogoZoneProjectPosition(&to, query)) {
            psCopyVec4HiFirst(&query->mEnd, &to);
            query->mbEndClipped = 1;
        }
    }
    sPathGraphEdge* edge = pathGraphFindEdgeNearForQuery(gPathGraph, 5.0f, &query->mEnd, query);
    if (edge) {
        key->mId = indexOfNode(pathEdgeChooseNearerNode(edge, &query->mEnd));
        key->mType = 2;
        return 1;
    }
    if (query->mMinWaterDepth > 0 || query->mMaxWaterDepth == 0 || query->mWaterMode == 2) {
        bool toGround = query->mMaxWaterDepth == 0 || query->mWaterMode == 2;
        sVector4 from = query->mStart;
        sVector4 to = query->mEnd;
        if (coastZoneProjectPosition(&to, &from, query, toGround)) {
            psCopyVec4HiFirst(&query->mEnd, &to);
            query->mbEndClipped = 1;
        }
    }
    f32 reach = (f32)sqrt(query->mReachSq);
    f32 radius = query->mRadius;
    sTileRef found = tileGridFindCrossableTileNear(gTileGrid, query, 20.0f + (radius + reach), &query->mEnd);
    tile.mpTile = found.mpTile;
    tile.mSubTile = found.mSubTile;
    key->mId = keyOfTile(tile);
    key->mType = 1;
    sTileRef at = pathGridGetTileAtPosition(gTileGrid, &query->mEnd);
    u8* atCell = (u8*)at.mpTile;
    destination.mSubTile = at.mSubTile;
    sTileRef keyTile = tileOfKind(key);
    return atCell == (u8*)keyTile.mpTile && destination.mSubTile == keyTile.mSubTile;
}

extern "C" inline void pathSearchCloseNode(cPathSearch* holder, cPathSearchNode* node) {
    if (!holder->mpOrder) {
        return;
    }
    if (holder->mbLandOnly || !pathKeyGetClass(&node->mKey)) {
        sVector4 position;
        pathItemGetPosition((sPathItem*)&node->mKey, &position, 0);
        psSubVec3(&position, &position, &holder->mpOrder->mQuery.mEnd);
        f32 distance = flatLengthSq(position);
        if (holder->mpBest) {
            if (distance < holder->mBestCost) {
                holder->mpBest = node;
                holder->mBestCost = distance;
            }
        } else {
            holder->mpBest = node;
            holder->mBestCost = distance;
        }
    }
    tableAdd(holder->mpClosed, node);
}

extern "C" inline void pathKeyClear(sPathKey* key) {
    key->mType = 0;
    key->mId = -1;
}

extern "C" inline int pathKeyIsSet(const sPathKey* key) {
    return key->mType != 0;
}

extern "C" inline int pathKeyIsTile(const sPathKey* key) {
    return key->mType == 1;
}

extern "C" inline int pathKeyIsEqual(const sPathKey* a, const sPathKey* b) {
    return sameKey(*a, *b);
}

cPathSearchNode::cPathSearchNode() {
    emptyKey(mKey);
    reset();
}

cPathSearchNode::~cPathSearchNode() {
    mParentIndex = 0xFFFF;
    mPrev = 0xFFFF;
    mNext = 0xFFFF;
}

extern "C" inline void pathSearchListPushFront(sPathSearchList* list, cPathSearchNode* node) {
    list->pushFront(node);
}

extern "C" inline int pathSearchListIsEmpty(const sPathSearchList* list) {
    return list->mpFront == 0;
}

extern "C" inline void pathSearchListDrainInto(sPathSearchList* from, sPathSearchList* to) {
    from->drainInto(to);
}

extern "C" inline void pathSearchListTableDrainInto(sPathSearchHashTable* table, sPathSearchList* to) {
    for (u32 i = 0; i < table->mCount; i++) {
        table->mpLists[i]->drainInto(to);
    }
}

extern "C" inline cPathSearchNode* pathSearchListPopFront(sPathSearchList* list) {
    cPathSearchNode* front = list->mpFront;
    sPathSearchNodePool* pool;
    cPathSearchNode* result = 0;
    if (front) {
        pool = list->mpPool;
        u16 nextIndex = front->mNext;
        cPathSearchNode* next = pool->at(nextIndex);
        result = front;
        if (front->mPrev != 0xFFFF) {
            pool->at(front->mPrev)->mNext = nextIndex;
        }
        if (front->mNext != 0xFFFF) {
            pool->at(front->mNext)->mPrev = front->mPrev;
        }
        front->mPrev = 0xFFFF;
        front->mNext = 0xFFFF;
        if (next) {
            list->mpFront = next;
        } else {
            list->mpFront = 0;
            list->mpBack = 0;
        }
    }
    return result;
}

extern "C" inline void pathSearchNodeInit(cPathSearchNode* node, sPathKey* key, sPathSearchNodePool* pool, cPathSearchNode* parent, f32 cost, const sVector4* reach) {
    node->mKey = *key;
    node->mParentIndex = pool->indexOf(parent);
    node->mCost = parent ? cost + parent->mCost : 0.0f;
    if (reach) {
        sVector4 position;
        const sPathKey* own = &node->mKey;
        if (own->mType == 2) {
            psCopyVec4(&position, &nodeOfKind(own)->mPosition);
        } else if (own->mType == 1) {
            sTileRef tile = tileOfKind(own);
            tileGridGetTileMiddle(gTileGrid, &position, &tile, 0);
        }
        sVector4 offset = psSub3Pairs(*reach, position);
        f64 flatLength = fastSqrtAssigned(flatLengthSq(offset));
        node->mHeuristic = (f32)flatLength * gPathHeuristicWeight;
    } else {
        node->mHeuristic = 0.0f;
    }
}

extern "C" inline f32 pathSearchNodeGetCost(const cPathSearchNode* node) {
    return node->mCost;
}

extern "C" inline sPathKey* pathSearchNodeGetKey(cPathSearchNode* node) {
    return &node->mKey;
}

extern "C" inline cPathSearchNode* pathSearchListTableFindKey(sPathSearchHashTable* table, const sPathKey* key) {
    return table->listOf(hashOfKey(*key))->find(key);
}

extern "C" inline cPathSearchNode* pathSearchListFindKey(const sPathSearchList* list, const sPathKey* key) {
    if (key->mType == 0) {
        return 0;
    }
    for (cPathSearchNode* node = list->mpFront; node; node = list->mpPool->at(node->mNext)) {
        if (sameKey(node->mKey, *key)) {
            return node;
        }
    }
    return 0;
}

extern "C" inline void pathSearchListRecycleNode(sPathSearchList* list, cPathSearchNode* node, sPathSearchList* free) {
    if (!node) {
        return;
    }
    list->remove(node);
    node->reset();
    free->pushFront(node);
}

extern "C" inline cPathSearchNode* pathSearchListGetBack(const sPathSearchList* list) {
    return list->mpBack;
}

extern "C" inline void pathSearchListInsertSorted(sPathSearchList* list, cPathSearchNode* node) {
    list->insertSorted(node);
}

// the query is at +8 of the order (pathSearchStart passes an order and uses the result as the query)
extern "C" inline cPathWorldQuery* orderGetQuery(sControlOrder* order) {
    return (cPathWorldQuery*)((u8*)order + 8);
}

extern "C" inline int queryHasNoDestination(cPathWorldQuery* query) {
    return query->mbNoDestination;
}

extern "C" inline sVector4* queryGetDestination(cPathWorldQuery* query) {
    return &query->mEnd;
}

extern "C" inline void orderSetPathReachesDestination(sControlOrder* order, bool value) {
    order->mbPathReachesDestination = value;
}

extern "C" inline void querySetAvoidPathNodeTiles(cPathWorldQuery* query, u8 value) {
    query->mbAvoidPathNodeTiles = value;
}

extern "C" inline int queryGetWaterMode(cPathWorldQuery* query) {
    return query->mWaterMode;
}

inline cPathWorldQuery::cPathWorldQuery(const cPathWorldQuery& other) : mStart(other.mStart), mEnd(other.mEnd), mRequestedEnd(other.mRequestedEnd) {
    mbEndClipped = other.mbEndClipped;
    mStartTile = other.mStartTile;
    mpStartEdge = other.mpStartEdge;
    mRadius = other.mRadius;
    mClearance = other.mClearance;
    mMaxGradient = other.mMaxGradient;
    mMinWaterDepth = other.mMinWaterDepth;
    mMaxWaterDepth = other.mMaxWaterDepth;
    mbAllowBlockedByObject = other.mbAllowBlockedByObject;
    mbPreferWaypointLinks = other.mbPreferWaypointLinks;
    mWaterMode = other.mWaterMode;
    mWaterRunMode = other.mWaterRunMode;
    mbIgnoreBounds = other.mbIgnoreBounds;
    mMaxWaterRunDistance = other.mMaxWaterRunDistance;
    mbIgnoreNogo = other.mbIgnoreNogo;
    mbNoDestination = other.mbNoDestination;
    mReachSq = other.mReachSq;
    mbLimitToStartArea = other.mbLimitToStartArea;
    mbAvoidPathNodeTiles = other.mbAvoidPathNodeTiles;
}

// 1 up to radius + 2, then jumps to 20 and falls back to 1 at distance 22
// the query is const
extern "C" f32 pathQueryComputeStartDistanceFactor(const cPathWorldQuery* query, const sVector4* position) {
    sVector4 offset = psSub3Pairs<sVector4>(*position, query->mStart);
    f32 lengthSq = offset.x * offset.x + offset.z * offset.z;
    f32 distance = fastSqrtAssigned(lengthSq);
    f32 radius = query->mRadius;
    f32 inner = 2.0f + radius;
    if (distance < inner) {
        return 1.0f;
    }
    f32 t = (distance - inner) / (gPathStartFactorRange - radius);
    t = clampByOd(t, 0.0f, 1.0f);
    return t * (1.0f - gPathStartNearFactor) + gPathStartNearFactor;
}

extern "C" int pathQueryIsPositionNearDestination(cPathWorldQuery* __restrict query, f32 radius, const sVector4* position) {
    sVector4 offset = psSub3<sVector4>(*position, query->mRequestedEnd);
    return psLengthSq3(&offset) < radius * radius;
}

extern "C" void querySetWaterMode(cPathWorldQuery* query, int value) {
    query->mWaterMode = value;
}

// an order made from a query (its own vtable, the query copied whole, no path yet)
sControlOrder::sControlOrder(cPathWorldQuery* __restrict query) : mpVtable(gOrderVtable), mQuery(*query) {
    mKind = 0;
    orderPathClear(&mPath);
    mbPathReachesDestination = 0;
    mCreationFrame = gGameFrame;
}

extern "C" void orderGetPathPosition(const sControlOrder* order, sVector4* position, u8 index, int arg, int arg2) {
    if (index >= order->mPath.mCount) {
        if (order->mbPathReachesDestination || order->mPath.mCount == 0) {
            psCopyVec4(position, &order->mQuery.mEnd);
        } else {
            pathItemGetPosition(order->mPath.getItem(order->mPath.mCount - 1), position, arg2);
        }
        return;
    }
    sPathItem* item = order->mPath.getItem(index);
    pathItemGetPosition(item, position, arg2);
    if (arg == 1 && index != 0 && index < order->mPath.mCount - 1) {
        sVector4 before;
        sVector4 after;
        sVector4 closest;
        pathItemGetPosition(order->mPath.getItem(index - 1), &before, 0);
        before.y = position->y;
        pathItemGetPosition(order->mPath.getItem(index + 1), &after, 0);
        after.y = position->y;
        segmentComputeNearestPoint(&closest, position, &before, &after);
        sVector4 offset = psSub3(closest, *position);
        f32 distance = vecLength(&offset);
        f32 reach = pathKeyGetReach((const sPathKey*)item);
        if (distance < reach) {
            psCopyVec4(position, &closest);
        } else {
            sVector4 step = psScale4(offset, reach / distance);
            psAddVec3ToPairs(position, &step);
        }
    }
}

extern "C" f32 orderWalkAlongPath(sControlOrder* order, sVector4* position, u16* index, int turn, f32 distance) {
    f32 walked = 0.0f;
    u16 count = order->mPath.mCount;
    u16 leg = *index;
    while (distance > 0.0f && leg < count) {
        sVector4 target;
        orderGetPathPosition(order, &target, leg, 0, 1);
        sVector4 offset = psSub3Pairs(target, *position);
        f32 length = fastSqrtAssigned(flatLengthSq(offset));
        if (length >= distance) {
            target.x = (target.x - position->x) * (distance / length) + position->x;
            target.z = (target.z - position->z) * (distance / length) + position->z;
            length = distance;
        } else if (turn) {
            f32 before[2];
            f32 after[2];
            orderGetLegDirections(order, position, leg, before, after);
            if (before[0] * after[0] + before[1] * after[1] < 0.0f) {
                distance = 0.1f - distance >= 0.0f ? distance : 0.1f;
            }
        }
        psCopyVec4(position, &target);
        walked += length;
        distance -= length;
        *index = leg;
        leg++;
    }
    return walked;
}

// the index is a u16 (its caller cMovementController::getLegDirections takes it as one)
extern "C" void orderGetLegDirections(sControlOrder* order, const sVector4* position, u16 index, f32* before, f32* after) {
    if (index >= order->mPath.mCount - 1) {
        orderComputeLegDirectionXZ(order, before, order->mPath.mCount - 1);
        after[0] = before[0];
        after[1] = before[1];
        return;
    }
    if (index == 0) {
        sVector4 start;
        orderGetPathPosition(order, &start, index, 0, 0);
        psSubVec3(&start, &start, position);
        before[0] = start.x;
        before[1] = start.z;
    } else {
        orderComputeLegDirectionXZ(order, before, index);
    }
    if (index < order->mPath.mCount - 2) {
        orderComputeLegDirectionXZ(order, after, index + 1);
    } else {
        after[0] = before[0];
        after[1] = before[1];
    }
}

extern "C" void orderComputeLegDirectionXZ(sControlOrder* order, f32* out, u16 index) {
    sVector4 from;
    sVector4 to;
    orderGetPathPosition(order, &from, index - 1, 0, 0);
    orderGetPathPosition(order, &to, index, 0, 0);
    out[0] = to.x - from.x;
    out[1] = to.z - from.z;
}

// sOrderPath::getItem by a byte index
static inline sPathItem* itemAtSlot(sOrderPath& path, int leg) {
    u8 slot = leg;
    if (path.mCount == 0) {
        return 0;
    }
    int last = path.mCount - 1;
    return &path.mItems[slot < last ? slot : last];
}

extern "C" u16 orderFindReachedLeg(sControlOrder* order, u16 index, const sVector4* position) {
    if (index < order->mPath.mCount) {
        for (int leg = index; leg < order->mPath.mCount; leg++) {
            sPathItem* item = itemAtSlot(order->mPath, leg);
            if (((sPathKey*)item)->mType == 2) {
                if (pathItemContainsPosition(item, position, 1)) {
                    return (u16)(leg + 1);
                }
                if (leg > 0) {
                    sPathItem* previous = itemAtSlot(order->mPath, leg - 1);
                    if (((sPathKey*)previous)->mType == 2) {
                        sPathGraphEdge* edge = pathNodeFindEdgeTo(nodeOfKindMut((sPathKey*)previous), nodeOfKindMut((sPathKey*)item));
                        if (edge && pathEdgeIsPositionNear(edge, 0.0f, gPathNodeHeightTolerance, position)) {
                            return (u16)leg;
                        }
                    }
                }
            }
        }
    }
    return index;
}

extern "C" u16 orderAdvanceLeg(sControlOrder* order, f32 radiusSq, f32 arg, int start, const sVector4* position) {
    int count = order->mPath.mCount;
    int index = start;
    if (start < count) {
        sPathItem* item = itemAtSlot(order->mPath, start);
        sVector4 point;
        pathItemGetPosition(item, &point, 0);
        if (pathItemContainsPosition(item, position, 0)) {
            index++;
        } else {
            if (flatLengthSq(psSub3Pairs(point, *position)) < radiusSq) {
                index++;
            } else if (index < count - 1) {
                sPathItem* next = itemAtSlot(order->mPath, index + 1);
                const sPathKey* itemKey = (const sPathKey*)item;
                switch (itemKey->mType) {
                case 0:
                    break;
                case 2:
                    switch (((const sPathKey*)next)->mType) {
                    case 1:
                        break;
                    case 2: {
                        sPathGraphEdge* edge = pathNodeFindEdgeTo(itemKey->mType == 2 ? nodeOfKey(itemKey) : 0, ((const sPathKey*)next)->mType == 2 ? nodeOfKey((const sPathKey*)next) : 0);
                        if (edge && pathEdgeIsPositionNear(edge, 0.0f, gPathNodeHeightTolerance, position)) {
                            index++;
                        }
                        break;
                    }
                    }
                    break;
                case 1:
                    switch (((const sPathKey*)next)->mType) {
                    case 0:
                        break;
                    case 1: {
                        sVector4 end;
                        pathItemGetPosition(next, &end, 0);
                        end.y = position->y;
                        cPathWorldQuery query(order->mQuery);
                        sTileRef tile = tileOfKind(itemKey);
                        psCopyVec4HiFirst(&query.mStart, position);
                        query.mStartTile = tile;
                        query.mpStartEdge = 0;
                        query.mbLimitToStartArea = 1;
                        // the call takes the order's own query, not the copy
                        if (tileGridGetQueryLineCost((sZoneSet*)gTileGrid, &order->mQuery, position, &end) != 3.402823466e+38f) {
                            index++;
                        }
                        break;
                    }
                    case 2:
                        if (pathItemContainsPosition(next, position, 0)) {
                            index++;
                        }
                        break;
                    }
                    break;
                }
            }
        }
    }
    return index;
}

// the order is const here; the callees take it non-const
extern "C" u16 orderSelectNextLeg(const sControlOrder* order, u16 index, const sVector4* position, f32 radiusSq, f32 arg) {
    if (order->mKind != 2) {
        return index;
    }
    u16 count = orderFindReachedLeg((sControlOrder*)order, index, position);
    if (count > index) {
        return count;
    }
    return orderAdvanceLeg((sControlOrder*)order, radiusSq, arg, index, position);
}

extern "C" u16 orderFindFirstAdvancingLeg(sControlOrder* order, u16 index, const sVector4* position, f32 radiusSq) {
    u16 count = orderFindReachedLeg(order, index, position);
    if (count > index) {
        return count;
    }
    for (u16 leg = 0; leg < order->mPath.mCount; leg++) {
        u16 found = orderAdvanceLeg(order, radiusSq, 0.0f, leg, position);
        if (found > leg) {
            return found;
        }
    }
    return index;
}

extern const u16 kTileFordMasks[4];
extern int gPathSearchBudget;

extern "C" void orderSetPositionAndTile(sControlOrder* order, const sVector4* position, const sTileRef* tile, int value) {
    if (order->mKind == 0) {
        sTileRef copy = *tile;
        psCopyVec4HiFirst(&order->mQuery.mStart, position);
        order->mQuery.mStartTile = copy;
        order->mQuery.mpStartEdge = (sPathGraphEdge*)value;
    }
}

extern "C" void orderShortenPath(sControlOrder* order) {
    if (order->mQuery.mWaterRunMode || order->mQuery.mMaxWaterRunDistance < 3.402823466e+38f) {
        if (!terrainGetWaterDepthClass(gTileGrid, &order->mQuery.mStart)) {
            int mode;
            if (order->mPath.mType == 2 && !terrainGetWaterDepthClass(gTileGrid, &order->mQuery.mEnd)) {
                mode = 0;
            } else {
                mode = order->mQuery.mWaterRunMode;
            }
            int legs = orderPathFindWaterRunStart(&order->mPath, order->mQuery.mMaxWaterRunDistance, mode);
            if (legs < order->mPath.mCount) {
                u8 count = legs;
                order->mbPathReachesDestination = 0;
                if (count > 0x3C) {
                    count = 0x3C;
                }
                order->mPath.mCount = count;
                order->mbShortened = 1;
                if (legs < 2) {
                    order->mPath.mType = 3;
                }
            }
        }
    }
}

// the points made fresh in a row, as the array of their constructor
inline void resetPathItems(sPathItem* item, sPathItem* end) {
    do {
        item->mType = 0;
        item->mId = -1;
        item++;
    } while (item < end);
}

// every item {0, -1}; clears the flag behind the points
extern "C" sOrderPath* orderPathClear(sOrderPath* path) {
    path->mType = 0;
    path->mCount = 0;
    resetPathItems(path->mItems, &path->mItems[60]);
    path->mItems[60].mType = 0;
    for (int i = 0; i < 60; i++) {
        path->mItems[i].mType = 0;
        path->mItems[i].mId = -1;
    }
    return path;
}

extern "C" void orderPathSetItemKey(sOrderPath* path, int index, const sPathKey* key) {
    int clamped = index < 0x3C ? index : 0x3C;
    clamped = clamped > 0 ? clamped : 0;
    sPathItem* item = &path->mItems[clamped];
    item->mType = key->mType;
    item->mId = key->mId;
}

// the path point as a key of the search
static inline const sPathKey* keyOf(const sPathItem* item) {
    return reinterpret_cast<const sPathKey*>(item);
}

// a path point of kind 1 lies on a tile that the first movement class cannot cross; the tile is built twice,
// once for the test
static inline bool pointBlocked(const sPathItem* item) {
    const sPathKey* key = keyOf(item);
    sTileRef found = tileOfKind(key);
    bool blocked = found.mpTile != 0;
    if (blocked) {
        sTileRef tile = tileOfKind(key);
        blocked = (static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags & kTileFordMasks[tile.mSubTile]) != 0;
    }
    return blocked;
}

// a path point the first movement class can stand on
static inline bool pointUsable(const sPathItem* item) {
    return pathKeyGetClass(keyOf(item)) > 0 && !pointBlocked(item);
}

// with stopAtEnd a run that reaches the end counts; the path count when there is none
extern "C" int orderPathFindWaterRunStart(const sOrderPath* path, f32 reach, int stopAtEnd) {
    int start = -1;
    f32 length = 0.0f;
    for (int i = 0; i < path->mCount; i++) {
        sPathItem* item = path->getItem(i);
        bool usable = pointUsable(item);
        if (usable) {
            if (start > -1) {
                length += pathKeyGetDistance(keyOf(item), keyOf(path->getItem(i - 1)));
            } else {
                start = i;
            }
            if (stopAtEnd && i >= path->mCount - 1) {
                return start;
            }
            if (length > reach) {
                return start;
            }
        } else {
            start = -1;
            length = 0.0f;
        }
    }
    return path->mCount;
}

// the deleting destructor of a class without members to destroy
extern "C" void* orderDestruct(void* self, int flags) {
    if (self && flags > 0) {
        ::operator delete(self);
    }
    return self;
}
