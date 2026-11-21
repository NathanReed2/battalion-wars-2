// The functions of hudTargetMarker.cpp that other files call.
#ifndef GAME_HUDTARGETMARKER_H
#define GAME_HUDTARGETMARKER_H

#include "game/gtypes.h"

struct cObjectId;
class cSprite;

class cHUD;
class cUnit;
class cOrderUnit;
struct sVec2;

extern "C" {
u32 armyGetBarColour(u32 army);  // an army's colour, as a word
u32 armyGetColour(u32 army);
u32 hudGetGreenColour();
u32 hudGetRedColour();  // returns an sU8Color as a word
u32 hudGetRelationColour(cOrderUnit* target, cOrderUnit* unit);  // a colour word for the lock target
u32 unitGetArmyColour(cUnit* unit);
void hudDrawTargetMarker(cOrderUnit* target, sVec2 pos, f32 alpha, cHUD* hud);
void hudDrawUnitTargetMarker(cUnit* unit, sVec2 pos, cHUD* hud, f32 alpha);
void markerBlinkUpdate();
cSprite* hudGetMarkerSpriteOfHolder(int index);
f32 screenWidenX(f32 x);
u32 hudGetGreyColour();
u32 hudGetWhiteColour(cOrderUnit*, cOrderUnit*);
void hudDrawHolderTargetMarker(cOrderUnit* unit, sVec2 pos, cHUD* hud, f32 alpha);
void hudDrawSeatCount(cOrderUnit* unit, sVec2 pos, cHUD* hud, f32 alpha);
void hudUpdateTargetName(cOrderUnit* object, cObjectId);
}

#endif
