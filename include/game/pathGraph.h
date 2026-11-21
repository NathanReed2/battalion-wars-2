// The functions of pathGraph.cpp that other files call.
#ifndef GAME_PATHGRAPH_H
#define GAME_PATHGRAPH_H

#include "game/gtypes.h"

class cDestroyableObject;
struct cPathGraph;
class cPathWorldQuery;
struct sTileRef;
struct sPathGraphEdge;
struct sPathGraphNode;
struct sVector4;

extern "C" {
f32 pathNodeComputeQueryCost(sPathGraphNode* node, f32 radius, const cPathWorldQuery* query);
f32 pathNodeComputeQueryCostTo(sPathGraphNode* from, sPathGraphNode* to, const cPathWorldQuery* query);
f32 segmentComputeNearestPoint(sVector4* out, const sVector4* point, const sVector4* from, const sVector4* to);
int pathEdgeInit(sPathGraphEdge* edge, sPathGraphNode* a, sPathGraphNode* b, f32 cost, int kind);
int pathEdgeInitFromPoints(sPathGraphEdge* edge, sPathGraphNode* a, sPathGraphNode* b);
int pathEdgeIsPositionNear(const sPathGraphEdge* edge, f32 lateral, f32 vertical, const sVector4* position);
int pathGraphCollectEdgesNear(cPathGraph* set, f32 a, f32 b, sPathGraphEdge** out, int max, const sVector4* position);
int pathGraphPlaceOnSurface(cPathGraph* set, sVector4* position);
sTileRef pathGraphSnapToTileMiddle(cPathGraph* set, sVector4* position);
sPathGraphEdge* pathNodeFindEdgeNear(sPathGraphNode* node, const sVector4* position, f32 distance);
sPathGraphEdge* pathNodeFindEdgeTo(sPathGraphNode* node, sPathGraphNode* other);
sPathGraphNode* pathGraphFindNodeNear(cPathGraph* set, const sVector4* position, f32 distance);
sPathGraphNode* pathGraphFindOrAddNode(cPathGraph* set, sVector4* position, int onWater, int kind, f32 radius);
void pathEdgeUpdateCost(sPathGraphEdge* edge);
void pathGraphAddLink(cPathGraph* set, const sVector4* a, const sVector4* b, f32 radius, int onWater);
void pathGraphAddWaypoints(cPathGraph* set);
void pathGraphApplyObjectMarkers(cPathGraph* set, cDestroyableObject* object, int arg);
void pathGraphBuild(cPathGraph* set);
void pathGraphBuildFromObjects(cPathGraph* set);
void pathGraphMarkLink(cPathGraph* set, const sVector4* a, const sVector4* b);
void pathGraphVisitTilesAroundNode(cPathGraph* set, const sPathGraphNode* node, f32 minRadius);
void pathGraphVisitTilesAtTwoPositions(cPathGraph* set, const sVector4* a, const sVector4* b);
void pathGraphVisitTilesOfNodes(cPathGraph* set);
// functions defined further down; what the callers here pass
f32 pathEdgeComputeQueryCost(sPathGraphEdge* __restrict edge, sPathGraphNode* from, const cPathWorldQuery* query);
int pathNodeContainsPosition(sPathGraphNode* __restrict node, const sVector4* position, int checkHeight);
}

#endif
