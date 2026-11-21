// What the engine core
// uses of the SDK and of other files.
#ifndef GAME_ENGINE_CORE_CALLS_H
#define GAME_ENGINE_CORE_CALLS_H

#include "game/gtypes.h"
#include "game/net/sVec2.h"
#include "game/sGraphicsState.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/cFreelist.h"
#include "game/sHeapArena.h"

class cFreelist;
class cViewer;
class cFrustum;
class cShoreEffectsState;
class cShoreGrids;
class cHeightField;
class cKeptDecal;
class sVector4;

struct sGXIdCounters;
struct cPolynode;
struct sPolyBatch;
struct sU8Color;
struct sQuadtreeObject;
struct sQuadtreeCell;

extern u32 gRandomSeed;                                // the random number seed

extern "C" {
// SDK
void GXSetCurrentGXThread();
// other files
void SCFlush();                                         // SC: waits for the pending settings flush
void quadtreeInsertBelow(void*, sQuadtreeCell*, const f32*, sQuadtreeObject*);
}

#endif
