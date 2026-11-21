// What spriteInitFromTextureRequest (sprite object from a texture) takes: the texture names
// and two flag words.
#ifndef GAME_SSPRITETEXTUREREQUEST_H
#define GAME_SSPRITETEXTUREREQUEST_H

#include "game/gtypes.h"

struct sSpriteTextureRequest {
  char mName[16];
  char mName2[16];             // empty for sprites
  u64 mFlagsA;                 // 0x1460 for sprites
  u64 mFlagsB;
};

#endif
