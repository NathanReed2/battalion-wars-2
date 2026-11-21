// The functions of tequilaParticleSet.cpp that other files call.
#ifndef GAME_TEQUILAPARTICLESET_H
#define GAME_TEQUILAPARTICLESET_H

#include "game/gtypes.h"

struct sTequilaNodeList;
struct sTequilaStripVertex;

extern "C" {
void tequilaAddStripVertex(sTequilaNodeList* set, sTequilaStripVertex* vertex);  // tequilaParticleSet
void tequilaApplySetBlendMode(sTequilaNodeList* set);
void tequilaEndQuadDrawCall();
void tequilaEndStripDrawCall();
void tequilaEnsureSetDevice(sTequilaNodeList* set);
void tequilaOpenQuadDrawCall(sTequilaNodeList* set, int count);
void tequilaOpenStripDrawCall(sTequilaNodeList* set, int count);
void tequilaResetSets();
}

#endif
