// A HUD layout slot: a text bar of the HUD.
#ifndef GAME_SHUDTEXTBAR_H
#define GAME_SHUDTEXTBAR_H

#include "game/gtypes.h"
#include "game/net/sVec2.h"

class cHUD;

struct sHUDTextBar {
    sHUDTextBar(cHUD*, int, const sVec2&, bool, f32);     // (hud, widget id, position, flag, value)

  sVec2 mPos;
  int mId;
  cHUD* mpHud;
  f32 mAlpha;                      // 1.0 after construction; the list's alpha
  f32 mPadding;
  u8 mFlag;
};

#endif
