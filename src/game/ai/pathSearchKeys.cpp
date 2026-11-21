// The keys of the path search (a tile or a path point): step costs, distances, neighbours and positions.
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
#include "game/pathGraph.h"
#include "game/sU8ColorInit.h"
extern const f32 gPathStartNearFactor;                      // pool floats of the literal table
extern const f32 gPathStartFactorRange;
extern const f32 gPathHeuristicWeight;                      // 1.5, the weight of the estimate to the goal
s16 sTileNeighbourStepX[8] = {0, 0, 1, -1, 1, -1, 1, -1}; // the x and z steps to the eight tiles around a tile (four sides, then four corners)
s16 sTileNeighbourStepZ[8] = {1, -1, 0, 0, 1, -1, -1, 1};
extern const f32 gPathBlockedByObjectCostFactor;
extern const f32 gPathWaypointLinkCostFactor;
extern const u16 kTilePathNodeMasks[4];                   // masks of the tile flags (+2)

// the tile of a grid position
static inline sTileRef tileAt(cTileGrid* grid, int x, int z) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[z][x >> 2];
    tile.mSubTile = x;
    return tile;
}

// the depth limits (1, 2.5, 5): globals, also read elsewhere
extern const f32 kWaterDepthShallow;

// the tile in the cell of a cell number (row << 10 | cell << 2 | position in the cell)
static inline sTileRef tileInCell(cTileGrid* grid, int key) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[key >> 10][(key >> 2) & 0xFF];
    tile.mSubTile = key & 3;
    return tile;
}
// tileOfKey with the grid read by the caller
static inline sTileRef tileOfKeyIn(cTileGrid* grid, int key) {
    sTileRef tile;
    tile.mpTile = 0;
    tile.mSubTile = 0;
    if (key != -1) {
        tile = tileInCell(grid, key);
    }
    return tile;
}

// the point at the other end of a link (null when the link does not touch the point)
static inline sPathGraphNode* otherEnd(sPathGraphEdge* edge, sPathGraphNode* node) {
    if (node == edge->mpEnds[0]) {
        return edge->mpEnds[1];
    }
    if (node == edge->mpEnds[1]) {
        return edge->mpEnds[0];
    }
    return 0;
}

// a value read again
template <class T> static inline T valueOf(const T& value) { return value; }
extern cPathGraph* gPathGraph;
extern cTileGrid* gTileGrid;

extern const f32 gPathWaterCostFactor;                      // 10, the cost of a point or tile the query should keep out of

// the point at a key's id (-1: none)
static inline sPathGraphNode* nodeOfKey(const sPathKey* key) {
    sPathGraphNode* node = 0;
    int id = key->mId;
    cPathGraph* set = gPathGraph;
    if (id != -1) {
        node = &set->mNodes[id];
    }
    return node;
}

// the cell number of a tile, -1 when it has none
static inline int keyOfTile(const sTileRef& from) {
    sTileRef tile = from;
    int z;
    int x;
    int key = -1;
    tileGridComputeTileCoordinates(gTileGrid, &x, &z, &tile);
    if (x != -1 && z != -1) {
        key = x + (z << 10);
    }
    return key;
}

// the tile of a key of kind 1, none for the other kinds.
static inline sTileRef tileOfKind(const sPathKey* key) {
    if (key->mType == 1) {
        sTileRef tile;
        sTileRef source = tileOfKeyIn(gTileGrid, key->mId);
        tile.mpTile = source.mpTile;
        tile.mSubTile = source.mSubTile;
        return tile;
    }
    sTileRef none;
    none.mpTile = 0;
    none.mSubTile = 0;
    return none;
}

// the point of a key of kind 2, none for the other kinds
static inline sPathGraphNode* nodeOfKind(const sPathKey* key) {
    if (key->mType == 2) {
        return nodeOfKey(key);
    }
    return 0;
}

// the point's i-th link
static inline sPathGraphEdge* edgeAt(const sPathGraphNode* node, int i) {
    sPathGraphEdge* edge = node->mEdges[i];
    return edge;
}

// the index of a path point in the set
static inline int indexOfNode(const sPathGraphNode* node) {
    cPathGraph* set = gPathGraph;
    int index = -1;
    if (node) {
        index = node - set->mNodes;
    }
    return index;
}

// the path point as a key of the search
static inline const sPathKey* keyOf(const sPathItem* item) {
    return reinterpret_cast<const sPathKey*>(item);
}

// the cell of a tile
static inline sTileGridCell* cellOf(const sTileRef& tile) {
    return static_cast<sTileGridCell*>(tile.mpTile);
}

extern const f32 gSqrt2;                      // 1.4142135, the factor of a step across a tile corner
extern const f32 gPathCornerCostFactor;

// The step cost by the neighbour's kind.
static inline f32 stepCostByKind(const sPathKey* neighbour, const sPathKey* from, cPathWorldQuery* query, int* work) {
    switch (neighbour->mType) {
    case 0:
        break;
    case 2:
        if (from->mType == 2) {
            *work = 1;
            return pathNodeComputeQueryCostTo(nodeOfKind(neighbour), nodeOfKind(from), query);
        }
        return 1.0e-4f;
    case 1: {
        sTileRef tile = tileOfKind(neighbour);
        f32 cost = tileGridGetCostUnderQuery(gTileGrid, &tile, query, work);
        if (from->mType == 2) {
            // from a point to a tile: the cost grows with the distance (a quarter of it)
            sTileRef middle = tileOfKind(neighbour);
            sVector4 position;
            tileGridGetTileMiddle(gTileGrid, &position, &middle, 0);
            position.y = nodeOfKind(from)->mPosition.y;
            sVector4 offset = psSub3<sVector4>(nodeOfKind(from)->mPosition, position);
            f32 distance = vecLength(&offset);
            if (cost < 3.402823466e+38f) {
                cost = cost * (0.25f * distance);
            }
        } else {
            int x1;
            int z1;
            int x2;
            int z2;
            sTileRef tileA = tileOfKind(neighbour);
            tileGridComputeTileCoordinates(gTileGrid, &x1, &z1, &tileA);
            sTileRef tileB = tileOfKind(from);
            tileGridComputeTileCoordinates(gTileGrid, &x2, &z2, &tileB);
            if (x1 != x2 && z1 != z2 && cost < 3.402823466e+38f) {
                // a step across a corner: both tiles beside it must cost less than 4 * 2
                static f32 cornerLimit = 4.0f * gPathCornerCostFactor;
                bool open = false;
                sTileRef beside = tileAt(gTileGrid, x1, z2);
                if (tileGetCrossingCost(cellOf(beside), beside.mSubTile, query) < cornerLimit) {
                    sTileRef other = tileAt(gTileGrid, x2, z1);
                    if (tileGetCrossingCost(cellOf(other), other.mSubTile, query) < cornerLimit) {
                        open = true;
                    }
                }
                if (open) {
                    cost = cost * gSqrt2;
                } else {
                    return 3.402823466e+38f;
                }
            }
        }
        return cost;
    }
    }
    return 0.0f;
}

static inline f32 stepCost(const sPathKey* neighbour, const sPathKey* from, cPathWorldQuery* query, int* work) {
    *work = 0;
    if (from->mType != 0) {
        return stepCostByKind(neighbour, from, query, work);
    }
    return 0.0f;
}

extern "C" f32 pathKeyGetStepCost(const sPathKey* neighbour, const sPathKey* from, void* queryData, int* work) {
    return stepCost(neighbour, from, static_cast<cPathWorldQuery*>(queryData), work);  // the search's user data
}

extern "C" f32 pathKeyGetDistance(const sPathKey* key, const sPathKey* previous) {
    sVector4 position;
    if (previous->mType != 0) {
        switch (key->mType) {
        case 0:
            break;
        case 2:
            if (previous->mType == 2) {
                sPathGraphNode* a = nodeOfKind(key);
                sPathGraphNode* b = nodeOfKind(previous);
                sVector4 offset = psSub3<sVector4>(a->mPosition, b->mPosition);
                return vecLength(&offset);
            }
            return pathKeyGetDistance(previous, key);
        case 1:
            if (previous->mType == 2) {
                sTileRef tile = tileOfKind(key);
                tileGridGetTileMiddle(gTileGrid, &position, &tile, 0);
                position.y = nodeOfKind(previous)->mPosition.y;
                sVector4 offset = psSub3<sVector4>(nodeOfKind(previous)->mPosition, position);
                return vecLength(&offset);
            } else {
                int x1;
                int z1;
                int x2;
                int z2;
                sTileRef tileA = tileOfKind(key);
                tileGridComputeTileCoordinates(gTileGrid, &x1, &z1, &tileA);
                sTileRef tileB = tileOfKind(previous);
                tileGridComputeTileCoordinates(gTileGrid, &x2, &z2, &tileB);
                if (x1 != x2 && z1 != z2) {
                    return 5.656854f;
                }
                return 4.0f;
            }
        }
        return 0.0f;
    }
    return 0.0f;
}

extern "C" int pathKeyIsNearQueryDestination(const sPathKey* key, cPathWorldQuery* __restrict query, f32 radius) {
    switch (key->mType) {
    case 0:
        break;
    case 2: {
        sVector4 offset = nodeOfKind(key)->mPosition;
        psSubVec3(&offset, &offset, &query->mEnd);
        offset.y = 0.0f;
        f32 nodeRadius = nodeOfKind(key)->mRadius;
        f32 queryRadius = query->mRadius;
        f32 reach = radius + (nodeRadius + 0.5f * queryRadius);
        f32 limit = reach * reach;
        return psLengthSq3(&offset) < limit;
    }
    case 1: {
        sTileRef tile = tileOfKind(key);
        sVector4 position;
        tileGridGetTileMiddle(gTileGrid, &position, &tile, 0);
        f32 reach = radius + valueOf(query->mRadius);
        reach *= reach;
        psSubVec3(&position, &position, &query->mEnd);
        position.y = 0.0f;
        return psLengthSq3(&position) < reach;
    }
    }
    return 0;
}

extern "C" int pathKeyGetNeighbours(const sPathKey* key, sPathKey* out) {
    int count = 0;
    switch (key->mType) {
    case 0:
        break;
    case 2: {
        for (s8 i = 0; i < nodeOfKind(key)->mEdgeCount; i++) {
            sPathGraphEdge* edge = edgeAt(nodeOfKind(key), i);
            sPathGraphNode* other = otherEnd(edge, nodeOfKind(key));
            out[count].mId = indexOfNode(other);
            out[count].mType = 2;
            count++;
        }
        sTileRef tile = nodeOfKind(key)->mTile;
        if (tile.mpTile) {
            out[count].mId = keyOfTile(nodeOfKind(key)->mTile);
            out[count].mType = 1;
            count++;
        }
        break;
    }
    case 1: {
        int x = 0;
        int z = 0;
        sTileRef tile = tileOfKind(key);
        tileGridComputeTileCoordinates(gTileGrid, &x, &z, &tile);
        for (int i = 0; i < 8; i++) {
            sTileRef side;
            sTileRef found = tileAt(gTileGrid, x + sTileNeighbourStepX[i], z + sTileNeighbourStepZ[i]);
            side.mpTile = found.mpTile;
            side.mSubTile = found.mSubTile;
            out[count].mId = keyOfTile(side);
            out[count].mType = 1;
            count++;
        }
        sTileRef own = tileOfKind(key);
        u16 pathNodeFlags = cellOf(own)->mRouteFlags;
        if (pathNodeFlags & kTilePathNodeMasks[own.mSubTile]) {
            // a path point lies on the tile (pathGraphBuildFromObjects and pathGraphAddWaypoints set its flag in kTilePathNodeMasks): the one within 3.11127 of the tile's middle
            sTileRef middle = tileOfKind(key);
            sVector4 position;
            tileGridGetTileMiddle(gTileGrid, &position, &middle, 1);
            sPathGraphNode* point = pathGraphFindNodeNear(gPathGraph, &position, 3.11127f);
            if (point) {
                out[count].mId = indexOfNode(point);
                out[count].mType = 2;
                count++;
            }
        }
        break;
    }
    }
    return count;
}

extern "C" void pathItemGetPosition(sPathItem* item, sVector4* out, int flag) {
    const sPathKey* key = keyOf(item);
    switch (key->mType) {
    case 0:
        break;
    case 2:
        psCopyVec4(out, &nodeOfKind(key)->mPosition);
        if (!flag) {
            out->y = -1.0f;
        }
        break;
    case 1: {
        sTileRef tile = tileOfKind(key);
        sTileRef copy = tile;       // the callee takes the tile by value: the caller passes a copy (EABI)
        tileGridGetTileMiddle(gTileGrid, out, &copy, flag);
        break;
    }
    }
}

extern "C" f32 pathKeyGetReach(const sPathKey* key) {
    switch (key->mType) {
    case 0:
        break;
    case 2:
        return nodeOfKind(key)->mRadius;
    case 1:
        return 2.0f;
    }
    return 1.0f;
}

extern "C" int pathKeyGetClass(const sPathKey* key) {
    switch (key->mType) {
    case 0:
        break;
    case 2:
        return nodeOfKind(key)->mKind;
    case 1: {
        sTileRef tile = tileOfKind(key);
        u16 flags = cellOf(tile)->mSurfaceFlags;
        if (flags & kTileWaterMasks[tile.mSubTile]) {
            return (flags >> kTileLayerShifts[tile.mSubTile]) & 3;
        }
        return 0;
    }
    }
    return 0;
}

// the two tiles are one
static inline int sameTile(const sTileRef& a, const sTileRef& b) {
    return a.mpTile == b.mpTile && (int)a.mSubTile == (int)b.mSubTile;
}

extern "C" int pathItemContainsPosition(sPathItem* item, const sVector4* position, int flag) {
    const sPathKey* key = keyOf(item);
    switch (key->mType) {
    case 0:
        break;
    case 2:
        return pathNodeContainsPosition(nodeOfKind(key), position, flag);
    case 1: {
        return sameTile(pathGridGetTileAtPosition(gTileGrid, position), tileOfKind(key));
    }
    }
    return 0;
}

// (static initialiser): two colour scales of four colours
sU8ColorInit gPathCostDebugColours[4] = {sU8ColorInit(0, 255, 0, 255), sU8ColorInit(255, 255, 0, 255), sU8ColorInit(255, 128, 0, 255), sU8ColorInit(255, 0, 0, 255)};
sU8ColorInit gPathGreyDebugColours[4] = {sU8ColorInit(255, 255, 255, 255), sU8ColorInit(128, 128, 128, 255), sU8ColorInit(64, 64, 64, 255), sU8ColorInit(0, 0, 0, 255)};

// the cost factors the path and tile files read
const f32 gPathBlockedByObjectCostFactor = 1.5f;
const f32 gPathWaterCostFactor = 10.0f;
const f32 gPathWaypointLinkCostFactor = 0.6f;
const f32 gPathStartNearFactor = 20.0f;
const f32 gPathStartFactorRange = 20.0f;
const f32 gPathHeuristicWeight = 1.5f;
const f32 gPathCornerCostFactor = 2.0f;
const f32 kWaterDepthShallow = 1.0f;
extern const f32 kWaterDepthMedium = 2.5f;                // the water depths the path and movement code grade by
extern const f32 kWaterDepthDeep = 5.0f;
