// The functions of pathTileGrid.cpp that other files call.
#ifndef GAME_PATHTILEGRID_H
#define GAME_PATHTILEGRID_H

#include "game/gtypes.h"
#include "game/net/cPathWorld.h"

class cMapZone;

class cPathWorldQuery;
class cReflect;
struct cTileGrid;
struct cXmlFileStream;
struct sTileRef;
struct sTileGridCell;
struct sVector4;

extern "C" {
f32 tileGetCrossingCost(sTileGridCell* cell, int sub, const cPathWorldQuery* query);
f32 tileGridGetCostUnderQuery(cTileGrid* grid, const sTileRef* tile, const cPathWorldQuery* query, int* work);
f32 tileGridGetHighestCostOnLine(cTileGrid* grid, cPathWorldQuery* query, const sVector4* a, const sVector4* b);
f32 tileGridGetQueryLineCost(sZoneSet* zones, cPathWorldQuery* query, const sVector4* from, sVector4* to);
int terrainGetWaterDepthClass(cTileGrid* grid, const sVector4* position);
int tileGridReadFromStream(cTileGrid* grid, cXmlFileStream* stream, u32 version);
int tileSearchApplyParamsCallback(sTileRef tile, void* context);
int tileSearchKeepNearFirstCrossableCallback(sTileRef tile, void* userData);
sTileRef pathGridGetTileAtPosition(cTileGrid* grid, const sVector4* position);
void tileApplyParams(void* context, sTileRef tile);
void tileGridBlockBuildingsAndScenery(cTileGrid* grid);
void tileGridClear(cTileGrid* grid);
void tileGridComputeTileCoordinates(cTileGrid* grid, int* x, int* z, const sTileRef* tile);
void tileGridFill(cTileGrid* grid);
void tileGridFillBlock(cTileGrid* grid, u32 x, u32 z);
void tileGridGetTileMiddle(cTileGrid* grid, sVector4* out, const sTileRef* tile, int adjust);
void tileGridVisitWorldObject(cTileGrid* grid, cReflect* reflect);
void tileGridWriteToStream(cTileGrid* grid, cXmlFileStream* stream);
f32 groundProbeHeight(cTileGrid* grid, sVector4* __restrict position, int arg);
void zoneSetTileFlag(sZoneSet* zones, cMapZone* zone, bool on);
}

// The path finder: a flag lets blocked paths block again.
extern cTileGrid* gTileGrid;

#endif
