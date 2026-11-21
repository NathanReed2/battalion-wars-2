// What the sprite code (cSprite) uses of other files: their functions and globals (the
// constants it defines itself, kSpriteNoScale / kSpriteNoRotation, are declared in cSprite.h).
#ifndef GAME_SPRITE_CALLS_H
#define GAME_SPRITE_CALLS_H

#include "game/gtypes.h"
#include "game/cMemTag.h"
#include "game/net/libc.h"
#include "game/net/sVec2.h"
#include "game/sprite_unit_calls.h"
#include "game/cFreelist.h"

class cViewer;
class sSpriteBasetype;
class sU8Color;
class sVector4;
struct sSprite;
struct sSpriteTextureRequest;

// read signed in some places and unsigned in others
extern u8 gAlphaTestMode;                                   // alpha test mode last set
extern u8 gAlphaCompareReference;                                 // alpha compare function last set
extern s32 gDrawLayerCount;                                // number of draw layers

extern "C" {
void gxSetAlphaCompareMode(int, u8);
}

#endif
