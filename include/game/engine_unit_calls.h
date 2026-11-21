// What the engine uses of
// other files.
#ifndef GAME_ENGINE_UNIT_CALLS_H
#define GAME_ENGINE_UNIT_CALLS_H

#include "game/gtypes.h"
#include "MSL/internal/va_list.h"
#include "revolution/GX.h"

class cDiscErrorScreen;
class cDecal;
class cFlatDecal;
struct sTextLayout;
struct sTextLayoutDirect;
struct sFont;
struct sTextRect;
struct sVec2;
struct sU8Color;
struct sFreelist;

extern s32 gCurrentMemoryFrame;                                // heap of the level being set up (1 or 2)
extern s32 gDrawLayerCount;                                // number of draw layers

class cFont;

extern "C" {

// the engine's own functions that it calls before it defines them
struct sDecalPoint;
struct sDecalPlane;
cFlatDecal* decalCreate(u32 owner, u32 spriteIndex, const sTextRect* uv, u8 priority, const sDecalPoint* points,
                         const sDecalPlane* plane, u8 depthUpdate, u32 word6C);
#if BUILD_VERSION >= BW2_JP
unsigned char fontGetBitmapCharWidth(sFont* font, u32 ch);  // JP: a two-byte character's width with the spacing
#endif
}

#endif
