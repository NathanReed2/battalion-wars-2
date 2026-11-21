// The functions of hudUnitIcons.cpp that other files call.
#ifndef GAME_HUDUNITICONS_H
#define GAME_HUDUNITICONS_H

#include "game/gtypes.h"

class cHUD;
class cSprite;
class cUnit;

extern "C" {
cSprite* hudGetUnitElement(cUnit* unit, cHUD* hud);
cSprite* unitGetSprite(cUnit* unit);
f32 hudCalcUnitSwing(cUnit* unit, f32 amplitude);
}

#endif
