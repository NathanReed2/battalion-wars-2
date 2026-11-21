// Animation of the terrain particles: the
// parameters (angle, movement and scale of four layers) drive the particle object, which is updated when they change.
#ifndef GAME_CTERRAINPARTICLEANIMATIONBASE_H
#define GAME_CTERRAINPARTICLEANIMATIONBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/cTerrainParticleAnimation.h"

extern "C" sParticleParams* particleParamsSetDefaults(sParticleParams* params);

// A second base class: holds the parameter block
struct sTerrainParticleParams : sParticleParams {
    sTerrainParticleParams() { particleParamsSetDefaults(this); }
};

class cTerrainParticleAnimationBase : public cBase, public sTerrainParticleParams {
public:
    REFLECT_DECLARE(cTerrainParticleAnimationBase)
    cTerrainParticleAnimationBase();
    virtual ~cTerrainParticleAnimationBase();
    virtual void onPropertyChanged(const cFxString& name, int index);
    virtual void onLevelLoaded();

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

    // params 4..7 mfAngleSpeed1-4, 8..11 mfAngleMovmement1-4, 12..15 mfScale1-4,
    // mAdvanceScale mfAngleSpeedScale, mSpeedScale mfAngleMovementScale
    sParticleParams& params() { return *this; }

  cTerrainParticleAnimation mParticles;
    u8 mReady;                                           // set by onLevelLoaded
};

#endif
