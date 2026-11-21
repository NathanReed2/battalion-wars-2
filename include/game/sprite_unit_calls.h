// The sprite code (sSprite): its functions that other code calls, and what it calls of other files.
#ifndef GAME_SPRITE_UNIT_CALLS_H
#define GAME_SPRITE_UNIT_CALLS_H

#include "game/gtypes.h"
#include "game/sSprite.h"
#include "game/sSpriteTextureRequest.h"
#include "revolution/GX.h"
#include "revolution/OS.h"

class cFreelist;
struct sTexture;
struct sFreelistFull;

extern "C" {
void drawStateSetFogMode(int mode);
}

#endif
