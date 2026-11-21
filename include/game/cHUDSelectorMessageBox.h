#ifndef GAME_CHUDSELECTORMESSAGEBOX_H
#define GAME_CHUDSELECTORMESSAGEBOX_H

#include "game/gtypes.h"

// A part of the HUD entity; its constructor only runs the base constructor.
struct cHUDMessageBoxState {
    cHUDMessageBoxState();
  u32 mState;
  u32 mNextState;
  u8 mbActive;
  u32 mTimer;
  f32 mSlideSpeed;
  f32 mSlideOffset;
};

struct cHUDSelectorMessageBox : public cHUDMessageBoxState {
    cHUDSelectorMessageBox();
};

#endif
