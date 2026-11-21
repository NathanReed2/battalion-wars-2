// The texture coordinates of the quad draws (draw2dTexturedBoxS16): two u16.
#ifndef GAME_SUV16_H
#define GAME_SUV16_H

#include "game/gtypes.h"

// aligned(4): a {1, 1} initialiser is copied as one word
struct sUV16 {
  u16 u;
  u16 v;
} __attribute__((aligned(4)));

#endif
