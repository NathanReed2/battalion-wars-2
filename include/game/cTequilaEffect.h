// The effect definition a cTequilaEffectResource member points to.
#ifndef GAME_CTEQUILAEFFECT_H
#define GAME_CTEQUILAEFFECT_H

#include "game/gtypes.h"

class cTequilaNode;

class cTequilaEffect {
public:
  u8 pad_00[4];
  cTequilaNode* mpRoot;        // the definition's root node; its particle list holds the running particles
  u8 pad_08[0x84];
  f32 mRadius;                 // checked with isSphereInFrustum before starting the effect
};

#endif
