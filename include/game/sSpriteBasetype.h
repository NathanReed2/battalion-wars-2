// Reflected class (cSprite). The shared description of a sprite: texture,
// flags, UV corners, scale, colour and animation data.
#ifndef GAME_SSPRITEBASETYPE_H
#define GAME_SSPRITEBASETYPE_H

#include "game/cEntity.h"
#include "game/sU8Color.h"
#include "game/sVectorXZ.h"
#include "game/cObjectCreateArgs.h"

class cTexture;
class cTypeList;

// The "properties" flags
enum {
    SPRPROP_NONE = 0,
    SPRPROP_ROTATED = 0x1,
    SPRPROP_SCALED = 0x2,
    SPRPROP_TILEDFORANIM = 0x4,
    SPRPROP_ALPHATEST = 0x8,
    SPRPROP_ANIMATE = 0x10,
    SPRPROP_LOOPED = 0x20,
    SPRPROP_ADDITIVE = 0x40,
    SPRPROP_USETEXCOORDS = 0x80,
    SPRPROP_SCALEDCOORDS = 0x100,
    SPRPROP_FRONTEND = 0x800,
    SPRPROP_ANIMATE_RANDOM = 0x1000,
    SPRPROP_XMIRRORED = 0x2000,
    SPRPROP_SUBTRACTIVE = 0x4000,
    SPRPROP_PINGPONG = 0x8000
};

class sSpriteBasetype : public cEntity {
public:
    REFLECT_DECLARE(sSpriteBasetype)

    sSpriteBasetype();

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // The members are named as the properties registered.
  cTexture* texture;                       // cTexture
  u32 properties;                          // sUInt32: SPRPROP_ flags
  sVectorXZ tlUV;
  sVectorXZ brUV;
  sVectorXZ scale;                         // 1, 1 after construction
  sU8Color colour;
  f32 frameTime;                           // sFloat; with the next five, group "anim" ("Animation Data")
  u8 totalFrames;                          // sUInt8
  u8 numRows;
  u8 numColumns;
  u8 startLoop;
  u8 endLoop;
  u8 pad_41[3];
};

#endif
