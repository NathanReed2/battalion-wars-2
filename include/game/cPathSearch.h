// The functions of cPathSearch.cpp that other files call.
#ifndef GAME_CPATHSEARCH_H
#define GAME_CPATHSEARCH_H

#include "game/gtypes.h"

class cPathSearch;
class cPathWorldQuery;
struct sControlOrder;
struct sOrderPath;
struct sTileRef;
struct sVector4;

extern "C" {
f32 pathQueryComputeStartDistanceFactor(const cPathWorldQuery* query, const sVector4* position);
int orderPathFindWaterRunStart(const sOrderPath* path, f32 reach, int stopAtEnd);
int pathSearchStartOrRun(cPathSearch* holder, sControlOrder* order, int arg);
void orderComputeLegDirectionXZ(sControlOrder* order, f32* out, u16 index);
void orderSetPositionAndTile(sControlOrder* order, const sVector4* position, const sTileRef* tile, int value);
void pathSearchForgetOrder(cPathSearch* holder, sControlOrder* order);
void querySetWaterMode(cPathWorldQuery* query, int value);
int pathQueryIsPositionNearDestination(cPathWorldQuery* __restrict query, f32 radius, const sVector4* position);
}

#endif
