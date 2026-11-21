// The particle cells of a terrain particle generator (cTerrainParticleGeneratorBase's mCells): constructor
// and destructor in cTerrainParticleGeneratorData, whose C vtable holds the destructor and the cells' other
// operations (cTerrainParticleCells, called through operator->).
#ifndef GAME_STERRAINPARTICLECELLS_H
#define GAME_STERRAINPARTICLECELLS_H

#include "types.h"

class cTerrainParticleCells;
struct sTerrainOwner;

struct sTerrainParticleCells {
    sTerrainParticleCells();
    ~sTerrainParticleCells();                   // the generator's destructor destroys it as its member

    cTerrainParticleCells* operator->() { return reinterpret_cast<cTerrainParticleCells*>(this); }

  void** mpVtbl;                   // a C vtable (cTerrainParticleGeneratorData)
  f32 mfSizeX;                      // the cells' copy of the generator's parameters (setParams)
  f32 mfSizeY;
  f32 mfSizeVariationX;
  f32 mfSizeVariationY;
  f32 mfPosVariation;
  f32 mfSlopeAngleRangeBegin;
  f32 mfSlopeAngleRangeEnd;
  f32 mfSlopeCosMin;
  f32 mfSlopeCosMax;
  f32 mfDensity;
  sTerrainOwner* mpTerrainTexture;
  s32 mParticleTexture;
  s32 mSprite;
  s32 meMaterialAlphaMode;
  s32 meTextureFrameFormat;
  f32 mfTextureFrameWeight0;
  f32 mfTextureFrameWeight1;
  f32 mfTextureFrameWeight2;
  f32 mfTextureFrameWeight3;
  f32 mfTextureFrameWeightTotal;
  f32 mfTextureFrameSkewSize0;
  f32 mfTextureFrameSkewSize1;
  f32 mfTextureFrameSkewSize2;
  f32 mfTextureFrameSkewSize3;
  f32 mfTextureFrameSizeVariation0;
  f32 mfTextureFrameSizeVariation1;
  f32 mfTextureFrameSizeVariation2;
  f32 mfTextureFrameSizeVariation3;
  s32 miBlendOverlapRange;
  f32 mfBlendSizeScaleMin;
  s32 miFlags;
  f32 mfAspectX;
  f32 mfAspectY;
  s32 meAnimationType;
  f32 mfAnimationStrength;
};

#endif
