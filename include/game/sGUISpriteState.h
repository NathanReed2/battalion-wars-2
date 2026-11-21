// The state a sprite widget and the scripted sprite hand to the sprite drawing: sGUIState with the
// sprite, its scale and its angle behind it.
#ifndef GAME_SGUISPRITESTATE_H
#define GAME_SGUISPRITESTATE_H

#include "game/sGUIState.h"

class cSprite;

struct sGUISpriteState : sGUIState {
    // The base's defaults, then the sprite, the angle and the scale (y before x)
    sGUISpriteState() : mpSprite(0), mAngle(0.0f) {
        mScale.y = 1.0f;
        mScale.x = 1.0f;
    }
  cSprite* mpSprite;
  sVec2 mScale;
  f32 mAngle;                          // degrees
};

#endif
