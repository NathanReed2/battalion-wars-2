// What spriteInitFromMaterial (a sprite set up from a material) reads: up to four texture names, the colour and a list of
// (command, argument) words that adjust the sprite.
#ifndef GAME_SSPRITEMATERIAL_H
#define GAME_SSPRITEMATERIAL_H

#include "game/gtypes.h"
#include "game/sU8Color.h"

struct sSpriteMaterialCommand {
  u16 mCommand;                 // 1: wrap mode of a layer, 2: blend equation, 3: blend, 4: cull, 5: layer flag, 6: flag bits
  u16 mArgument;                // layer index in the high byte for commands 1 and 5
};

struct sSpriteMaterial {
  char mNames[4][0x20];        // a texture name per layer, empty for none
  sU8Color mColour;
  u32 mCommandCount;
  sSpriteMaterialCommand mCommands[1];
};

#endif
