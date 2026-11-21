// The functions of terrainParticleCell.cpp that other files call.
#ifndef GAME_TERRAINPARTICLECELL_H
#define GAME_TERRAINPARTICLECELL_H

#include "game/gtypes.h"

struct sParticleCell;

class cTerrainParticleAnimation;

extern "C" {
void particleParamsCopyToGlobal(cTerrainParticleAnimation* object);
void particleSetAlphaDistance(f32 value);  // and alpha distance
void particleSetViewRange(f32 value);  // the terrain particles' view distance
int particleCellGetFreelistCount();
void particleCellApplyPair(sParticleCell* a, const u8* pair);
void particleDrawBegin();
void particleDrawEnd();
void particleParamsUpdateGlobal();
void particleCellCreateFreelist(u32 count);
void particleCellDestroyFreelist();
}

#endif
