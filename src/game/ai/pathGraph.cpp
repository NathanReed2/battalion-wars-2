// The path graph of the AI (the set in the world: points, links and the tile grid under them): its points, links
// and their costs. The search and orders, the tile grid (pathTileGrid) and the path keys (pathSearchKeys) are files of their own.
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
#include "game/fxString.h"
#include "game/pathGraph.h"

// sqrt(2), the first pool float of this file (no code here reads it; pathKeyGetStepCost and PhysX's height
// field do)
extern const f32 gSqrt2;
const f32 gSqrt2 = 1.4142135f;

f32 gPathNodeHeightTolerance = 1.0f;
f32 gWaypointLinkMaxDistance = 16.0f;
int gPathSearchBudget = 150;                        // the steps a search runs per update: the argument of pathSearchStartOrRun (an order's first step)
extern f32 gGradientGentleRadians;
extern f32 gGradientMediumRadians;
extern f32 gSteepGradientAngle;
extern const f32 gPathBlockedByObjectCostFactor;
extern const f32 gPathWaypointLinkCostFactor;
extern const u16 kTileObjectMasks[4];                   // masks of the tile flags (+0) by the cell's four x positions
extern const u16 kTilePathNodeMasks[4];                   // masks of the tile flags (+2)
u8 sPathMarkerTagTypes[16] = {0x52, 0x53, 0x54, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x0, 0x0, 0x0, 0x0}; // the model tag types of the points (pathGraphApplyObjectMarkers), 0-terminated

// an element of the waypoint list gWaypointPoolList: the pooled header and the waypoint (+4)
struct cWaypointEntry : public cPoolItem {
  cWaypoint* mpWaypoint;
};
extern cWaypointPoolList gWaypointPoolList;

// difference-form selects
static inline f32 selMin(f32 a, f32 b) {
    f32 d = a - b;
    if (d >= 0.0f) {
        return b;
    }
    return a;
}

// the depth limits (1, 2.5, 5): globals, also read elsewhere
extern const f32 kWaterDepthShallow;
extern const f32 kWaterDepthMedium;
extern const f32 kWaterDepthDeep;

static inline int depthClass(f32 depth) {
    if (depth < kWaterDepthShallow) {
        return 0;
    }
    if (depth < kWaterDepthMedium) {
        return 1;
    }
    if (depth < kWaterDepthDeep) {
        return 2;
    }
    return 3;
}

// The line of the list box and its columns (cGUIListBoxWidget's inline functions)
cGUIListBoxLine::cGUIListBoxLine() : mLook(1), mDirty(1) {}

sGUIListColumn::sGUIListColumn() {}

sGUIListColumn::~sGUIListColumn() {}

cGUIListBoxLine::~cGUIListBoxLine() {}

extern "C" void pathGraphClear(cPathGraph* set) {
    set->mbBuilt = 0;
    set->mNodeCount = 0;
    set->mEdgeCount = 0;
}

// pointers go out as byte offsets from the first one (-1: none), the tile as its cell number
extern "C" void pathGraphWriteToStream(cPathGraph* set, cXmlFileStream* stream) {
    u32 i;
    streamWriteInt(stream, set->mNodeCount);
    sPathGraphNode record;
    for (i = 0; i < set->mNodeCount; i++) {
        const sPathGraphNode& node = set->mNodes[i];
        cTileGrid* grid = gTileGrid;
        record = node;
        for (int k = 0; k < 4; k++) {
            if (!record.mEdges[k]) {
                record.mEdges[k] = (sPathGraphEdge*)-1;
            } else {
                record.mEdges[k] = (sPathGraphEdge*)((u8*)record.mEdges[k] - (u8*)set->mEdges);
            }
        }
        int x;
        int z;
        int key = -1;
        sTileRef tile = record.mTile;
        tileGridComputeTileCoordinates(grid, &x, &z, &tile);
        if (x != -1 && z != -1) {
            key = x + (z << 10);
        }
        record.mTileKey = key;
        streamWrite(stream, &record, sizeof(record));
    }
    streamWriteInt(stream, set->mEdgeCount);
    sPathGraphEdge link;
    for (i = 0; i < set->mEdgeCount; i++) {
        link = set->mEdges[i];
        for (int end = 0; end < 2; end++) {
            if (link.mpEnds[end] == 0) {
                link.mpEnds[end] = (sPathGraphNode*)-1;
            } else {
                link.mpEnds[end] = (sPathGraphNode*)((u8*)link.mpEnds[end] - (u8*)set->mNodes);
            }
        }
        streamWrite(stream, &link, sizeof(link));
    }
}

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

// a read node's tile from its cell number
static inline void nodeResolveTile(sPathGraphNode& node, cTileGrid* grid) {
    node.mTile = tileOfKeyIn(grid, node.mTileKey);
}

// 0 when the stream is short
extern "C" int pathGraphReadOrBuild(cPathGraph* set, cXmlFileStream* stream, int fromStream) {
    bool failed = false;
    if (!fromStream) {
        pathGraphBuild(set);
        return 1;
    }
    set->mNodeCount = streamReadInt(stream, &failed);
    if (failed) {
        return 0;
    }
    for (u32 i = 0; i < set->mNodeCount; i++) {
        sPathGraphNode* node = &set->mNodes[i];
        if ((u32)streamRead(stream, node, sizeof(*node)) < sizeof(*node)) {
            return 0;
        }
        cTileGrid* grid = gTileGrid;
        for (int k = 0; k < 4; k++) {
            if (set->mNodes[i].mEdges[k] == (sPathGraphEdge*)-1) {
                set->mNodes[i].mEdges[k] = 0;
            } else {
                set->mNodes[i].mEdges[k] = (sPathGraphEdge*)((u8*)set->mEdges + (int)set->mNodes[i].mEdges[k]);
            }
        }
        nodeResolveTile(set->mNodes[i], grid);
    }
    set->mEdgeCount = streamReadInt(stream, &failed);
    if (failed) {
        return 0;
    }
    for (u32 i = 0; i < set->mEdgeCount; i++) {
        sPathGraphEdge* link = &set->mEdges[i];
        if ((u32)streamRead(stream, link, sizeof(*link)) < sizeof(*link)) {
            return 0;
        }
        for (int end = 0; end < 2; end++) {
            if (set->mEdges[i].mpEnds[end] == (sPathGraphNode*)-1) {
                set->mEdges[i].mpEnds[end] = 0;
            } else {
                set->mEdges[i].mpEnds[end] = (sPathGraphNode*)((u8*)set->mNodes + (int)set->mEdges[i].mpEnds[end]);
            }
        }
    }
    return 1;
}

extern "C" void pathGraphBuild(cPathGraph* set) {
    pathGraphBuildFromObjects(set);
    pathGraphAddWaypoints(set);
    pathGraphVisitTilesOfNodes(set);
}

extern "C" void pathGraphVisitTilesOfNodes(cPathGraph* set) {
    for (u32 i = 0; i < set->mNodeCount; i++) {
        sPathGraphNode* node = &set->mNodes[i];
        sTileRef tile = node->mTile;
        if (tile.mpTile) {
            pathGraphVisitTilesAroundNode(set, node, 4.0f);
        }
    }
}

extern "C" sPathGraphNode* pathGraphFindOrAddNode(cPathGraph* set, sVector4* position, int onWater, int kind, f32 radius) {
    sPathGraphNode* node = pathGraphFindNodeNear(set, position, 4.0f);
    if (!node) {
        if (set->mNodeCount < 500) {
            node = &set->mNodes[set->mNodeCount++];
        } else {
            node = 0;
        }
        if (onWater) {
            kind = pathGraphPlaceOnSurface(set, position);
        } else {
            f32 ground = getTerrainHeight(0, position->x, position->z);
            f32 y = position->y;
            f32 above = y - ground;
            position->y = above >= 0.0f ? y : ground;
        }
        psCopyVec4HiFirst(&node->mPosition, position);
        sTileRef tile;
        tile.mpTile = 0;
        tile.mSubTile = 0;
        node->mTile = tile;
        node->mRadius = radius;
        node->mKind = kind;
    }
    return node;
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

// a node's position (an unsigned int index: the subscript keeps its conversion, so the loop steps its own pointer for it)
static inline sVector4& positionOf(cPathGraph* set, unsigned int i) {
    return set->mNodes[i].mPosition;
}

// sets a flag of the tile record's +2 flags
static inline void tileSetFlag2(const sTileRef& tile) {
    static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags |= kTilePathNodeMasks[tile.mSubTile];
}

// the links of every pickable object (the ring of gPathObjectPoolList)
static inline void pathGraphAddObjectLinks(cPathGraph* set) {
    cPathObjectPoolEntry* object = (cPathObjectPoolEntry*)gPathObjectPoolList.mRing.mpBegin;
    while (object != (cPathObjectPoolEntry*)gPathObjectPoolList.mRing.mpEnd) {
        pathGraphApplyObjectMarkers(set, object->mpOwner, 0);
        object = (cPathObjectPoolEntry*)(sPoolRing::nodeOf(object)->mpNext + 1);
    }
}

extern "C" void pathGraphBuildFromObjects(cPathGraph* set) {
    pathGraphAddObjectLinks(set);
    for (u32 i = 0; i < set->mNodeCount; i++) {
        if (set->mNodes[i].mEdgeCount == 1) {
            sPathGraphNode* other = otherEnd(set->mNodes[i].mEdges[0], &set->mNodes[i]);
            sVector4& position = positionOf(set, i);
            sVector4 to = other->mPosition;
            sVector4 direction = psSub3(position, to);
            direction.y = 0.0f;
            f32 length = psSqrtNewton(psLengthSq3(&direction));
            if (length > 0.000001f) {
                f32 inverse = 1.0f / length;
                direction.x = direction.x * inverse;
                direction.y = direction.y * inverse;
                direction.z = direction.z * inverse;
            } else {
                direction.x = direction.y = direction.z = 0.0f;
            }
            sVector4 from = position;
            sVector4 target = psAdd3(from, psScale4XyFirst(direction, 13.656855f));
            target.y = from.y;
            sTileRef tile;
            sTileRef found = pathGridGetTileAtPosition(gTileGrid, &target);
            tile = found;
            if (tile.mpTile) {
                sTileRef key;
                key.mpTile = tile.mpTile;
                key.mSubTile = tile.mSubTile;
                sVector4 middle;
                tileGridGetTileMiddle(gTileGrid, &middle, &key, 1);
                if (set->mNodes[i].mPosition.y < middle.y + 2.0f) {
                    target.y = middle.y;
                    psCopyVec4HiFirst(&position, &target);
                    sTileRef record;
                    record.mpTile = tile.mpTile;
                    record.mSubTile = tile.mSubTile;
                    set->mNodes[i].mTile = record;
                    tileSetFlag2(tile);
                }
            }
        }
    }
    for (u32 i = 0; i < set->mEdgeCount; i++) {
        pathEdgeUpdateCost(&set->mEdges[i]);
    }
}

// the model nodes of the tag types in sPathMarkerTagTypes; arg 0 adds a link, 1 marks it, 2 visits the tiles
extern "C" void pathGraphApplyObjectMarkers(cPathGraph* set, cDestroyableObject* object, int arg) {
    sNodeTagQuery query;
    query.mMaximum = 2;
    object->isKindOf(&cDestroyableObject::sClass);
    if (object->getModel()) {
        cModelNode* nodes[2];
        cModelNode* parents[2];
        for (const u8* tag = sPathMarkerTagTypes; *tag; tag++) {
            query.mType = *tag;
            query.mpNodes = nodes;
            query.mpParents = parents;
            query.mCount = 0;
            modelNodeTreeWalk(object->getModel()->mpNode, modelNodeCollectByType, 0, &query);
            f32 radius = 0.1f;
            int onWater = 0;
            switch (*tag) {
            case 0x52: case 0x8D: case 0x90: case 0x93:
                radius = 3.0f;
                onWater = 0;
                break;
            case 0x53: case 0x8E: case 0x91: case 0x94:
                radius = 8.0f;
                onWater = 0;
                break;
            case 0x55: case 0x58: case 0x5B: case 0x5E:
                radius = 8.0f;
                onWater = 1;
                break;
            case 0x56: case 0x59: case 0x5C: case 0x5F:
                radius = 11.0f;
                onWater = 1;
                break;
            case 0x54: case 0x8F: case 0x92: case 0x95:
                radius = 13.0f;
                onWater = 0;
                break;
            case 0x57: case 0x5A: case 0x5D: case 0x60:
                radius = 13.0f;
                onWater = 1;
                break;
            }
            if (query.mCount == 2) {
                sVector4 a;
                sVector4 b;
                const sVector4* rows = &object->mRight;
                psXformPointXyFirstChainZwRows(&nodes[0]->mLocalPosition, rows, &rows[3].z, &rows[2].z, &rows[1].z, &rows[0].z,
                                               &a);
                psCutPad(object);
                psXformPointXyFirstChainZwRows(&nodes[1]->mLocalPosition, rows, &rows[3].z, &rows[2].z, &rows[1].z, &rows[0].z,
                                               &b);
                switch (arg) {
                case 0:
                    pathGraphAddLink(set, &a, &b, radius, onWater);
                    break;
                case 1:
                    pathGraphMarkLink(set, &a, &b);
                    break;
                case 2:
                    pathGraphVisitTilesAtTwoPositions(set, &a, &b);
                    break;
                }
            } else if (query.mCount != 0) {
                return;
            }
        }
    }
}

static inline sPathGraphNode* addNodeAt(cPathGraph* set, sVector4 position, int onWater, int kind, f32 radius) {
    return pathGraphFindOrAddNode(set, &position, onWater, kind, radius);
}

extern "C" void pathGraphAddLink(cPathGraph* set, const sVector4* a, const sVector4* b, f32 radius, int onWater) {
    sPathGraphNode* first;
    sPathGraphNode* second;
    if (onWater) {
        first = addNodeAt(set, *a, 1, 4, radius);
        second = addNodeAt(set, *b, 1, 4, radius);
    } else {
        first = addNodeAt(set, *a, 0, 0, radius);
        second = addNodeAt(set, *b, 0, 0, radius);
    }
    if (first && second) {
        sPathGraphEdge* edge;
        if (set->mEdgeCount < 500) {
            edge = &set->mEdges[set->mEdgeCount++];
        } else {
            edge = 0;
        }
        if (edge) {
            pathEdgeInitFromPoints(edge, first, second);
        }
    }
}

extern "C" void pathGraphMarkLink(cPathGraph* set, const sVector4* a, const sVector4* b) {
    sPathGraphNode* node = pathGraphFindNodeNear(set, a, 0.01f);
    if (node) {
        sPathGraphEdge* edge = pathNodeFindEdgeNear(node, b, 0.01f);
        if (edge) {
            edge->mbBlockedByObject = 1;
        }
    }
}

extern "C" void pathGraphVisitTilesAtTwoPositions(cPathGraph* set, const sVector4* a, const sVector4* b) {
    sPathGraphNode* node = pathGraphFindNodeNear(set, a, 0.1f);
    if (node) {
        sTileRef tile = node->mTile;
        if (tile.mpTile) {
            pathGraphVisitTilesAroundNode(set, node, 4.0f);
        }
    }
    node = pathGraphFindNodeNear(set, b, 0.1f);
    if (node) {
        sTileRef tile = node->mTile;
        if (tile.mpTile) {
            pathGraphVisitTilesAroundNode(set, node, 4.0f);
        }
    }
}

// the 0x30-byte description of a tile search: what tileGridVisitCircle is asked for (defaults of the sites below)
struct sTileSearchParams {
  f32 mTestHeight;
  int mMarkAction;
  int mOpenAction;
  int mCounterAction;
  int mCounterMode;
  int mFlagAction;
  u8 mbTestShape;
  u8 pad_19[3];
  const sBounds* mpBox;         // tileSearchParamsSetBox (mode 2): the box
  const sMatrix* mpBoxMatrix;          // and its matrix
  const sSphere* mpSphere;       // tileApplyParams (mode 1): the sphere
  const sCapsule* mpCapsule;        // tileApplyParams (mode 3): the capsule
  int mShapeMode;
};

typedef int (*tTileCallback)(sTileRef tile, void* context);
struct sTileGridSearchTable;
extern sTileGridSearchTable* gTileSearchTable;
cPathGraph* gPathGraph;  // the path graph (set by the world)
extern cTileGrid* gTileGrid;

extern "C" {
int tileGridVisitCircle(cTileGrid* grid, const sVector4* position, f32 radius, int arg, tTileCallback callback,
                sTileSearchParams* params, int arg8, sTileGridSearchTable* table);
}

extern "C" void pathGraphVisitTilesAroundNode(cPathGraph* set, const sPathGraphNode* node, f32 minRadius) {
    f32 nodeRadius = node->mRadius;
    f32 radius = nodeRadius >= minRadius ? nodeRadius : minRadius;
    sTileSearchParams params;
    params.mTestHeight = 0.0f;
    params.mOpenAction = 0;
    params.mCounterAction = 0;
    params.mCounterMode = 0;
    params.mFlagAction = 0;
    params.mbTestShape = 1;
    params.mpBox = 0;
    params.mpBoxMatrix = 0;
    params.mpSphere = 0;
    params.mpCapsule = 0;
    params.mShapeMode = 0;
    params.mMarkAction = 1;
    tileGridVisitCircle(gTileGrid, &node->mPosition, radius, 1, tileSearchApplyParamsCallback, &params, 0, gTileSearchTable);
}

// the edge of the first free slot, 0 when the set has 500
static inline sPathGraphEdge* newEdge(cPathGraph* set) {
    if (set->mEdgeCount < 500) {
        return &set->mEdges[set->mEdgeCount++];
    }
    return 0;
}

// the point of the first free slot, 0 when the set has 500
static inline sPathGraphNode* newNode(cPathGraph* set) {
    if (set->mNodeCount < 500) {
        return &set->mNodes[set->mNodeCount++];
    }
    return 0;
}

// a node's tile, set through a copy of the tile
static inline void nodeSetTile(sPathGraphNode* node, const sTileRef& tile) {
    sTileRef key;
    key.mpTile = tile.mpTile;
    key.mSubTile = tile.mSubTile;
    node->mTile = key;
}

// waypoints with flag 0x08 or 0x40
extern "C" void pathGraphAddWaypoints(cPathGraph* set) {
    cWaypointEntry* entry = (cWaypointEntry*)gWaypointPoolList.mRing.mpBegin;
    cWaypointEntry* walk;
    while (entry != (cWaypointEntry*)gWaypointPoolList.mRing.mpEnd) {
        cWaypoint* waypoint = entry->mpWaypoint;
        if (waypoint && (waypoint->mFlags & 0x48)) {
            if (set->mNodeCount >= 500) {
                return;
            }
            sPathGraphNode* node = newNode(set);
            sTileRef tile;
            tile.mpTile = 0;
            tile.mSubTile = 0;
            sVector4 position = waypoint->mPosition;
            sTileRef found = pathGridGetTileAtPosition(gTileGrid, &position);
            if (!(static_cast<sTileGridCell*>(found.mpTile)->mSurfaceFlags & kTileObjectMasks[found.mSubTile])) {
                tile = pathGraphSnapToTileMiddle(set, &position);
                static_cast<sTileGridCell*>(tile.mpTile)->mRouteFlags |= kTilePathNodeMasks[tile.mSubTile];
            }
            int depth = pathGraphPlaceOnSurface(set, &position);
            f32 radius = (waypoint->mFlags & 0x40) ? 1.0f : 4.0f;
            psCopyVec4HiFirst(&node->mPosition, &position);
            nodeSetTile(node, tile);
            node->mRadius = radius;
            node->mKind = depth;
        }
        entry = (cWaypointEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1);
    }
    f32 nearDistance = 2.828427f;
    walk = (cWaypointEntry*)gWaypointPoolList.mRing.mpBegin;
    while (walk != (cWaypointEntry*)gWaypointPoolList.mRing.mpEnd) {
        cWaypoint* waypoint = walk->mpWaypoint;
        if (waypoint && (waypoint->mFlags & 0x48)) {
            u32 shoreHere = (waypoint->mFlags >> 7) & 1;
            cWaypoint* next = waypointChooseNext(waypoint, 0);
            if (next && (next->mFlags & 0x48)) {
                bool shore = shoreHere & (bool)((next->mFlags >> 7) & 1);
                if (set->mEdgeCount >= 500) {
                    return;
                }
                sPathGraphNode* a = pathGraphFindNodeNear(set, &waypoint->mPosition, nearDistance);
                sPathGraphNode* b = pathGraphFindNodeNear(set, &next->mPosition, nearDistance);
                if (a && b && a->mEdgeCount < 4u && b->mEdgeCount < 4u) {
                    sVector4 offset = psSub3Pairs<sVector4>(a->mPosition, b->mPosition);
                    if (offset.x * offset.x + offset.z * offset.z <= gWaypointLinkMaxDistance * gWaypointLinkMaxDistance || shore) {
                        sPathGraphEdge* edge = newEdge(set);
                        pathEdgeInitFromPoints(edge, a, b);
                        edge->mbWaypointLink = 1;
                    }
                }
            }
        }
        walk = (cWaypointEntry*)(sPoolRing::nodeOf(walk)->mpNext + 1);
    }
}

// the Keep forms of the difference and the length
extern "C" sPathGraphNode* pathGraphFindNodeNear(cPathGraph* set, const sVector4* position, f32 distance) {
    f32 limit = distance * distance;
    for (u32 i = 0; i < set->mNodeCount; i++) {
        sVector4 flat;
        sVector4 offset = psSub3<sVector4>(set->mNodes[i].mPosition, *position);
        psCopyVec4(&flat, &offset);
        flat.y = 0.0f;
        if (psLengthSq3(&flat) <= limit) {
            return &set->mNodes[i];
        }
    }
    return 0;
}

// the middle of a tile, through a copy of the tile
static inline void tileMiddleOf(sVector4* out, const sTileRef& tile, int adjust) {
    sTileRef key;
    key.mpTile = tile.mpTile;
    key.mSubTile = tile.mSubTile;
    tileGridGetTileMiddle(gTileGrid, out, &key, adjust);
}

extern "C" sTileRef pathGraphSnapToTileMiddle(cPathGraph* set, sVector4* position) {
    sTileRef tile;
    tile = pathGridGetTileAtPosition(gTileGrid, position);     // assigned from the call: a halfword copy of the 2-bit field (lhz / sth)
    tileMiddleOf(position, tile, 0);
    return tile;
}

// depth class 0 up to 3; the position's y becomes the water or ground height
extern "C" int pathGraphPlaceOnSurface(cPathGraph* set, sVector4* position) {
    f32 water = gWorld->mWaterLevel;
    f32 ground = getTerrainHeight(0, position->x, position->z);
    f32 depth = water - ground;
    position->y = depth >= 0.0f ? water : ground;
    return depthClass(depth);
}

extern "C" sPathGraphEdge* pathGraphFindEdgeNearForQuery(cPathGraph* set, f32 distance, const sVector4* position, const cPathWorldQuery* query) {
    sPathGraphEdge* edges[8];
    int count = pathGraphCollectEdgesNear(set, distance, 1.0f, edges, 8, position);
    f32 none = 3.402823466e+38f;
    for (int i = 0; i < count; i++) {
        sPathGraphEdge* edge = edges[i];
        if (pathEdgeComputeQueryCost(edge, edge->mpEnds[0], query) < none) {
            return edge;
        }
    }
    return 0;
}

extern "C" int pathGraphCollectEdgesNear(cPathGraph* set, f32 a, f32 b, sPathGraphEdge** out, int max, const sVector4* position) {
    int found = 0;
    for (u32 i = 0; i < set->mEdgeCount; i++) {
        sPathGraphEdge* edge = &set->mEdges[i];
        if (pathEdgeIsPositionNear(edge, a, b, position)) {
            out[found] = edge;
            found++;
            if (found == max) {
                return max;
            }
        }
    }
    return found;
}

extern "C" void pathGraphMarkDestroyableObject(cPathGraph* set, cReflect* reflect) {
    if (reflect->isKindOf(&cDestroyableObject::sClass)) {
        cDestroyableObject* object = static_cast<cDestroyableObject*>(reflect);
        if ((object->mpShape->CollideType & 8) || (object->mPickFlags & 0x800)) {
            pathGraphApplyObjectMarkers(set, object, 1);
        }
    }
}

extern "C" cTileGrid* tileGridGetGlobal() {
    return gTileGrid;
}

// a link into the first free slot of a point; false when it has four
static inline bool addEdge(sPathGraphNode* node, sPathGraphEdge* edge) {
    for (int i = 0; i < 4; i++) {
        if (node->mEdges[i] == 0) {
            node->mEdges[i] = edge;
            node->mEdgeCount++;
            return true;
        }
    }
    return false;
}

extern "C" int pathEdgeInit(sPathGraphEdge* edge, sPathGraphNode* a, sPathGraphNode* b, f32 cost, int kind) {
    if (addEdge(a, edge)) {
        if (addEdge(b, edge)) {
            edge->mpEnds[0] = a;
            edge->mpEnds[1] = b;
            edge->mCost = cost;
            edge->mKind = kind;
            edge->mbBlockedByObject = 0;
            edge->mbBlockedForward = 0;
            edge->mbBlockedBackward = 0;
            edge->mbWaypointLink = 0;
            edge->mbOneWay = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

extern "C" void pathEdgeUpdateCost(sPathGraphEdge* edge) {
    sPathGraphNode* a = edge->mpEnds[0];
    sPathGraphNode* b = edge->mpEnds[1];
    sVector4 offset = psSub3<sVector4>(a->mPosition, b->mPosition);
    f32 lengthSq = offset.x * offset.x + offset.z * offset.z;
    edge->mCost = fastSqrtAssigned(lengthSq);
}

// an edge's slope (rise against the flat distance)
enum eEdgeSlope { kEdgeFlat, kEdgeSloped, kEdgeSteep, kEdgeTooSteep };

// kind 0 flat up to 3 steep
extern "C" int pathEdgeInitFromPoints(sPathGraphEdge* edge, sPathGraphNode* a, sPathGraphNode* b) {
    sVector4 flat;
    sVector4 offset;
    psSubVec3(&offset, &b->mPosition, &a->mPosition);
    offset.w = b->mPosition.w;
    flat = offset;
    f32 dy = flat.y;
    flat.y = 0.0f;
    f32 distance = vecLength(&flat);
    f32 rise = __fabsf(dy);
    eEdgeSlope kind;
    if (rise > distance * tanf(gSteepGradientAngle)) {
        kind = kEdgeTooSteep;
    } else if (rise > distance * tanf(gGradientMediumRadians)) {
        kind = kEdgeSteep;
    } else if (rise > distance * tanf(gGradientGentleRadians)) {
        kind = kEdgeSloped;
    } else {
        kind = kEdgeFlat;
    }
    return pathEdgeInit(edge, a, b, distance, kind);
}

extern "C" sPathGraphNode* pathEdgeChooseNearerNode(sPathGraphEdge* __restrict edge, const sVector4* position) {
    sPathGraphNode* a = edge->mpEnds[0];
    sPathGraphNode* b = edge->mpEnds[1];
    sVector4 toA = psSub3<sVector4>(*position, a->mPosition);
    sVector4 toB = psSub3<sVector4>(*position, b->mPosition);
    f32 distanceA = psLengthSq3(&toA);
    f32 distanceB = psLengthSq3(&toB);
    return distanceB < distanceA ? b : a;
}

extern "C" f32 pathEdgeComputeQueryCost(sPathGraphEdge* __restrict edge, sPathGraphNode* from, const cPathWorldQuery* query) {
    f32 length = edge->mCost;
    f32 reach;
    if (edge->mbWaypointLink) {
        reach = 1.0f;
    } else {
        reach = 3.402823466e+38f;
    }
    f32 costA = pathNodeComputeQueryCost(edge->mpEnds[0], reach, query);
    f32 costB = pathNodeComputeQueryCost(edge->mpEnds[1], reach, query);
    if (3.402823466e+38f == costA || 3.402823466e+38f == costB) {
        return 3.402823466e+38f;
    }
    f32 cost = length * (0.5f * (costA + costB));
    bool open = edge->mbOneWay ? from == edge->mpEnds[0] : true;
    if (!open) {
        return 3.402823466e+38f;
    }
    if (edge->mKind > query->mMaxGradient) {
        return 3.402823466e+38f;
    }
    if (edge->mbWaypointLink && query->mbPreferWaypointLinks) {
        cost = cost * gPathWaypointLinkCostFactor;
    }
    if (edge->mbBlockedByObject) {
        if (query->mbAllowBlockedByObject) {
            cost = cost * gPathBlockedByObjectCostFactor;
        } else {
            return 3.402823466e+38f;
        }
    }
    return cost;
}

extern "C" int pathEdgeIsPositionNear(const sPathGraphEdge* edge, f32 lateral, f32 vertical, const sVector4* position) {
    sVector4 closest;
    f32 along = segmentComputeNearestPoint(&closest, position, &edge->mpEnds[0]->mPosition, &edge->mpEnds[1]->mPosition);
    closest.y = position->y;
    sVector4 offset = psSub3(closest, *position);
    f32 distance = fastSqrtAssigned(psLengthSq3(&offset));
    sPathGraphNode* b = edge->mpEnds[1];
    sPathGraphNode* a = edge->mpEnds[0];
    f32 ya, yb, low, high;
    yb = b->mPosition.y;
    ya = a->mPosition.y;
    f32 below = yb - ya;
    low = (below >= 0.0f ? ya : yb) - vertical;
    f32 above = ya - yb;
    high = vertical + (above >= 0.0f ? ya : yb);
    f32 radiusA = a->mRadius;
    f32 excess = maxByDifference(0.0f, distance - lerpf(radiusA, b->mRadius, along / edge->mCost));
    if (position->y >= low && position->y <= high && excess <= lateral) {
        return 1;
    }
    return 0;
}

extern "C" f32 segmentComputeNearestPoint(sVector4* out, const sVector4* point, const sVector4* from, const sVector4* to) {
    sVector4 relative = psSub3(*point, *from);
    sVector4 direction = psSub3(*to, *from);
    f32 length = vecLength(&direction);
    if (length == 0.0f) {
        psCopyVec4(out, from);
        return 0.0f;
    }
    sVector4 unit = psScale4(direction, 1.0f / length);
    f32 along = psDot3(&relative, &unit);
    along = clampInPlace(along, 0.0f, length);
    sVector4 result = psAdd3(*from, psScale4PairsZwOwn(unit, along));
    psCopyVec4(out, &result);
    return along;
}

extern const f32 gPathWaterCostFactor;                      // 10, the cost of a point or tile the query should keep out of

extern "C" f32 pathNodeComputeQueryCost(sPathGraphNode* node, f32 radius, const cPathWorldQuery* query) {
    f32 reach = node->mRadius;
    if (reach < radius) {
        f32 limit = query->mRadius;
        if (reach < limit) {
            return 3.402823466e+38f;
        }
    }
    int kind = node->mKind;
    if (kind < query->mMinWaterDepth || kind > query->mMaxWaterDepth) {
        return 3.402823466e+38f;
    }
    if (kind > 0) {
        int mode = query->mWaterMode;
        if (mode == 1) {
            return gPathWaterCostFactor;
        }
        if (mode == 2) {
            return 3.402823466e+38f;
        }
    }
    return 1.0f;
}

extern "C" sPathGraphEdge* pathNodeFindEdgeTo(sPathGraphNode* node, sPathGraphNode* other) {
    for (int i = 0; i < 4; i++) {
        if (node->mEdges[i] && otherEnd(node->mEdges[i], node) == other) {
            return node->mEdges[i];
        }
    }
    return 0;
}

extern "C" f32 pathNodeComputeQueryCostTo(sPathGraphNode* from, sPathGraphNode* to, const cPathWorldQuery* query) {
    if (!to) {
        return 3.402823466e+38f;
    }
    sPathGraphEdge* edge = pathNodeFindEdgeTo(from, to);
    if (edge) {
        return pathEdgeComputeQueryCost(edge, to, query);
    }
    return 3.402823466e+38f;
}

extern "C" int pathNodeContainsPosition(sPathGraphNode* __restrict node, const sVector4* position, int checkHeight) {
    sVector4 flat;
    sVector4 offset;
    psPairSumSq(psSubVec3KeepXy(&offset, &node->mPosition, position));
    f32 w = node->mPosition.w;
    offset.w = w;
    f32 dy = offset.y;
    flat.x = offset.getX();
    flat.z = offset.z;
    flat.w = offset.w;
    flat.y = 0.0f;
    if (!checkHeight || fabs(dy) < gPathNodeHeightTolerance) {
        f32 limit = node->mRadius * node->mRadius;
        if (psLengthSq3(&flat) < limit) {
            return 1;
        }
    }
    return 0;
}

// the Keep forms, as pathGraphFindNodeNear
extern "C" sPathGraphEdge* pathNodeFindEdgeNear(sPathGraphNode* node, const sVector4* position, f32 distance) {
    f32 limit = distance * distance;
    for (u32 i = 0; i < node->mEdgeCount; i++) {
        sPathGraphNode* farEnd = otherEnd(node->mEdges[i], node);
        sVector4 flat;
        sVector4 offset = psSub3<sVector4>(farEnd->mPosition, *position);
        psCopyVec4(&flat, &offset);
        flat.y = 0.0f;
        if (psLengthSq3(&flat) <= limit) {
            return node->mEdges[i];
        }
    }
    return 0;
}

