#ifndef GAME_SPATHGRAPHNODE_H
#define GAME_SPATHGRAPHNODE_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sTileRef.h"
#include "game/kuju_ps.h"

struct sPathGraphEdge;

// A node's position: copied by float pairs when a whole node is copied, as a plain vector when a vector is assigned to it
struct sNodePosition : sVector4 {
    sNodePosition& operator=(const sNodePosition& other) {
        psCopyVec4HiFirst(this, &other);
        return *this;
    }
    sNodePosition& operator=(const sVector4& other) {
        sVector4::operator=(other);
        return *this;
    }
};

// A point of the graph (500 of them): its position, the tile it lies on, how far
// it reaches, a class number and up to four edges to other points.
struct sPathGraphNode {
    sPathGraphNode() {
        mPosition = gOrigin;
        mTile.mpTile = 0;
        mTile.mSubTile = 0;
        mRadius = 0.0f;
        mKind = 0;
        mEdgeCount = 0;
        int i = 0;
        while (i < 4) {
            mEdges[i++] = 0;
        }
    }

  sNodePosition mPosition;
  sTileRef mTile;
  int mTileKey;                       // the tile as a cell number in the saved record (pathGraphWriteToStream writes it, pathGraphReadOrBuild reads it); not kept in memory
  f32 mRadius;
  int mKind;                           // pathGraphFindOrAddNode: pathGraphPlaceOnSurface's class (0-3) of the water depth, or the caller's
  sPathGraphEdge* mEdges[4];
  s8 mEdgeCount;
};

#endif
