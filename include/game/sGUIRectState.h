// The state the texture widgets (and the script's RenderTexture) evaluate to: sGUIState plus the rectangle and the
// texture to draw.
#ifndef GAME_SGUIRECTSTATE_H
#define GAME_SGUIRECTSTATE_H

#include "game/sGUIShapeState.h"

struct sSprite;

struct sGUIRectState : public sGUIShapeState {
    // The state a drawing starts with.
    sGUIRectState() {
        mpSprite = 0;
        sVec2 zero = {0.0f, 0.0f};
        uvPos = zero;
        uvSize = zero;
    }
  sSprite* mpSprite;                   // the renderer object to draw
  sVec2 uvPos;
  sVec2 uvSize;
};

#endif
