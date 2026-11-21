#ifndef GAME_SPATHGRAPHEDGE_H
#define GAME_SPATHGRAPHEDGE_H

#include "game/gtypes.h"

struct sPathGraphNode;

// A link between two points of the graph (0x18 bytes, 500 of them), also listed in both points' mEdges.
struct sPathGraphEdge {
    sPathGraphEdge() {
        mpEnds[0] = 0;
        mpEnds[1] = 0;
        mCost = 0.0f;
        mKind = 0;
        mbBlockedByObject = 0;
        mbBlockedForward = 0;
        mbBlockedBackward = 0;
        mbWaypointLink = 0;
        mbOneWay = 0;
    }

  sPathGraphNode* mpEnds[2];
  f32 mCost;                           // pathEdgeUpdateCost: the distance between the points
  int mKind;
  u8 mbBlockedByObject;                           // pathGraphMarkLink sets it on the edge it finds
  u8 mbBlockedForward;
  u8 mbBlockedBackward;
  u8 mbWaypointLink;
  u8 mbOneWay;
};

#endif
