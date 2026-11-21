#ifndef GAME_SU8COLOR_H
#define GAME_SU8COLOR_H

#include "game/gtypes.h"

// An RGBA colour, one byte per channel (the member type "sU8Color").
struct sU8Color {
  u8 r;
  u8 g;
  u8 b;
  u8 a;
};

// the default colour, read byte by byte
extern u8 gProbeColour[4];

#endif
