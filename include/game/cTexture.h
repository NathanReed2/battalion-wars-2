// The texture a sprite basetype refers to: the name the sprite object is made from and the
// size in pixels.
#ifndef GAME_CTEXTURE_H
#define GAME_CTEXTURE_H

#include "game/gtypes.h"

class cTexture {
public:
    u16 getWidth() const { return mWidth; }
    u16 getHeight() const { return mHeight; }

  u8 pad_00[4];
  char mName[16];          // copied into the sprite object's name
  u8 pad_14[0x10];
  u16 mWidth;              // copied to cSprite::mWidth
  u16 mHeight;
};

#endif
