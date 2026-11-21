// The state the rectangle widgets evaluate to: sGUIState plus the rectangle's size and shear (built on the stack;
// the texture widget extends it, sGUIRectState).
#ifndef GAME_SGUISHAPESTATE_H
#define GAME_SGUISHAPESTATE_H

#include "game/sGUIState.h"

struct sGUIShapeState : public sGUIState {
    // The state a drawing starts with: the size first, then the shear, y before x.
    sGUIShapeState() {
        size.y = 200.0f;
        size.x = 200.0f;
        shear.y = 0.0f;
        shear.x = 0.0f;
    }
  sVec2 size;
  sVec2 shear;
};

#endif
