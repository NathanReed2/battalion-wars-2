// The path files' shared declarations and inlines (cPathWorld.cpp, cPathSearch.cpp, cPathRequestQueue.cpp): the other
// path files' functions, the search's helpers and the key / tile inlines. Included after
// those files' headers (the path world, query, order, search node and tile grid types).
#ifndef GAME_PATHSEARCHSHARED_H
#define GAME_PATHSEARCHSHARED_H

extern f32 gPathNodeHeightTolerance;
extern const f32 gPathStartNearFactor;                      // pool floats
extern const f32 gPathStartFactorRange;
extern const f32 gPathHeuristicWeight;                      // 1.5, the weight of the estimate to the goal
extern u32 gGameFrame;
extern "C" void* orderDestruct(void* self, int flags);

extern f32 gGradientGentleRadians;
extern f32 gGradientMediumRadians;
extern f32 gSteepGradientAngle;

extern "C" {
void tileGridComputeTileCoordinates(cTileGrid* grid, int* x, int* z, const sTileRef* tile);
f32 segmentComputeNearestPoint(sVector4* out, const sVector4* point, const sVector4* from, const sVector4* to);
// functions of the other path and tile files
void pathGraphBuild(cPathGraph* set);
int pathEdgeIsPositionNear(const sPathGraphEdge* edge, f32 a, f32 b, const sVector4* position);
sPathGraphEdge* pathNodeFindEdgeTo(sPathGraphNode* node, sPathGraphNode* other);
int pathItemContainsPosition(sPathItem* item, const sVector4* position, int flag);
f32 tileGridGetQueryLineCost(sZoneSet* zones, cPathWorldQuery* query, const sVector4* from, sVector4* to);
sOrderPath* orderPathClear(sOrderPath* path);
f32 pathKeyGetReach(const sPathKey* key);
sTileRef pathGridGetTileAtPosition(cTileGrid* grid, const sVector4* position);
sTileRef tileGridGetTileAtPosition(cTileGrid* grid, const sVector4* position);
}
extern "C" void pathGraphClear(cPathGraph* set);
extern "C" void pathGraphWriteToStream(cPathGraph* set, cXmlFileStream* stream);

// the tile in the cell of a cell number (row << 10 | cell << 2 | position in the cell)
static inline sTileRef tileInCell(cTileGrid* grid, int key) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[key >> 10][(key >> 2) & 0xFF];
    tile.mSubTile = key & 3;
    return tile;
}

// the tile of a tile key, none for -1
static inline sTileRef tileOfKey(cTileGrid* grid, int key) {
    sTileRef tile;
    tile.mpTile = 0;
    tile.mSubTile = 0;
    if (key != -1) {
        tile = tileInCell(grid, key);
    }
    return tile;
}
extern "C" int pathGraphReadOrBuild(cPathGraph* set, cXmlFileStream* stream, int fromStream);

// a value read again
template <class T> static inline T valueOf(const T& value) { return value; }
extern cPathGraph* gPathGraph;
extern cTileGrid* gTileGrid;

// the query, const
extern "C" sPathGraphEdge* pathGraphFindEdgeNearForQuery(cPathGraph* set, f32 distance, const sVector4* position, const cPathWorldQuery* query);
extern "C" void pathGraphMarkDestroyableObject(cPathGraph* set, cReflect* reflect);
extern "C" cTileGrid* tileGridGetGlobal();
extern "C" sPathGraphNode* pathEdgeChooseNearerNode(sPathGraphEdge* __restrict edge, const sVector4* position);

extern "C" {
int pathSearchStart(cPathSearch* holder, sControlOrder* order);
int pathSearchRun(cPathSearch* holder, int budget);
inline void pathSearchEnd(cPathSearch* holder, int status, cPathSearchNode* last, int flag);
inline void pathSearchMakeKeyOfQueryPosition(cPathSearch* holder, sPathKey* key, const cPathWorldQuery* query);
inline bool pathSearchMakeKeyOfQueryDestination(cPathSearch* holder, sPathKey* key, cPathWorldQuery* query);
inline void pathSearchCloseNode(cPathSearch* holder, cPathSearchNode* node);
// defined in cPathSearch.cpp
inline void pathKeyClear(sPathKey* key);
inline int pathKeyIsSet(const sPathKey* key);
inline int pathKeyIsTile(const sPathKey* key);
inline int pathKeyIsEqual(const sPathKey* a, const sPathKey* b);
inline void pathSearchListPushFront(sPathSearchList* list, cPathSearchNode* node);
inline int pathSearchListIsEmpty(const sPathSearchList* list);
inline void pathSearchListDrainInto(sPathSearchList* from, sPathSearchList* to);
inline void pathSearchListTableDrainInto(sPathSearchHashTable* table, sPathSearchList* to);
inline cPathSearchNode* pathSearchListPopFront(sPathSearchList* list);
inline f32 pathSearchNodeGetCost(const cPathSearchNode* node);
inline sPathKey* pathSearchNodeGetKey(cPathSearchNode* node);
inline cPathSearchNode* pathSearchListFindKey(const sPathSearchList* list, const sPathKey* key);
inline cPathSearchNode* pathSearchListGetBack(const sPathSearchList* list);
inline cPathWorldQuery* orderGetQuery(sControlOrder* order);
inline int queryHasNoDestination(cPathWorldQuery* query);
inline sVector4* queryGetDestination(cPathWorldQuery* query);
inline void orderSetPathReachesDestination(sControlOrder* order, bool value);
inline void querySetAvoidPathNodeTiles(cPathWorldQuery* query, u8 value);
inline int queryGetWaterMode(cPathWorldQuery* query);
void orderPathSetItemKey(sOrderPath* path, int index, const sPathKey* key);
void orderShortenPath(sControlOrder* order);
// the search's helpers (cPathSearch.cpp and the other path files)
inline void pathSearchNodeInit(cPathSearchNode* node, sPathKey* key, sPathSearchNodePool* pool, cPathSearchNode* parent, f32 cost, const sVector4* reach);
inline cPathSearchNode* pathSearchListTableFindKey(sPathSearchHashTable* table, const sPathKey* key);
inline void pathSearchListRecycleNode(sPathSearchList* list, cPathSearchNode* node, sPathSearchList* free);
inline void pathSearchListInsertSorted(sPathSearchList* list, cPathSearchNode* node);
sTileRef tileGridFindCrossableTileNear(cTileGrid* grid, const cPathWorldQuery* query, f32 radius, const sVector4* position);
f32 pathKeyGetStepCost(const sPathKey* neighbour, const sPathKey* from, void* query, int* work);
int pathKeyIsNearQueryDestination(const sPathKey* key, cPathWorldQuery* query, f32 radius);
int pathKeyGetNeighbours(const sPathKey* key, sPathKey* out);
int pathKeyGetClass(const sPathKey* key);
}

// the order's query (at +8; orderGetQuery returns it)
static inline cPathWorldQuery* queryOfOrder(sControlOrder* order) {
    return (cPathWorldQuery*)((u8*)order + 8);
}

// The singletons and a key's id through one-line getters.
static inline cPathGraph* pathGraph() {
    return gPathGraph;
}
static inline cTileGrid* tileGrid() {
    return gTileGrid;
}
static inline int idOfKey(const sPathKey* key) {
    return key->mId;
}
// the point at a key's id (-1: none)
static inline sPathGraphNode* nodeOfKey(const sPathKey* key) {
    sPathGraphNode* node = 0;
    int id = idOfKey(key);
    cPathGraph* set = pathGraph();
    if (id != -1) {
        node = &set->mNodes[id];
    }
    return node;
}

// the cell number of a tile, -1 when it has none
static inline int keyOfTile(sTileRef tile) {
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
        sTileRef source = tileOfKey(tileGrid(), key->mId);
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

// nodeOfKind (above) for orderFindReachedLeg, with a non-const key
static inline sPathGraphNode* nodeOfKindMut(sPathKey* key) {
    return key->mType == 2 ? nodeOfKey(key) : 0;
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

// the closed nodes are listed by the address of the key's tile (with its position) or point
static inline u32 hashOfKey(const sPathKey& key) {
    if (key.mType == 1) {
        sTileRef tile;
        sTileRef found = tileOfKind(&key);
        tile = found;
        return (u32)((u8*)tile.mpTile + tile.mSubTile * sizeof(sTileGridCell));
    }
    if (key.mType == 2) {
        return (u32)nodeOfKey(&key);
    }
    return 0;
}

// puts a node in the list of its key's hash
static inline void tableAdd(sPathSearchHashTable* table, cPathSearchNode* node) {
    table->listOf(hashOfKey(node->mKey))->pushFront(node);
}
// the squared length of a vector in x and z
static inline f32 flatLengthSq(const sVector4& v) {
    return v.x * v.x + v.z * v.z;
}

#endif
