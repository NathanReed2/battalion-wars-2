// The functions of cTequilaParticleSystem.cpp that other files call.
#ifndef GAME_CTEQUILAPARTICLESYSTEM_H
#define GAME_CTEQUILAPARTICLESYSTEM_H

#include "game/gtypes.h"

class cTequilaParticleSystem;
struct sTequilaParticle;

extern "C" {
int tequilaEvictSpriteParticle(cTequilaParticleSystem* self);
int tequilaRecycleFinishedParticles(cTequilaParticleSystem* self);
int tequilaRecycleParticle(cTequilaParticleSystem* self, sTequilaParticle* p);
void effectHandleClearUnusedFrames();
void tequilaComputeViewAxes(cTequilaParticleSystem* self);
void tequilaFreeUnusedFrames();
void tequilaResetFrameUsers();
void tequilaRunMeshNodeParticles(cTequilaParticleSystem*);
void tequilaStepParticles(cTequilaParticleSystem*, sTequilaParticle* p);
void tequilaUpdateSetNodes(cTequilaParticleSystem*);
}

#endif
