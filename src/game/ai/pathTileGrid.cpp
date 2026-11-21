// The tile grid under the path graph: its flags, the tile searches (circles, boxes, lines, quads) and their costs.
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
#include "game/cPathSearch.h"
#include "game/cWeapon.h"
#include "game/cCutsceneSkip.h"
#include "game/cModelInstance.h"
f32 gGradientGentleRadians = 0.17453292f; // the slope angles of pathEdgeInitFromPoints: 10, 20 and 42.5 degrees in radians
f32 gGradientMediumRadians = 0.34906584f;
f32 gSteepGradientAngle = 0.7417649f; // 42.5 degrees: the steep gradient, set again from the gradient settings

// the tile flag tables by the position in the cell (0..3), also read by other files
extern const u16 kTileUnitCountShifts[4];
extern const u16 kTileObjectMasks[4];
extern const u16 kTileFordMasks[4];
extern const u16 kTilePathNodeMasks[4];
extern const u16 kTileNogoZoneMasks[4];
extern const u16 kTileMissionBoundaryMasks[4];
const u16 kTileLayerShifts[4] = {0, 2, 4, 6};                       // shifts of the 2-bit layer field at tile +0
const u16 kTileUnitCountShifts[4] = {0, 3, 6, 9};                       // shifts of the 3-bit field at tile +4
const u16 kTileWaterMasks[4] = {0x100, 0x200, 0x400, 0x800};       // the layer flags (+0)
const u16 kTileObjectMasks[4] = {0x1000, 0x2000, 0x4000, 0x8000};   // masks of the tile flags (+0)
const u16 kTileObjectOpenMasks[4] = {0x1, 0x2, 0x4, 0x8};
const u16 kTileFordMasks[4] = {0x10, 0x20, 0x40, 0x80};           // masks of the tile flags (+2), for the path points
const u16 kTilePathNodeMasks[4] = {0x100, 0x200, 0x400, 0x800};       // masks of the tile flags (+2)
const u16 kTileNogoZoneMasks[4] = {0x1000, 0x2000, 0x4000, 0x8000};
const u16 kTileMissionBoundaryMasks[4] = {0x1000, 0x2000, 0x4000, 0x8000};
extern const f32 gPathBlockedByObjectCostFactor;

// the tile of a grid position
static inline sTileRef tileAt(cTileGrid* grid, int x, int z) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[z][x >> 2];
    tile.mSubTile = x;
    return tile;
}

// the same tile, the position in the cell set first (the order of tileGridFillBlock and the cost cache)
static inline sTileRef tileAtSub(cTileGrid* grid, int x, int z) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[z][x >> 2];
    tile.mSubTile = x;
    return tile;
}

// the grid index of a coordinate (the grid starts at -2048, four units to a column), at most 0x400
static inline int gridIndex(f32 coordinate) {
    f32 shifted = 2048.0f + coordinate;
    u32 index = (u32)(shifted / 4.0f);
    return index < 0x400 ? index : 0x400;
}

// difference-form selects
static inline f32 differenceOf(f32 a, f32 b) {
    return a - b;
}

// the minimum through the second value's difference and a result local
static inline f32 selMin(f32 a, f32 b) {
    f32 d = differenceOf(b, a);
    f32 r = b;
    if (d >= 0.0f) {
        r = a;
    }
    return r;
}

static inline f32 selMax(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

// selMax as a conditional assignment to b
static inline f32 selMaxInPlace(f32 a, f32 b) {
    f32 d = differenceOf(a, b);
    if (d >= 0.0f) {
        b = a;
    }
    return b;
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

// a value read again
template <class T> static inline T valueOf(const T& value) { return value; }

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

    sTileSearchParams()
        : mTestHeight(0.0f), mMarkAction(0), mOpenAction(0), mCounterAction(0), mCounterMode(0), mFlagAction(0), mbTestShape(1), mpBox(0), mpBoxMatrix(0),
          mpSphere(0), mpCapsule(0), mShapeMode(0) {}
};

typedef int (*tTileCallback)(sTileRef tile, void* context);
struct sTileGridSearchTable;
sTileGridSearchTable* gTileSearchTable; // passed on to every search
sTileGridSearchTable* gTileSearchTableNearest; // the second table
cTileGrid* gTileGrid; // the tile grid (the zone set at +4 sets it)

extern "C" {
int tileGridVisitCircle(cTileGrid* grid, const sVector4* position, f32 radius, int arg, tTileCallback callback,
                sTileSearchParams* params, int arg8, sTileGridSearchTable* table);
int tileGridVisitTile(cTileGrid* grid, int x, int z, tTileCallback callback, void* context);
int tileGridVisitRows(cTileGrid* grid, tTileCallback callback, void* context, int firstRow, int lastRow, sTileGridSearchTable* table);
}
extern "C" void tileGridVisitContactTree(cTileGrid* grid, sContactNode* node, int arg, sTileSearchParams* params, int one);

extern const f32 gPathWaterCostFactor;                      // 10, the cost of a point or tile the query should keep out of

extern "C" {
void* memset(void* dst, int value, unsigned long size);
}

extern "C" void tileMarkerMoveTo(sTileMarker* cache, const sVector4* position, f32 radius) {
    if (cache->mState == 1) {
        sVector4 offset = psSub3Pairs(*position, cache->mPosition);
        if (offset.x * offset.x + offset.z * offset.z < 1.0f && (f32)fabs(radius - cache->mRadius) < 0.1f) {
            return;
        }
    }
    tileMarkerClearApplied(cache);
    psCopyVec4(&cache->mPosition, position);
    cache->mRadius = radius;
    tileMarkerSetApplied(cache, 1);
}

extern "C" void tileMarkerClearApplied(sTileMarker* cache) {
    tileMarkerSetApplied(cache, 0);
}

extern "C" {
int tileGridVisitTileCircle(cTileGrid* grid, int x, int z, int height, int arg, tTileCallback callback, void* context,
                sTileGridSearchTable* table);
}

extern "C" void tileMarkerSetApplied(sTileMarker* cache, int state) {
    if (gGame.mpPathWorld->mPathSearch.mState == 2) {
        if (state) {
            if (cache->mState == 1) {
                return;
            }
            cache->mState = 1;
        } else {
            if (cache->mState != 1) {
                return;
            }
            cache->mState = 0;
        }
        sTileSearchParams params;
        if (state) {
            params.mCounterAction = 3;
        } else {
            params.mCounterAction = 4;
        }
        int x = gridIndex(cache->mPosition.x);
        int z = gridIndex(cache->mPosition.z);
        int radius = (int)(0.25f * cache->mRadius);
        tileGridVisitTileCircle(gTileGrid, x, z, radius, 1, tileSearchApplyParamsCallback, &params, gTileSearchTable);
    }
}

extern "C" f32 tileGetCrossingCost(sTileGridCell* cell, int sub, const cPathWorldQuery* query) {
    if (!query->mbIgnoreNogo && (cell->mRouteFlags & kTileNogoZoneMasks[sub])) {
        return 3.402823466e+38f;
    }
    if (!(cell->mOccupancyFlags & kTileMissionBoundaryMasks[sub]) && !query->mbIgnoreBounds) {
        return 3.402823466e+38f;
    }
    if (query->mbAvoidPathNodeTiles && (cell->mRouteFlags & kTilePathNodeMasks[sub])) {
        return 3.402823466e+38f;
    }
    u16 flags = cell->mSurfaceFlags;
    int layered = flags & kTileWaterMasks[sub];
    s32 depth = layered ? (flags >> kTileLayerShifts[sub]) & 3 : 0;
    int slope = layered ? 4 : (flags >> kTileLayerShifts[sub]) & 3;
    if (depth == 0 && slope > query->mMaxGradient) {
        return 3.402823466e+38f;
    }
    if (depth > query->mMaxWaterDepth || depth < query->mMinWaterDepth) {
        return 3.402823466e+38f;
    }
    f32 cost = 4.0f;
    if (depth > 0 && !(cell->mRouteFlags & kTileFordMasks[sub])) {
        if (query->mWaterMode == 1) {
            cost *= gPathWaterCostFactor;
        } else if (query->mWaterMode == 2) {
            return 3.402823466e+38f;
        }
    }
    if (flags & kTileObjectMasks[sub]) {
        if (query->mbAllowBlockedByObject && (cell->mRouteFlags & kTileObjectOpenMasks[sub])) {
            cost *= gPathBlockedByObjectCostFactor;
        } else {
            return 3.402823466e+38f;
        }
    }
    if ((cell->mOccupancyFlags >> kTileUnitCountShifts[sub]) & 7) {
        sTileRef tile;
        tile.mpTile = cell;
        tile.mSubTile = sub;
        sTileRef copy = tile;
        sVector4 position;
        tileGridGetTileMiddle(gTileGrid, &position, &copy, 0);
        f32 factor = pathQueryComputeStartDistanceFactor(query, &position);
        if (query->mbLimitToStartArea && factor > 1.0f) {
            return 3.402823466e+38f;
        }
        cost *= factor;
    }
    return cost;
}

// an entry of the tables behind and (8 bytes; tileSearchTableSetRow fills them)
struct sTileRowCrossing {
    sTileRowCrossing() : mColumn(0), mCrossingCount(0) {}

    int mColumn;
    int mCrossingCount;
};

// the tables tileGridCreateSearchTables makes (0x8004 bytes each): 0x1000 entries and a flag
struct sTileGridSearchTable {
    sTileGridSearchTable() : mbVisiting(0) {}

    sTileRowCrossing mEntries[4][0x400];                       // [end][row]: a row's crossings, lowest first
    u8 mbVisiting;
};

extern "C" void tileGridCreateSearchTables(cTileGrid* grid) {   // grid: not read
    gTileSearchTable = new (gLevelTag, 1) sTileGridSearchTable;
    gTileSearchTableNearest = new (gLevelTag, 1) sTileGridSearchTable;
}

extern "C" void tileGridClear(cTileGrid* grid) {
    for (u32 z = 0; z < 0x400; z++) {
        for (u32 x = 0; x < 0x100; x++) {
            memset(&grid->mCells[z][x], 0, sizeof(sTileGridCell));
        }
    }
    grid->mbFilled = 0;
}

// a tile of the first level format (2 bytes, bits from the top): tileGridReadFromStream turns it into the 6-byte cell
struct sOldTile {
    u16 mLow : 2;           // the layer when mHigh is 0
    u16 mHigh : 2;          // the layer of a tile on water
    u16 mBit4 : 1;
    u16 mBit5 : 1;
    u16 mBit6 : 1;
    u16 mBit7 : 1;
    u16 mBit8 : 1;
    u16 mBit9 : 1;
    u16 mBit10 : 1;
    u16 mBit11 : 5;
};

// the cell of a tile
static inline sTileGridCell* cellOf(const sTileRef& tile) {
    return static_cast<sTileGridCell*>(tile.mpTile);
}

// setLayer through a pointer
static inline void setLayerAt(sTileRef* tile, bool water, int value) {
    if (water) {
        cellOf(*tile)->mSurfaceFlags |= kTileWaterMasks[tile->mSubTile];
    } else {
        cellOf(*tile)->mSurfaceFlags &= ~kTileWaterMasks[tile->mSubTile];
    }
    cellOf(*tile)->mSurfaceFlags &= ~(3 << kTileLayerShifts[tile->mSubTile]);
    cellOf(*tile)->mSurfaceFlags |= (value & 3) << kTileLayerShifts[tile->mSubTile];
}

// the tile at x, z of the first format's loop (the position in the cell masked)
static inline sTileRef oldTileAt(cTileGrid* grid, int x, int z) {
    sTileRef tile;
    tile.mpTile = &grid->mCells[z][x >> 2];
    tile.mSubTile = x & 3;
    return tile;
}

// The first format's bits are turned into the cell's flags in place; `sub` is the position in the cell.
extern "C" int tileGridReadFromStream(cTileGrid* grid, cXmlFileStream* stream, u32 version) {
    grid->mbFilled = 0;
    if (version > 1) {
        return 0;
    }
    switch (version) {
    case 0:
        u16 sub;                // the tile's position in its cell
        for (int x = 0; (u32)x < 0x400; x++) {
            for (u32 z = 0; z < 0x400; z++) {
                sOldTile old;
                memset(&old, 0, sizeof(old));
                if ((u32)streamRead(stream, &old, sizeof(old)) < sizeof(old)) {
                    return 0;
                }
                sTileRef tile;
                tile = oldTileAt(grid, x, z);
                if (old.mHigh == 0) {
                    setLayerAt(&tile, false, old.mLow);
                    sub = tile.mSubTile;
                } else {
                    setLayerAt(&tile, true, old.mHigh);
                    sub = tile.mSubTile;
                }
                if (old.mBit4) {
                    bool open = old.mBit5;
                    cellOf(tile)->mSurfaceFlags |= kTileObjectMasks[sub];
                    if (open) {
                        cellOf(tile)->mRouteFlags |= kTileObjectOpenMasks[sub];
                    } else {
                        cellOf(tile)->mRouteFlags &= ~kTileObjectOpenMasks[sub];
                    }
                }
                if (old.mBit10) {
                    cellOf(tile)->mOccupancyFlags |= kTileMissionBoundaryMasks[sub];
                }
                if (old.mBit6) {
                    cellOf(tile)->mRouteFlags |= kTileFordMasks[sub];
                }
                if (old.mBit9) {
                    cellOf(tile)->mRouteFlags |= kTileNogoZoneMasks[sub];
                }
                if (old.mBit8) {
                    cellOf(tile)->mRouteFlags |= kTilePathNodeMasks[sub];
                }
            }
        }
        break;
    case 1:
        for (u32 z = 0; z < 0x400; z++) {
            for (u32 x = 0; x < 0x100; x++) {
                if ((u32)streamRead(stream, &grid->mCells[z][x], sizeof(sTileGridCell)) < sizeof(sTileGridCell)) {
                    return 0;
                }
            }
        }
        break;
    }
    grid->mbFilled = 1;
    return 1;
}

extern "C" void tileGridWriteToStream(cTileGrid* grid, cXmlFileStream* stream) {
    for (u32 z = 0; z < 0x400; z++) {
        for (u32 x = 0; x < 0x100; x++) {
            streamWrite(stream, &grid->mCells[z][x], sizeof(sTileGridCell));
        }
    }
}

extern "C" void tileGridFill(cTileGrid* grid) {
    for (u32 z = 0; z < 8; z++) {
        for (u32 x = 0; x < 8; x++) {
            tileGridFillBlock(grid, z * 0x80, x * 0x80);
        }
    }
    tileGridBlockBuildingsAndScenery(grid);
    grid->mbFilled = 1;
}

extern "C" {
void tileGridVisitMatrixBox(cTileGrid* grid, const sMatrix* matrix, const sBounds* box, int unused, sTileSearchParams* params);
void tileGridVisitSphere(cTileGrid* grid, const sVector4* position, f32 radius, int unused, sTileSearchParams* params, int arg);
}
extern cMapZonePoolList gMapZonePoolList;           // the zone list (cPoolListRegistry)
extern cSceneryClusterPoolList gSceneryClusterPoolList;           // the list of the scenery clusters (cPoolListRegistry)

// how steep a rise over 4 units is: 0 flat up to 3 steep (the angles of pathEdgeInitFromPoints)
enum eSlopeClass { SLOPE_FLAT, SLOPE_GENTLE, SLOPE_STEEP, SLOPE_SHEER };
static inline eSlopeClass slopeClass(double rise) {
    if (rise > 4.0f * tanf(gSteepGradientAngle)) {
        return SLOPE_SHEER;
    }
    if (rise > 4.0f * tanf(gGradientMediumRadians)) {
        return SLOPE_STEEP;
    }
    if (rise > 4.0f * tanf(gGradientGentleRadians)) {
        return SLOPE_GENTLE;
    }
    return SLOPE_FLAT;
}

// a tile copied field by field (the bit-field inserted: rlwimi)
static inline void copyTile(sTileRef* to, const sTileRef* from) {
    to->mpTile = from->mpTile;
    to->mSubTile = from->mSubTile;
}

// A walk over a pool ring's elements
template <class T>
struct cRingIterator {
    T* mpElement;
    cRingIterator(void* element) : mpElement((T*)element) {}
    T* operator->() const { return mpElement; }
    bool operator!=(void* end) const { return mpElement != end; }
    void operator++() { mpElement = (T*)(sPoolRing::nodeOf(mpElement)->mpNext + 1); }
};

// a zone's flag in the cell's second or third flag word (arguments evaluated in each case: the cell is reloaded there)
static inline void orFlags2(sTileGridCell* cell, const u16* masks, int sub) { cell->mRouteFlags |= masks[sub]; }
static inline void orFlags4(sTileGridCell* cell, const u16* masks, int sub) { cell->mOccupancyFlags |= masks[sub]; }

// the corner heights' range: the minima and maxima as select chains from the first height; the mean height in the corner loop
extern "C" void tileGridFillBlock(cTileGrid* grid, u32 x, u32 z) {
    f32 height[0x81][0x81];
    f32 originX = 4.0f * (u16)x - 2048.0f;
    f32 originZ = 4.0f * (u16)z - 2048.0f;
    for (u32 i = 0; i <= 0x80; i++) {
        for (u32 j = 0; j <= 0x80; j++) {
            sVector4 point(4.0f * i + originX, -1.0f, 4.0f * j + originZ, 1.0f);
            if (point.x > -2048.0f && point.x < 2048.0f && point.z > -2048.0f && point.z < 2048.0f) {
                height[i][j] = groundProbeHeight(grid, &point, 0);
            } else {
                height[i][j] = 0.0f;
            }
        }
    }
    f32 water = gWorld->mWaterHeight + gWorld->mSwellAmplitude;
    for (u32 row = 0; row < 0x80; row++) {
        for (u32 column = 0; column < 0x80; column++) {
            f32 corner = height[column][row];
            f32 low = selMin(selMin(selMin(corner, height[column + 1][row]), height[column][row + 1]), height[column + 1][row + 1]);
            f32 high = selMaxInPlace(selMaxInPlace(selMaxInPlace(corner, height[column + 1][row]), height[column][row + 1]), height[column + 1][row + 1]);
            sTileRef tile;
            sTileRef found = tileAtSub(grid, x + column, z + row);
            tile = found;
            f32 range = high - low;
            int depth = depthClass(water - low);
            if (depth == 0) {
                setLayerAt(&tile, false, slopeClass(fabs(range)));
            } else {
                setLayerAt(&tile, true, depth);
            }
            sVector4 middle;
            sTileRef key;
            copyTile(&key, &tile);
            tileGridGetTileMiddle(grid, &middle, &key, 0);
            sVector4 corners[4];
            f32 xs[4] = {-2.0f, 2.0f, -2.0f, 2.0f};     // the offsets of the tile's four corners from its middle
            f32 zs[4] = {-2.0f, -2.0f, 2.0f, 2.0f};
            for (int c = 0; c < 4; c++) {    // a loop (unrolled): each corner's copy and sums in turn; the mean height in it (its 0.5 leaves the loop first)
                psCopyVec4(&corners[c], &middle);
                corners[c].x += xs[c];
                corners[c].y = 0.5f * (high + low);
                corners[c].z += zs[c];
            }
            for (cRingIterator<cZonePoolEntry> item(gMapZonePoolList.mRing.mpBegin); item != gMapZonePoolList.mRing.mpEnd; ++item) {
                cMapZone* zone;
                int type;
                zone = item->mpObject;
                type = zone->mZoneType;
                if (type == 1 || type == 6 || type == 7) {
                    continue;
                }
                bool touches = false;
                for (u16 k = 0; k < 4; k++) {
                    if (zoneContainsPoint(zone, &corners[k], 0.0f)) {
                        touches = true;
                        break;
                    }
                }
                if (touches) {
                    u16 sub = tile.mSubTile;
                    switch (type) {
                    case 3:
                    case 5:
                        orFlags2(cellOf(tile), kTileNogoZoneMasks, sub);
                        break;
                    case 2:
                        orFlags4(cellOf(tile), kTileMissionBoundaryMasks, sub);
                        break;
                    case 4:
                        orFlags2(cellOf(tile), kTileFordMasks, sub);
                        break;
                    }
                }
            }
        }
    }
}

// a cluster's piece and a piece's node
static inline sSceneryPiece* pieceOf(const cSceneryCluster* cluster, u32 index) { return &cluster->mpPieces[index]; }
static inline sContactNode* nodeOfPiece(const sSceneryPiece* piece) { return piece->mpNode; }

extern "C" void tileGridBlockBuildingsAndScenery(cTileGrid* grid) {
    for (cRingIterator<cGridBlockerPoolEntry> element(gGridBlockerPoolList.mRing.mpBegin); element != gGridBlockerPoolList.mRing.mpEnd; ++element) {
        cWorldObject* owner = element->mpOwner;
        if (owner->getModel()) {
            tileGridVisitObject(grid, owner, 1);
        }
    }
    for (cRingIterator<cSceneryClusterPoolEntry> element(gSceneryClusterPoolList.mRing.mpBegin); element != gSceneryClusterPoolList.mRing.mpEnd; ++element) {
        cSceneryCluster* cluster = static_cast<cSceneryCluster*>(element->mpOwner);
        for (u16 i = 0; i < cluster->mPieceCount; i++) {
            if (nodeOfPiece(pieceOf(cluster, i))) {
                u16 kind;
                sContactInfo* info = contactInfoGetLinkedInfo(nodeOfPiece(pieceOf(cluster, i))->mpInfo, &kind);
                if (info) {
                    sTileSearchParams params;
                    params.mMarkAction = 2;
                    tileGridVisitMatrixBox(grid, &nodeOfPiece(pieceOf(cluster, i))->mTransform, &info->mBox, 0, &params);
                }
            }
        }
    }
}

extern "C" void tileGridVisitObject(cTileGrid* grid, cWorldObject* object, int one) {
    if (!object->mpModel || !object->mpModel->mpNode) {
        return;
    }
    if (object->isKindOf(&cUnit::sClass) && static_cast<cUnit*>(object)->State == 0) {
        return;
    }
    if (object->isKindOf(&cDestroyableObject::sClass)) {
        u32 flags = static_cast<cDestroyableObject*>(object)->mpShape->CollideType;
        if ((flags & 0x800008) == 0x800008) {
            return;
        }
    }
    u16 kind;
    sContactNode* nodes = collisionShapeGetTree(reinterpret_cast<sCollisionShape*>(object->mpModel), &kind);
    sTileSearchParams params;
    params.mMarkAction = 2;
    if (object->isKindOf(&cDestroyableObject::sClass)) {
        if (static_cast<cDestroyableObject*>(object)->isLowObstacle()) {
            params.mOpenAction = 2;
        }
    }
    if (object->isKindOf(&cCapturePoint::sClass)) {
        cCapturePointBase* base = static_cast<cCapturePoint*>(object)->getCapturePointBase();
        if (base->mCapturePointType == 0) {
            f32 radius = object->getModel()->mBoundingRadius;
            tileGridVisitSphere(grid, &object->mPosition, minByDifference(radius, 3.0f), 1, &params, one);
        } else if (base->mCapturePointType == 1) {
            tileGridVisitContactTree(grid, nodes, 1, &params, one);
        }
    } else {
        tileGridVisitContactTree(grid, nodes, 1, &params, one);
    }
}

extern "C" {
void tileGridVisitContactInfo(cTileGrid* grid, const sMatrix* transform, sContactInfo* info, int arg, sTileSearchParams* params,
                 int one);
}

extern "C" void tileGridVisitPhysicsObject(cTileGrid* grid, cPhysicsObject* object, int one) {   // passes 1
    sCollisionShape* shape = object->mpShape;
    if (shape == 0 || shape->mSolid == 0) {
        return;
    }
    u16 kind;
    sContactNode* nodes = collisionShapeGetTree(shape, &kind);
    sTileSearchParams params;
    params.mMarkAction = 1;
    params.mOpenAction = 1;
    params.mCounterMode = 1;
    params.mbTestShape = 0;
    tileGridVisitContactTree(grid, nodes, 1, &params, one);
}

// the second link first
extern "C" void tileGridVisitContactTree(cTileGrid* grid, sContactNode* node, int arg, sTileSearchParams* params, int one) {
    if (node) {
        sContactNode* second = node->mpSecond;
        if (second) {
            tileGridVisitContactTree(grid, second, arg, params, one);
        }
        while (node) {
            tileGridVisitContactInfo(grid, &node->mTransform, node->mpInfo, arg, params, one);
            node = node->mpFirst;
        }
    }
}

extern "C" int worldIntersectSegment(cWorld* world, const sSegment* segment, cProbeHit* hit);

extern "C" void tileGridVisitContactInfo(cTileGrid* grid, const sMatrix* transform, sContactInfo* info, int arg, sTileSearchParams* params,
                            int one) {
    switch (info->mKind) {
    case 0x96:
        tileGridVisitSphere(grid, &transform->mRow[3], info->mSphereRadius, arg, params, one);
        break;
    case 0x97: {
        sCapsule capsule;
        collisionBoxPlacedCapsule(&info->mBox, transform, &capsule);
        f32 radius = maxByDifference(4.0f, capsule.mTop.w);
        sSegment segment;
        f32 hi = psLoadPair(&capsule.mTop.z);
        f32 lo = psLoadPair(&capsule.mTop.x);
        psStorePair(&segment.mStart.x, lo);
        psStorePair(&segment.mStart.z, hi);
        psCopyVec4(&segment.mEnd, &capsule.mBottom);
        cProbeHit hit;
        worldIntersectSegment(gWorld, &segment, &hit);
        if (hit.isHit()) {
            tileGridVisitSphere(grid, &hit.mPosition, radius, arg, params, one);
        } else {
            tileGridVisitSphere(grid, &capsule.mTop, radius, arg, params, one);
            tileGridVisitSphere(grid, &capsule.mBottom, radius, arg, params, one);
        }
        break;
    }
    case 1:
    case 0x1F:
        tileGridVisitMatrixBox(grid, transform, &info->mBox, arg, params);
        break;
    }
}

extern "C" void tileGridVisitSphere(cTileGrid* grid, const sVector4* position, f32 radius, int unused, sTileSearchParams* params, int arg) {
    sSphere sphere;
    psCopyVec4Pairs(sphere, position);
    sphere.w = radius;
    params->mShapeMode = 1;
    params->mpSphere = &sphere;
    params->mTestHeight = 6.7f;
    tileGridVisitCircle(grid, position, radius, 1, tileSearchApplyParamsCallback, params, arg, gTileSearchTable);
}

extern "C" {
void tileSearchParamsSetBox(sTileSearchParams* params, const sBounds* a, const sMatrix* b);
int tileGridVisitQuad(cTileGrid* grid, const sVector4* quad, tTileCallback callback, void* context,
                sTileGridSearchTable* table);
}

extern "C" void tileGridVisitMatrixBox(cTileGrid* grid, const sMatrix* matrix, const sBounds* box, int unused, sTileSearchParams* params) {
    sVector4 corner;
    sVector4 placed[8];
    __ct__8sVector4Fv(&placed[0]);
    __ct__8sVector4Fv(&placed[1]);
    __ct__8sVector4Fv(&placed[2]);
    __ct__8sVector4Fv(&placed[3]);
    __ct__8sVector4Fv(&placed[4]);
    __ct__8sVector4Fv(&placed[5]);
    __ct__8sVector4Fv(&placed[6]);
    __ct__8sVector4Fv(&placed[7]);
    vec4CopyByFloats(&corner, &box->mMin);
    matrixTransformPoint(&corner, matrix, &placed[0]);
    corner.x = box->mMax.x;
    matrixTransformPoint(&corner, matrix, &placed[1]);
    corner.x = box->mMin.x;
    corner.y = box->mMax.y;
    matrixTransformPoint(&corner, matrix, &placed[2]);
    corner.x = box->mMax.x;
    matrixTransformPoint(&corner, matrix, &placed[3]);
    corner.x = box->mMin.x;
    corner.y = box->mMin.y;
    corner.z = box->mMax.z;
    matrixTransformPoint(&corner, matrix, &placed[4]);
    corner.x = box->mMax.x;
    matrixTransformPoint(&corner, matrix, &placed[5]);
    corner.x = box->mMin.x;
    corner.y = box->mMax.y;
    matrixTransformPoint(&corner, matrix, &placed[6]);
    corner.x = box->mMax.x;
    matrixTransformPoint(&corner, matrix, &placed[7]);
    f32 minX;
    f32 minZ;
    f32 maxX = placed[7].x;
    f32 maxZ = placed[7].z;
    minX = maxX;
    minZ = maxZ;
    for (int i = 7; --i >= 0;) {
        if (minX > placed[i].x) {
            minX = placed[i].x;
        }
        if (maxX < placed[i].x) {
            maxX = placed[i].x;
        }
        if (minZ > placed[i].z) {
            minZ = placed[i].z;
        }
        if (maxZ < placed[i].z) {
            maxZ = placed[i].z;
        }
    }
    sVector4 quad[4];
    __ct__8sVector4Fv(&quad[0]);
    __ct__8sVector4Fv(&quad[1]);
    __ct__8sVector4Fv(&quad[2]);
    __ct__8sVector4Fv(&quad[3]);
    quad[0].x = minX;
    quad[0].z = minZ;
    quad[1].x = minX;
    quad[1].z = maxZ;
    quad[2].x = maxX;
    quad[2].z = maxZ;
    quad[3].x = maxX;
    quad[3].z = minZ;
    params->mTestHeight = 6.7f;
    tileSearchParamsSetBox(params, box, matrix);
    tileGridVisitQuad(grid, quad, tileSearchApplyParamsCallback, params, gTileSearchTable);
}

// the larger / smaller of two ints
static inline int maxOfInt(int a, int b) { return a > b ? a : b; }
static inline int minOfInt(int a, int b) { return a < b ? a : b; }

extern "C" int tileGridVisitCircle(cTileGrid* grid, const sVector4* position, f32 radius, int arg, tTileCallback callback,
                           sTileSearchParams* params, int arg8, sTileGridSearchTable* table) {
    int centreX = gridIndex(position->x);
    int centreZ = gridIndex(position->z);
    int reach = (int)(radius / 4.0f);
    if (!arg8 || !arg) {
        return tileGridVisitTileCircle(grid, centreX, centreZ, reach, arg, callback, params, table);
    }
    int fromX = centreX - (reach + 2);
    fromX = fromX > 0 ? fromX : 0;
    int toX = centreX + reach + 2;
    toX = toX < 0x3FF ? toX : 0x3FF;
    int fromZ = centreZ - (reach + 2);
    fromZ = fromZ > 0 ? fromZ : 0;
    int toZ = centreZ + reach + 2;
    toZ = toZ < 0x3FF ? toZ : 0x3FF;
    f32 radiusSq = radius * radius;
    int firstRow = centreZ;
    int lastRow = centreZ;
    for (int z = fromZ; z <= toZ; ++z) {
        bool any = false;
        for (int x = fromX; x <= toX; ++x) {
            sVector4 centre;                    // the middle of the tile (w is not set)
            f32 middleZ = 2.0f + (4.0f * (u16)z - 2048.0f);
            centre.x = 2.0f + (4.0f * (u16)x - 2048.0f);
            centre.y = 0.0f;
            centre.z = middleZ;
            sVector4 offset = psSub3(centre, *position);
            sVector4 clamped = offset;           // the offset cut to the tile's half width of 2
            bool cut = false;
            if (clamped.x < -2.0f) {
                clamped.x = -2.0f;
                cut = true;
            } else if (clamped.x > 2.0f) {
                cut = true;
                clamped.x = 2.0f;
            }
            if (clamped.z < -2.0f) {
                clamped.z = -2.0f;
                cut = true;
            } else if (clamped.z > 2.0f) {
                cut = true;
                clamped.z = 2.0f;
            }
            bool meets = true;
            if (cut) {
                sVector4 outside = psSub3Pairs(offset, clamped);
                if (outside.x * outside.x + outside.z * outside.z > radiusSq) {
                    meets = false;
                }
            }
            if (meets) {
                if (!any) {
                    table->mEntries[0][z].mCrossingCount = 2;
                    table->mEntries[0][z].mColumn = x;
                    table->mEntries[1][z].mColumn = x;
                    firstRow = firstRow < z ? firstRow : z;
                    lastRow = lastRow > z ? lastRow : z;
                    any = true;
                } else {
                    table->mEntries[0][z].mColumn = minOfInt(table->mEntries[0][z].mColumn, x);
                    table->mEntries[1][z].mColumn = maxOfInt(table->mEntries[1][z].mColumn, x);
                }
            }
        }
        if (any) {
            // one more tile on the left
            if (table->mEntries[0][z].mColumn < table->mEntries[1][z].mColumn) {
                table->mEntries[0][z].mColumn--;
            } else {
                table->mEntries[1][z].mColumn--;
            }
        }
    }
    return tileGridVisitRows(grid, callback, params, firstRow, lastRow, table);
}

extern "C" void tileSearchTableSetRow(void* unused, int a, int b, int index, sTileRowCrossing* table) {
    sTileRowCrossing* entry = &table[index];
    entry->mCrossingCount = 2;
    entry->mColumn = a;
    entry[0x400].mColumn = b;
}

extern "C" int tileGridVisitTileCircle(cTileGrid* grid, int x, int z, int height, int arg, tTileCallback callback, void* context,
                           sTileGridSearchTable* table) {
    int firstRow = z - height;
    int lastRow = z + height;
    int i = 0;
    int radius = height;
    int decision = 3 - 2 * radius;
    if (arg) {
        for (; i <= radius; ++i) {
            tileSearchTableSetRow(grid, x - 1 - i, x + i - 1, z + radius, table->mEntries[0]);
            tileSearchTableSetRow(grid, x - 1 - radius, x + radius - 1, z + i, table->mEntries[0]);
            tileSearchTableSetRow(grid, x - 1 - i, x + i - 1, z - radius, table->mEntries[0]);
            tileSearchTableSetRow(grid, x - 1 - radius, x + radius - 1, z - i, table->mEntries[0]);
            if (decision < 0) {
                decision += 4 * i + 6;
            } else {
                decision += 4 * (i - radius) + 10;
                --radius;
            }
        }
        return tileGridVisitRows(grid, callback, context, firstRow, lastRow, table);
    }
    int count = 0;
    for (; i <= radius; ++i) {
        if (!(tileGridVisitTile(grid, x + i, z + radius, callback, context)
              && tileGridVisitTile(grid, x - i, z + radius, callback, context)
              && tileGridVisitTile(grid, x + radius, z + i, callback, context)
              && tileGridVisitTile(grid, x - radius, z + i, callback, context)
              && tileGridVisitTile(grid, x + i, z - radius, callback, context)
              && tileGridVisitTile(grid, x - i, z - radius, callback, context)
              && tileGridVisitTile(grid, x + radius, z - i, callback, context)
              && tileGridVisitTile(grid, x - radius, z - i, callback, context))) {
            return count + 4;
        }
        count += 8;
        if (decision < 0) {
            decision += 4 * i + 6;
        } else {
            decision += 4 * (i - radius) + 10;
            --radius;
        }
    }
    return count;
}

// the callbacks get the tile by value: the caller hands them a copy of its own, which they read through its address
extern "C" int tileGridVisitTile(cTileGrid* grid, int x, int z, tTileCallback callback, void* context) {
    if (x < 0 || (u32)x > 0x400 || z < 0 || (u32)z > 0x400) {
        return 0;
    }
    sTileRef tile;
    tile = tileAt(grid, x, z);
    return callback(tile, context);
}

// a * b in 12-bit fixed point (its operands stay in source order: both are parameters when the product is ordered)
static inline int fixedMul(int a, int b) {
    return a * b / 4096;
}

// the x where the edge from (x0, z0) to (x1, z1) meets the row z (12-bit fixed point)
static inline int edgeCrossing(int z, int z0, int z1, int x0, int x1) {
    return x0 + fixedMul(((z - z0) << 12) / (z1 - z0), x1 - x0);
}

// the rows a quad covers: each row's crossings with the four edges, reduced to the lowest and highest
extern "C" int tileGridVisitQuad(cTileGrid* grid, const sVector4* quad, tTileCallback callback, void* context,
                           sTileGridSearchTable* table) {
    s32 x0 = gridIndex(quad[0].x) - 1;
    s32 x1 = gridIndex(quad[1].x) - 1;
    s32 x2 = gridIndex(quad[2].x) - 1;
    s32 x3 = gridIndex(quad[3].x) - 1;
    s32 z0 = gridIndex(quad[0].z);
    s32 z1 = gridIndex(quad[1].z);
    s32 z2 = gridIndex(quad[2].z);
    s32 z3 = gridIndex(quad[3].z);
    int lastRow = z0 > z1 ? z0 : z1;
    lastRow = z2 > lastRow ? z2 : lastRow;
    lastRow = z3 > lastRow ? z3 : lastRow;
    int firstRow = z0 < z1 ? z0 : z1;
    firstRow = z2 < firstRow ? z2 : firstRow;
    firstRow = z3 < firstRow ? z3 : firstRow;
    if (firstRow < 0) {
        firstRow = 0;
        if (lastRow < 0) {
            return 0;
        }
    }
    if ((u32)lastRow > 0x3FF) {
        lastRow = 0x3FF;
        if ((u32)firstRow > 0x3FF) {
            return 0;
        }
    }
    for (int z = firstRow; z <= lastRow; ++z) {
        u32 count = 0;
        if ((z >= z0 && z <= z1) || (z <= z0 && z >= z1)) {
            table->mEntries[0][z].mColumn = edgeCrossing(z, z0, z1, x0, x1);
            count = 1;
        }
        if ((z >= z1 && z <= z2) || (z <= z1 && z >= z2)) {
            table->mEntries[count++][z].mColumn = edgeCrossing(z, z1, z2, x1, x2);
        }
        if ((z >= z2 && z <= z3) || (z <= z2 && z >= z3)) {
            table->mEntries[count++][z].mColumn = edgeCrossing(z, z2, z3, x2, x3);
        }
        if ((z >= z3 && z <= z0) || (z <= z3 && z >= z0)) {
            table->mEntries[count++][z].mColumn = edgeCrossing(z, z3, z0, x3, x0);
        }
        if (count > 2) {
            int high = table->mEntries[0][z].mColumn;
            int low = high;
            for (u32 i = 1; i < count; ++i) {
                int x = table->mEntries[i][z].mColumn;
                if (x < low) {
                    low = x;
                }
                if (x > high) {
                    high = x;
                }
            }
            table->mEntries[0][z].mColumn = low;
            count = 2;
            table->mEntries[1][z].mColumn = high;
        }
        for (u32 i = 0; i < count; ++i) {
            int x = table->mEntries[i][z].mColumn;
            table->mEntries[i][z].mColumn = x < 0 ? 0 : x;
            x = table->mEntries[i][z].mColumn;
            table->mEntries[i][z].mColumn = (u32)x > 0x3FF ? 0x3FF : x;
        }
        table->mEntries[0][z].mCrossingCount = count;
    }
    return tileGridVisitRows(grid, callback, context, firstRow, lastRow, table);
}

// each row of the table from firstRow to lastRow: the tiles between its two ends (one tile when the row has one)
extern "C" int tileGridVisitRows(cTileGrid* grid, tTileCallback callback, void* context, int firstRow, int lastRow, sTileGridSearchTable* table) {
    table->mbVisiting = 1;
    sTileRowCrossing* row = &table->mEntries[0][firstRow];
    int right;
    int count = 0;
    int left;
    int z = firstRow;
    for (; z <= lastRow; ++row, ++z) {
        if (row->mCrossingCount > 1) {
            right = row[0x400].mColumn;
            left = row->mColumn;
            if (left < right) {
                while (left++ <= row[0x400].mColumn) {      // the tiles left + 1 to the right end + 1
                    tileGridVisitTile(grid, left, z, callback, context);
                    ++count;
                }
            } else {
                while (right++ <= row->mColumn) {
                    tileGridVisitTile(grid, right, z, callback, context);
                    ++count;
                }
            }
        } else {
            tileGridVisitTile(grid, row->mColumn, z, callback, context);
            ++count;
        }
    }
    table->mbVisiting = 0;
    return count;
}

extern "C" int tileSearchApplyParamsCallback(sTileRef tile, void* context) {
    tileApplyParams(context, tile);
    return 1;
}

// what tileSearchKeepHighestCostCallback is given: the query and the best value so far
struct sTileHighestCostSearch {
    const cPathWorldQuery* mpQuery;
    f32 mBest;
};

extern "C" int tileSearchKeepHighestCostCallback(sTileRef tile, void* userData) {
    sTileHighestCostSearch* context = static_cast<sTileHighestCostSearch*>(userData);
    f32 value = tileGetCrossingCost(static_cast<sTileGridCell*>(tile.mpTile), tile.mSubTile, context->mpQuery);
    f32 best = context->mBest;
    f32 bestMinusValue = best - value;
    context->mBest = bestMinusValue >= 0.0f ? best : value;
    return 3.402823466e+38f != context->mBest;
}

// what tileSearchKeepNearFirstCrossableCallback is given: the query, a value and the tiles it found
struct sTileFirstCrossableSearch {
    cPathWorldQuery* mpQuery;
    f32 mValue;
    u8 mFound;
    sTileRef mTile;
    sTileRef mOther;
};

// the tile by value, as tileGridVisitTile calls it
extern "C" int tileSearchKeepNearFirstCrossableCallback(sTileRef tile, void* userData) {
    sTileFirstCrossableSearch* context = static_cast<sTileFirstCrossableSearch*>(userData);
    f32 cost = tileGetCrossingCost(static_cast<sTileGridCell*>(tile.mpTile), tile.mSubTile, context->mpQuery);
    if (3.402823466e+38f == cost) {
        return 1;
    }
    if (context->mFound) {
        context->mTile = tile;
        sTileRef other;
        other.mpTile = context->mOther.mpTile;
        other.mSubTile = context->mOther.mSubTile;
        sVector4 otherMiddle;
        tileGridGetTileMiddle(gTileGrid, &otherMiddle, &other, 0);
        sTileRef here;
        here.mpTile = tile.mpTile;
        here.mSubTile = tile.mSubTile;
        sVector4 hereMiddle;
        tileGridGetTileMiddle(gTileGrid, &hereMiddle, &here, 0);
        f32 reach = context->mValue - 4.0f;
        sVector4 offset = psSub3(hereMiddle, otherMiddle);
        if (psLengthSq3(&offset) > reach * reach) {
            return 0;
        }
    } else {
        context->mOther = tile;
        context->mTile = tile;
        context->mFound = 1;
    }
    return 1;
}

// what tileSearchKeepNearestCallback is given: the query, the position the tiles are measured from and the nearest tile so far
struct sTileNearestSearch {
    const cPathWorldQuery* mpQuery;
    const sVector4* mpPosition;
    sTileRef mTile;
    f32 mBest;                  // squared distance in x and z
};

// the distance through psLengthSq3Keep
extern "C" int tileSearchKeepNearestCallback(sTileRef tile, void* userData) {
    sTileNearestSearch* context = static_cast<sTileNearestSearch*>(userData);
    sTileRef copy;
    copy.mpTile = tile.mpTile;
    copy.mSubTile = tile.mSubTile;
    int work;
    f32 cost = tileGridGetCostUnderQuery(gTileGrid, &copy, context->mpQuery, &work);
    sVector4 middle(0.0f, 0.0f, 0.0f, 1.0f);
    if (cost < 3.402823466e+38f) {
        sTileRef key;
        key.mpTile = tile.mpTile;
        key.mSubTile = tile.mSubTile;
        tileGridGetTileMiddle(gTileGrid, &middle, &key, 0);
        psPairSumSq(psSubVec3KeepXy(&middle, &middle, context->mpPosition));
        middle.y = 0.0f;
        f32 distance = psLengthSq3(&middle);
        if (distance <= context->mBest) {
            context->mBest = distance;
            context->mTile = tile;
        }
    }
    return 1;
}

static inline sTileRef tileOfPosition(cTileGrid* grid, const sVector4* position) {
    int x = gridIndex(position->x);
    int z = gridIndex(position->z);
    return tileAt(grid, x, z);
}

extern "C" sTileRef tileGridGetTileAtPosition(cTileGrid* grid, const sVector4* position) {
    return tileOfPosition(grid, position);
}

// the same code for the path grid
extern "C" sTileRef pathGridGetTileAtPosition(cTileGrid* grid, const sVector4* position) {
    return tileOfPosition(grid, position);
}

// the column and row of a tile (-1 for none)
static inline void tileCoordinates(cTileGrid* grid, int* x, int* z, const sTileRef* tile) {
    *x = -1;
    *z = -1;
    if (tile->mpTile) {
        u32 cell = static_cast<sTileGridCell*>(tile->mpTile) - &grid->mCells[0][0];
        *z = cell >> 8;
        *x = ((cell & 0xFF) << 2) + tile->mSubTile;
    }
}

extern "C" void tileGridComputeTileCoordinates(cTileGrid* grid, int* x, int* z, const sTileRef* tile) {
    tileCoordinates(grid, x, z, tile);
}

// the same code again
extern "C" void pathGridComputeTileCoordinates(cTileGrid* grid, int* x, int* z, const sTileRef* tile) {
    tileCoordinates(grid, x, z, tile);
}

extern "C" void tileGridGetTileMiddle(cTileGrid* grid, sVector4* out, const sTileRef* tile, int adjust) {
    int x;
    int z;
    sTileRef copy = *tile;
    tileGridComputeTileCoordinates(grid, &x, &z, &copy);
    out->x = 2.0f + (4.0f * (u16)x - 2048.0f);
    out->y = -1.0f;
    out->z = 2.0f + (4.0f * (u16)z - 2048.0f);
    out->w = 1.0f;
    if (adjust) {
        out->y = groundProbeHeight(grid, out, 1);
        f32 water = gWorld->mWaterLevel;
        out->y = selMaxInPlace(out->y, water);
    }
}

// The position is __restrict
extern "C" f32 groundProbeHeight(cTileGrid* grid, sVector4* __restrict position, int arg) {   // grid: not read
    cGroundProbe probe;
    psCopyVec4Pairs(probe.mStart, position);
    probe.mFlag = 1;
    f32 xz[2];
    xz[0] = position->x;
    xz[1] = position->z;
    worldProbeTerrainAt(gWorld, xz, &probe.mHit);
    probe.mStart.y = probe.mHit.mPosition.y;
    probe.mEnd.y = probe.mHit.mPosition.y;
    probe.mObjectId = gNoObject[0];
    probe.mEnd.y = probe.castRay(0, 0.0f);
    f32 height = maxByDifference(probe.mStart.y, probe.mEnd.y);
    if (arg) {
        height = selMax(height, gWorld->mWaterLevel);
    }
    return height;
}

// The cost cache of the tile searches lives in the locked cache: the query copy the entries are costed with (0x80 bytes),
// then the heads of 0x209 entry lists. Nothing turns the cache on (the flag below is never written).
struct sTileCostEntry {
    sTileCostEntry(sTileRef tile, f32 cost, sTileCostEntry* next) {
        mTile = tile;
        mCost = cost;
        mpNext = next;
    }

  sTileRef mTile;
  f32 mCost;
  sTileCostEntry* mpNext;
};

struct sTileCostCache {
  u8 mQuery[0x80];
  sTileCostEntry* mBuckets[0x209];
};

extern u8 gTileCostCacheEnabled;                             // the cache is used when set
extern sTileCostEntry* gTileCostNextEntry;                // the next free entry

static inline sTileCostCache* lockedCache() {
    return reinterpret_cast<sTileCostCache*>((u8*)(0xE000 << 16));
}

static inline bool sameTile(sTileRef a, const sTileRef& b) {
    return a.mpTile == b.mpTile && a.mSubTile == b.mSubTile;
}

// the bucket of a tile: its address (with the position in the cell)
static inline u32 bucketOf(sTileRef tile) {
    return (((u32)tile.mpTile + tile.mSubTile * sizeof(sTileGridCell)) >> 1) % 0x209;
}

// the entry of a tile in a list (0 when it has none)
static inline sTileCostEntry* findEntry(sTileCostEntry* entry, sTileRef tile) {
    while (entry) {
        if (sameTile(entry->mTile, tile)) {
            return entry;
        }
        entry = entry->mpNext;
    }
    return 0;
}

// a new entry at the front of a list
static inline void pushEntry(sTileCostEntry*& head, const sTileRef& tile, f32 cost) {
    sTileCostEntry* entry = gTileCostNextEntry;
    gTileCostNextEntry = entry + 1;
    head = new (entry) sTileCostEntry(tile, cost, head);
}

// the cost of a tile (FLT_MAX: the query cannot cross it) through the cache: the list of its bucket (by the tile's address)
// is searched first, a new cost goes to the front of it
static inline f32 costOfTile(sTileRef tile) {
    u32 hash = bucketOf(tile);
    sTileCostCache* cache = lockedCache();
    sTileCostEntry* entry = findEntry(cache->mBuckets[hash], tile);
    if (entry) {
        return entry->mCost;
    }
    f32 cost = tileGetCrossingCost(static_cast<sTileGridCell*>(tile.mpTile), tile.mSubTile, reinterpret_cast<cPathWorldQuery*>(cache));
    pushEntry(cache->mBuckets[hash], tile, cost);
    return cost;
}

// a tile taken over member by member
struct sTileTaken : sTileRef {
    sTileTaken(const sTileRef& tile) {
        mpTile = tile.mpTile;
        mSubTile = tile.mSubTile;
    }
};

// the cost of a tile; it becomes the key tile (the caller's, one for every block)
static inline f32 cachedCost(sTileTaken tile, sTileRef& key) {
    key = tile;
    return costOfTile(key);
}

// the coordinates of a tile, through a copy
static inline void tileCoordinatesOf(cTileGrid* grid, int* x, int* z, sTileRef tile) {
    tileGridComputeTileCoordinates(grid, x, z, &tile);
}

// the ring walked as a midpoint circle
extern "C" f32 tileGridGetCostUnderQuery(cTileGrid* grid, const sTileRef* tile, const cPathWorldQuery* query, int* work) {
    int i;
    f32 best = 0.0f;
    f32 reach = query->mRadius;
    int radius = (int)(reach / 4.0f + 0.5f);
    if (radius == 0 || (static_cast<sTileGridCell*>(tile->mpTile)->mRouteFlags & kTilePathNodeMasks[tile->mSubTile])) {
        best = tileGetCrossingCost(static_cast<sTileGridCell*>(tile->mpTile), tile->mSubTile, query);
        *work = 1;
    } else {
        int x;
        int z;
        tileCoordinatesOf(grid, &x, &z, *const_cast<sTileRef*>(tile));
        if (!gTileCostCacheEnabled) {
            sTileHighestCostSearch context;
            context.mpQuery = query;
            context.mBest = 0.0f;
            *work = tileGridVisitTileCircle(grid, x, z, radius, 0, tileSearchKeepHighestCostCallback, &context, gTileSearchTable);
            best = context.mBest;
        } else {
            sTileRef key;
            int j = radius;
            int decision = 3 - 2 * radius;
            for (i = 0; i <= j; ++i) {
                f32 cost = cachedCost(tileAtSub(grid, x + i, z + j), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x - i, z + j), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x + j, z + i), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x - j, z + i), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x + i, z - j), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x - i, z - j), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x + j, z - i), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                cost = cachedCost(tileAtSub(grid, x - j, z - i), key);
                if (3.402823466e+38f == cost) {
                    return 3.402823466e+38f;
                }
                best = selMax(best, cost);
                if (decision < 0) {
                    decision += 4 * i + 6;
                } else {
                    decision += 4 * (i - j) + 10;
                    --j;
                }
            }
        }
    }
    return best;
}

extern "C" sTileRef tileGridFindCrossableTileNear(cTileGrid* grid, const cPathWorldQuery* query, f32 radius, const sVector4* position) {
    int x = gridIndex(position->x);
    int z = gridIndex(position->z);
    sTileRef found;
    sTileRef atPosition = tileAt(gTileGrid, x, z);
    found = atPosition;
    sTileRef tile;
    tile.mpTile = found.mpTile;
    tile.mSubTile = found.mSubTile;
    int work;
    f32 cost = tileGridGetCostUnderQuery(gTileGrid, &tile, query, &work);
    if (cost < 3.402823466e+38f) {
        return found;
    }
    sTileNearestSearch context;
    context.mpQuery = query;
    context.mpPosition = position;
    context.mTile.mpTile = 0;
    context.mTile.mSubTile = 0;
    context.mBest = 3.402823466e+38f;
    tileGridVisitTileCircle(grid, x, z, (int)(radius / 4.0f), 1, tileSearchKeepNearestCallback, &context, gTileSearchTableNearest);
    return context.mTile;
}

// cross product a x b, w of a: member by member, as the vector library's vector4Cross
static inline sVector4 crossOf(const sVector4& a, const sVector4& b) {
    sVector4 t;
    t.x = a.y * b.z - a.z * b.y;
    t.y = a.z * b.x - a.x * b.z;
    t.z = a.x * b.y - a.y * b.x;
    t.w = a.w;
    return t;
}

extern "C" f32 tileGridGetQueryLineCost(sZoneSet* zones, cPathWorldQuery* query, const sVector4* from, sVector4* to) {
    if (!from) {
        from = &query->mStart;
    }
    if (!to) {
        to = &query->mEnd;
    }
    f32 result;
    f32 radius = query->mRadius;
    if (radius > 2.0f) {
        sVector4 direction = psSub3(*to, *from);
        direction.y = 0.0f;
        divideXyz(direction, psSqrtNewton(psLengthSq3(&direction)));    // normalizeXyz's root as psSqrtNewton
        sVector4 offset = crossOf(direction, gAxisY);
        psScaleVec4InPlace(&offset, radius);
        sVector4 quad[4];
        sVector4 corner0 = psSub3(*from, offset);
        psCopyVec4Pairs(quad[0], &corner0);
        sVector4 corner1 = psSub3(*to, offset);
        psCopyVec4(&quad[1], &corner1);
        sVector4 corner3 = psAdd3(*from, offset);
        register f32 hi;
        register f32 lo;
        register const f32* cornerXy = &corner3.x;
        PS_LOAD_PAIR_INTO(lo, cornerXy);
        psCutPad(cornerXy);
        register const f32* cornerZw = &corner3.z;
        PS_LOAD_PAIR_INTO(hi, cornerZw);
        psStorePair(&quad[3].x, lo);
        psStorePair(&quad[3].z, hi);
        sVector4 corner2 = psAdd3(*to, offset);
        psCopyVec4(&quad[2], &corner2);
        sTileHighestCostSearch context;
        context.mpQuery = query;
        context.mBest = 0.0f;
        tileGridVisitQuad(zones, quad, tileSearchKeepHighestCostCallback, &context, gTileSearchTable);
        result = context.mBest;
        if (3.402823466e+38f != result) {
            sVector4 a = psSub3Pairs(*from, offset);
            sVector4 b = psSub3Pairs(*to, offset);
            result = tileGridGetHighestCostOnLine(zones, query, &a, &b);
            if (3.402823466e+38f != result) {
                sVector4 c = psAdd3(*from, offset);
                sVector4 d = psAdd3(*to, offset);
                result = tileGridGetHighestCostOnLine(zones, query, &c, &d);
            }
        }
    } else {
        result = tileGridGetHighestCostOnLine(zones, query, from, to);
    }
    if (3.402823466e+38f != result) {
        result *= 0.25f;
    }
    return result;
}

// v.xyz / n by value (zero when n is tiny), w from v: divideXyz's result in a vector of its own
static inline sVector4 dividedXyz(const sVector4& v, f32 n) {
    sVector4 r;
    if (n > 1e-6f) {
        f32 scale = 1.0f / n;
        r.x = v.x * scale;
        r.y = v.y * scale;
        r.z = v.z * scale;
    } else {
        r.z = 0.0f;
        r.y = 0.0f;
        r.x = 0.0f;
    }
    r.w = v.w;
    return r;
}

// the direction a by-value division, the step copied back into offset; the visit's result in a
// local before the count's increment
extern "C" int tileGridVisitLine(cTileGrid* grid, const sVector4* from, const sVector4* to, tTileCallback callback, void* context) {
    sVector4 offset = psSub3(*to, *from);
    int count = 0;
    f32 length = fastSqrtAssigned(psLengthSq3(&offset));
    if (length == 0.0f) {
        return 0;
    }
    sVector4 position;
    sVector4 step = psScale4XyFirst(dividedXyz(offset, length), 3.0f);
    psCopyVec4(&offset, &step);
    position = *from;
    while (length > 0.0f) {
        int x = gridIndex(position.x);
        int z = gridIndex(position.z);
        int visited = tileGridVisitTile(grid, x, z, callback, context);
        ++count;
        if (!visited) {
            return count;
        }
        length -= 3.0f;
        psAddVec3(&position, &position, &offset);
    }
    return count;
}

extern "C" f32 tileGridGetHighestCostOnLine(cTileGrid* grid, cPathWorldQuery* query, const sVector4* a, const sVector4* b) {
    sVector4 offset = psSub3Pairs(*b, *a);
    f32 result = 0.0f;
    if (offset.x * offset.x + offset.z * offset.z == 0.0f) {
        return result;
    }
    sTileHighestCostSearch context;
    context.mpQuery = query;
    context.mBest = result;
    tileGridVisitLine(grid, a, b, tileSearchKeepHighestCostCallback, &context);
    return context.mBest;
}

extern "C" sTileRef tileGridSearchLineForTile(cTileGrid* grid, cPathWorldQuery* query, const sVector4* a, const sVector4* b, f32 value) {
    sTileFirstCrossableSearch context;
    context.mpQuery = query;
    context.mValue = value;
    context.mFound = 0;
    context.mTile.mpTile = 0;
    context.mTile.mSubTile = 0;
    context.mOther.mpTile = 0;
    context.mOther.mSubTile = 0;
    tileGridVisitLine(grid, a, b, tileSearchKeepNearFirstCrossableCallback, &context);
    sTileRef result;
    result.mSubTile = context.mTile.mSubTile;
    result.mpTile = context.mTile.mpTile;
    return result;
}

// the objects a line crosses (at most 30)
struct sNearbyObjectList {
  cWorldObject* mpSkip;
  int mCount;
  cWorldObject* mpObjects[30];

    bool add(cWorldObject* object) {
        bool added;
        if (mCount < 30) {
            mpObjects[mCount] = object;
            mCount++;
            added = true;
        } else {
            added = false;
        }
        return added;
    }

    int count() const { return mCount; }

    cWorldObject* get(int index) {
        if (index >= 0 && index < mCount) {
            return mpObjects[index];
        }
        return 0;
    }
};

// what a tile search hands to its callback for an object it touched
struct sSphereQueryHit {
  u8 pad_00[0x20];
  cWorldObject* mpObject;
};

extern "C" int hitListAddWorldObject(sSphereQueryHit* hit, sNearbyObjectList* list);

// a world object with a model changed: the tile search for its shape (tileGridVisitPhysicsObject), and every object found in its
// sphere that answers slot 103 is marked for the same
extern "C" void tileGridVisitWorldObject(cTileGrid* grid, cReflect* reflect) {
    cWorldObject* object = static_cast<cWorldObject*>(reflect);
    if (object->mpModel) {
        sNearbyObjectList list;
        list.mpSkip = object;
        list.mCount = 0;
        sVector4 sphere;
        psCopyVec4Pairs(sphere, &object->mPosition);
        sphere.w = object->mpModel->mpResource->mSize;
        worldQuerySphere(gWorld, &sphere, 0xA0400008, reinterpret_cast<bool (*)(sVector4*, void*)>(hitListAddWorldObject), &list, 3);
        tileGridVisitPhysicsObject(grid, reinterpret_cast<cPhysicsObject*>(object), 1);  // the shape is read either way
        object->mbTileGridStale = 1;
        for (int i = 0; i < list.count(); ++i) {
            if (list.get(i)->blocksPathfinding()) {
                list.get(i)->mbTileGridStale = 1;
            }
        }
    }
}

// a row of a zone's matrix as a vector
static inline const sVector4& zoneRow(const cMapZone* zone, int row) {
    return *reinterpret_cast<const sVector4*>(zone->mMatrix.m[row]);
}

// callers SetNogoZone and SetDamageZoneDamage; the flag is kTileNogoZoneMasks of tileApplyParams
extern "C" void zoneSetTileFlag(sZoneSet* zones, cMapZone* zone, bool on) {
    sTileSearchParams params;
    int mode = on ? 2 : params.mbTestShape;
    params.mFlagAction = mode;
    if (zone->mRadius > 0.0f) {
        tileGridVisitCircle(zones, &zoneRow(zone, 3), zone->mRadius, 1, tileSearchApplyParamsCallback, &params, 0, gTileSearchTable);
    } else {
        // the quad of the box on the ground: the position plus and minus half the z axis and half the x axis
        sVector4 quad[4];
        const sVector4* rows = reinterpret_cast<const sVector4*>(&zone->mMatrix);
        sVector4 axisX = psScale4XyFirstCut(rows[0], 0.5f * zone->mSize.x);
        const sVector4& pos = rows[3];
        sVector4 axisZ = psScale4ZwOwn(rows[2], 0.5f * zone->mSize.z);
        psCopyVec4Pairs(quad[0], &psSub3(psSub3(pos, axisZ), axisX));
        psCopyVec4(&quad[1], &psSub3XyStoredPairs(psAdd3(pos, axisZ), axisX));
        psCopyVec4(&quad[3], &psAdd3(psSub3(pos, axisZ), axisX));
        psCopyVec4(&quad[2], &psAdd3(psAdd3(pos, axisZ), axisX));
        tileGridVisitQuad(zones, quad, tileSearchApplyParamsCallback, &params, gTileSearchTable);
    }
}

extern "C" int terrainGetWaterDepthClass(cTileGrid* grid, const sVector4* position) {
    f32 water = gWorld->mWaterLevel;
    f32 ground = getTerrainHeight(0, position->x, position->z);
    return depthClass(water - ground);
}

extern "C" int hitListAddWorldObject(sSphereQueryHit* hit, sNearbyObjectList* list) {
    cWorldObject* object = hit->mpObject;
    if (object != list->mpSkip && object->isKindOf(&cWorldObject::sClass)) {
        if (object->isTankCrushable() && !objectIsLive(static_cast<cUnit*>(object))) {
            return 1;
        }
        if (!list->add(object)) {
            return 0;
        }
    }
    return 1;
}

// marks a tile position with the +0 flag and sets or clears its +2 flag; the cell and the bit index are parameters
static inline void markTile(sTileGridCell* cell, int i, bool open) {
    cell->mSurfaceFlags |= kTileObjectMasks[i];
    if (open) {
        cell->mRouteFlags |= kTileObjectOpenMasks[i];
    } else {
        cell->mRouteFlags &= ~kTileObjectOpenMasks[i];
    }
}

// a tile search callback target: applies what the search was asked for (zoneSetTileFlag, tileMarkerSetApplied) to a tile position; with
// mbTestShape set only where the tile's square meets the shape (mShapeMode: 1 sphere, 2 box and matrix, 3 capsule)
static inline void setBits3(sTileGridCell* cell, int shift, u32 value) {
    cell->mOccupancyFlags = (u16)(cell->mOccupancyFlags & ~(7 << shift)) | ((value & 7) << shift);
}
// case 3's tile copy
static inline void tileCoordsByValue(sTileRef position, int* x, int* z) {
    pathGridComputeTileCoordinates(gTileGrid, x, z, &position);
}
extern "C" void tileApplyParams(void* context, sTileRef tile) {
    sTileSearchParams* params = static_cast<sTileSearchParams*>(context);
    if (params->mbTestShape) {
        sTileRef copy;
        copy.mpTile = tile.mpTile;
        copy.mSubTile = tile.mSubTile;
        sVector4 centre;
        tileGridGetTileMiddle(gTileGrid, &centre, &copy, 1);
        sBounds square;
        f32 maxX;
        f32 maxZ = centre.z + 2.0f;
        f32 maxY = centre.y + params->mTestHeight;
        maxX = centre.x + 2.0f;
        f32 minZ = centre.z - 2.0f;
        f32 minY = valueOf(centre.y);
        square.mMin.z = minZ;
        square.mMin.y = minY;
        square.mMin.x = centre.x - 2.0f;
        square.mMax.x = maxX;
        square.mMax.y = maxY;
        square.mMax.z = maxZ;
        square.mMax.w = 1.0f;
        square.mMin.w = 1.0f;
        switch (params->mShapeMode) {
        case 0:
            break;
        case 2:
            if (!boundsAreBoxesIntersectingThroughMatrix(&square, params->mpBox, params->mpBoxMatrix)) {
                return;
            }
            break;
        case 1: {
            sVector4 nearest;
            if (!boundsIntersectSphere(&square, params->mpSphere, &nearest)) {
                return;
            }
            break;
        }
        case 3: {
            int x;
            int z;
            tileCoordsByValue(tile, &x, &z);                   // the position is not used afterwards
            sMatrix identity;
            psSetIdentity44Pairs(identity);
            sVector4 point;
            sVector4 normal;
            if (!capsuleIntersectBounds(params->mpCapsule, &square, &identity, &point, &normal)) {
                return;
            }
            break;
        }
        }
    }
    if (params->mMarkAction == 2) {
        markTile(cellOf(tile), tile.mSubTile, params->mOpenAction == 2);
    } else if (params->mMarkAction == 1) {
        cellOf(tile)->mSurfaceFlags &= ~kTileObjectMasks[tile.mSubTile];
        cellOf(tile)->mRouteFlags &= ~kTileObjectOpenMasks[tile.mSubTile];
    }
    if (params->mFlagAction == 2) {
        cellOf(tile)->mRouteFlags |= kTileNogoZoneMasks[tile.mSubTile];
    } else if (params->mFlagAction == 1) {
        cellOf(tile)->mRouteFlags &= ~kTileNogoZoneMasks[tile.mSubTile];
    }
    if (params->mCounterAction == 2) {
        return;
    }
    if (params->mCounterAction == 1) {
        return;
    }
    if (params->mCounterAction == 3) {
        // the 3-bit counter of the position (read by tileGetCrossingCost) goes up to 7
        u32 count;
        int shift = kTileUnitCountShifts[tile.mSubTile];
        count = (valueOf(cellOf(tile)->mOccupancyFlags) >> shift) & 7;
        if (count < 7) {
            setBits3(cellOf(tile), shift, count + 1);
        }
    } else if (params->mCounterAction == 4) {
        // and down to 0
        u32 count;
        int shift = kTileUnitCountShifts[tile.mSubTile];
        count = (valueOf(cellOf(tile)->mOccupancyFlags) >> shift) & 7;
        if (count != 0) {
            setBits3(cellOf(tile), shift, count - 1);
        }
    }
}

extern "C" void tileSearchParamsSetBox(sTileSearchParams* params, const sBounds* a, const sMatrix* b) {
    params->mpBox = a;
    params->mShapeMode = 2;
    params->mpBoxMatrix = b;
}

