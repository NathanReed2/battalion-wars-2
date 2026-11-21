// The functions of terrainParticleGrid.cpp that other files call.
#ifndef GAME_TERRAINPARTICLEGRID_H
#define GAME_TERRAINPARTICLEGRID_H

#include "game/gtypes.h"

class cTerrainParticleGrid;

extern "C" {
void particleGridReleaseCell(cTerrainParticleGrid* self, u32 x, u32 y);
cTerrainParticleGrid* particleGridInit(cTerrainParticleGrid* self);  // constructor
void* particleGridNew(u32);  // operator new
void particleGridCreateFreelist(u32 count);
void particleGridDestroyFreelist();
cTerrainParticleGrid* particleGridDestroy(cTerrainParticleGrid* self, int flag);  // destructor with the delete flag
}

#endif
