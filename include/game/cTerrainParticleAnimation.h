// The terrain particle object and its parameter block; the member of cTerrainParticleAnimationBase.
#ifndef GAME_CTERRAINPARTICLEANIMATION_H
#define GAME_CTERRAINPARTICLEANIMATION_H

#include "game/gtypes.h"

// The parameter block of the terrain particles; 8-aligned.
struct sParticleParams {
  union { f32 f[16]; s32 w[16]; } u;
  f32 mAdvanceScale;
  f32 mSpeedScale;
} __attribute__((aligned(8)));

class cTerrainParticleAnimation {
public:
    cTerrainParticleAnimation();
    virtual ~cTerrainParticleAnimation();
    virtual void setParameters(const sParticleParams* params);
    virtual void updateParameters(const sParticleParams* params);
  u32 mAnimationFlags;                        // unused
  sParticleParams mParams;
};

#endif
