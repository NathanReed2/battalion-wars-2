// The functions of tequilaDraw.cpp that other files call.
#ifndef GAME_TEQUILADRAW_H
#define GAME_TEQUILADRAW_H

#include "game/gtypes.h"

class cTequilaSimpleSprite;
struct sTequilaAxes;
struct sTequilaParticle;
struct sVector3;

extern "C" {
f32 tequilaVec3Dot(const sVector3* a, const sVector3* b);
f32 tequilaVec3InverseLength(const sVector3* v);
int tequilaSpriteBoxFade(cTequilaSimpleSprite* sprite, sTequilaParticle* particle);
void tequilaAxesMultiplyTailCall(sTequilaAxes* result, const sTequilaAxes* a, const sTequilaAxes* b);
void tequilaVec3Normalise(sVector3* v);
void* tequilaGetLockedCache();  // below
}

#endif
