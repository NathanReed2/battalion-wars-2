// cPathWorld: the object behind cGame::mpPathWorld
#ifndef GAME_CPATHWORLD_H
#define GAME_CPATHWORLD_H

#include "game/gtypes.h"
#include "game/cTileGrid.h"
#include "game/sPathGraphNode.h"
#include "game/sPathGraphEdge.h"
#include "game/sVector4.h"
#include "game/sPathKey.h"

struct cPathGraph;
extern cPathGraph* gPathGraph;      // set by the constructor of the path graph member
extern "C" void pathGraphClear(cPathGraph* set);

struct sControlOrder;
class cPathRequestQueue;

// The map zones: the tile grid itself.
typedef cTileGrid sZoneSet;

// The path graph (a singleton like the zone set): the points and links of the graph the units
// path over.
struct cPathGraph {
    cPathGraph() {
        gPathGraph = this;
        pathGraphClear(this);
        mpRequestQueue = 0;
    }
    virtual ~cPathGraph();        // inline in cPathWorldInl.h

  // the vtable pointer
  u8 pad_0004[4];
  sPathGraphNode mNodes[500];
  u32 mNodeCount;
  sPathGraphEdge mEdges[500];
  u32 mEdgeCount;
  u8 mbBuilt;
  u8 pad_9C51[0x9C58 - 0x9C51];
  cPathRequestQueue* mpRequestQueue;       // the owner of the movement orders (pathWorldRequestOrder makes one, pathWorldReleaseOrder gives one back)
};

struct sPathSearchList;
struct sPathSearchNodePool;
struct sPathSearchHashTable;
class cPathSearchNode;

// The last member: the path search of the
// movement orders (an A* over tiles and path points), one order at a time. Its lists hold nodes of one pool.
class cPathSearch {
public:
    cPathSearch();
    ~cPathSearch();

  sPathSearchList* mpOpen;            // the open list, best first
  sPathSearchHashTable* mpClosed;     // the closed nodes, 500 lists by hash of the key
  sPathSearchList* mpFree;            // the free nodes
  sPathSearchNodePool* mpPool;        // 12000 nodes
  sControlOrder* mpOrder;          // the order being searched; pathSearchForgetOrder clears it when the order is released
  cPathSearchNode* mpBest;            // the closed node nearest to the goal
  f32 mBestCost;                   // its squared flat distance to the goal
  sPathKey mStartKey;
  sPathKey mGoalKey;
  u32 mSteps;                      // pathSearchRun calls since the start (the search gives up after 90)
  bool mbLandOnly;
  u8 pad_31[3];
  int mState;                      // 2 when ready (pathWorldTestTileFlag2, pathWorldTestTileFlag4); pathWorldResetSearchState resets it to 0
  int mSearchesPerFrame;                      // 2 and 0x1E: set by the world's constructor
  int mStepsPerSearch;
  u8 pad_40[4];
};

class cPathWorld {
public:
    cPathWorld();
    virtual ~cPathWorld() {}              // the zone set, the path graph and the path search are torn down

  sZoneSet mZones;                // its map zones
  cPathGraph mPathGraph;
  cPathSearch mPathSearch;

};

class cPathWorldQuery;
class cReflect;

extern "C" {
int pathWorldTestTileFlag2(cPathWorld* world, const sVector4* position);
int pathWorldTestTileFlag4(cPathWorld* world, const sVector4* position);
void pathWorldResetSearchState(cPathWorld* world);
void pathWorldResetObjectBlocking(cPathWorld* world, cReflect* object);
sControlOrder* pathWorldRequestOrder(cPathWorld* world, cPathWorldQuery* query, int arg);
void pathWorldReleaseOrder(cPathWorld* world, sControlOrder* order);
int pathWorldReadFile(cPathWorld* world);
void pathWorldWriteFile(cPathWorld* world);
void pathfindingUpdate(cPathWorld* world);
}

#endif
