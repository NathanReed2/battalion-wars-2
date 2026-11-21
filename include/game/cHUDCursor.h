// The player's cursor on the HUD: draws the
// cursor sprite (HUD widget 3) turned by the player's view.
#ifndef GAME_CHUDCURSOR_H
#define GAME_CHUDCURSOR_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"

class cHUD;
union sGUIColour;
struct sVec2;

class cSprite;

class cHUDCursor : public cHUDComponent {
public:
    cHUDCursor(cHUD* hud, cHUDVariables* view);
    virtual ~cHUDCursor();
    virtual void render();
    virtual void update();                          // nothing

  sVec2 mPos;                          // the cursor's screen position, copied by the constructor
  sVec2 mScale;
  cSprite* mpSprite;                   // widget 3, looked up by render
  cHUDVariables* mpView;
};

extern "C" {
void hudDrawCursorAt(cHUD* hud, const sVec2* pos, const sGUIColour* colour, f32 scale);
}

#endif
