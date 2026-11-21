// What the Tequila node classes (cTequilaNode) call of the code around them. Parameters are unnamed;
// names are in the trailing comments.
#ifndef GAME_TEQUILACALLS_H
#define GAME_TEQUILACALLS_H

#include "game/gtypes.h"

class cParticleInterface;
class cTequilaNode;
class cTequilaColourRange;
class cHandleBase;
struct sTequilaAxes;
struct sTequilaFrame;
struct sTequilaParam;
struct sTequilaParticle;
struct sTequilaNodeList;
struct sVector4;
class cTequilaParticleSystem;

extern cParticleInterface* gParticleInterface;      // the particle interface (the effect engine's root object, cTequilaParticleSystem)
extern int gTequilaModeFilterMode;                // set by tequilaSetModeFilter
extern int gTequilaModeFilterCompare;                // set by tequilaSetModeFilter (cTequilaParticleSystem)
extern u32 gTequilaRandomSeed;                // the effect code's random seed (tequilaRandom)

extern "C" {
int rand();
f32 tequilaEvaluateDrivenParam(sTequilaParam*, sTequilaParticle*, cTequilaNode*, f32);   // (parameter, particle, its node, time)
f32 tequilaGetPointDistanceSquared(void*, const sVector4*);                                        // the engine's point distance with the position (cTequilaParticleSystem)
void tequilaAxesMultiply(sTequilaAxes*, const sTequilaAxes*, const sTequilaAxes*);   // (out, a, b)
void tequilaAxesFromAngles(sTequilaAxes*, f32, f32, f32);   // (out, a, b, c)
void tequilaColourBlend(u8*, const u8*, const u8*, f32);   // (out, a, b, t)
void tequilaColourRangeEvaluate(cTequilaColourRange*, u8*, sTequilaParticle*, f32);   // (ColourRange, out colour, particle, time)
void tequilaPlaceParticleInFrame(cTequilaNode*, sTequilaParticle*, sTequilaFrame*, int, f32);   // (unused node, particle, frame, attach, time step)
void tequilaApplyParticleToHandle(cTequilaNode*, sTequilaParticle*, sTequilaFrame*, cHandleBase*);   // (unused node, particle, frame, handle)
void tequilaRowsInvert3x3(sVector4*, const sVector4*);   // (out, in)
sTequilaParticle* tequilaAcquireParticle(cTequilaParticleSystem*, cTequilaNode*, int, sTequilaParticle*);   // (system, definition, attach, parent)
bool tequilaParticleAllocBuffer(sTequilaParticle*, u32);   // (particle, size)
void tequilaStepParticle(cTequilaParticleSystem*, sTequilaParticle*);                             // (system, particle): the first step of a new particle (cTequilaParticleSystem)
int tequilaClampPointToTerrain(cTequilaParticleSystem*, f32, const sVector4*, sVector4*);   // (system, margin, point, out)
void tequilaSetAppendNode(sTequilaNodeList*, cTequilaNode*);
void tequilaSetUnlinkNode(sTequilaNodeList*, cTequilaNode*);
void tequilaBeginDrawCall(sTequilaNodeList*, int, int);   // (list, quads, count)
void tequilaFlushSet(sTequilaNodeList*);
void tequilaFlushAllSets();                                                             // (tequilaParticleSet)
void tequilaEndDrawCall();
}

#endif
