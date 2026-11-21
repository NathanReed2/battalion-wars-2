#ifndef GAME_TEQUILAPARTICLEDEPTH_H
#define GAME_TEQUILAPARTICLEDEPTH_H

#include "game/sTequilaParticle.h"
#include "game/sTequilaFrame.h"
#include "game/sVector3.h"
#include "game/tequilaCalls.h"
#include "game/kuju_ps.h"

// A particle's squared distance from the engine's point, its position turned into the world when it has a frame.
// tequilaGetParticleDistanceSquared is the out-of-line copy.
inline f32 particleWorldDistanceSq(void* engine, sTequilaParticle* particle) {
    if (particle->mpFrame) {
        sVector3 point;
        psDotRows3StoreSteps(&point, particle->mpFrame->mRow, &particle->mPosition);
        psAddVec3ToZPair(&point, &particle->mpFrame->mTranslation);
        return tequilaGetPointDistanceSquared(engine, (const sVector4*)&point);
    }
    return tequilaGetPointDistanceSquared(engine, &particle->mPosition);
}

// the same as an inline of its own
inline f32 particleDepth(void* engine, sTequilaParticle* particle) {
    return particleWorldDistanceSq(engine, particle);
}

#endif
