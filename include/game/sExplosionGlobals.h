// A small object of cExplosion with one instance, made from cGame::init.
// Only the constructor shows the members.
#ifndef GAME_SEXPLOSIONGLOBALS_H
#define GAME_SEXPLOSIONGLOBALS_H

#include "game/gtypes.h"

struct sExplosionGlobals {
    sExplosionGlobals();                                 // clears the instance pointer, then every member

  u8 mbFlashActive;
  u8 mbFlashFading;
  u8 mFlashPlayer;
  u8 pad_3;
  u32 mFlashStartTime;
  u32 mFlashEndTime;
};

extern sExplosionGlobals* gExplosionGlobals;

#endif
