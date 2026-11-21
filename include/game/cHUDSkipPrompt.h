// The HUD's cutscene skip prompt (made by the HUD's constructor):
// a button sprite and a line of text ("skip cutscene" / "request sent", strings 0x28 / 0x29) that fade in while a skip
// vote is open.
#ifndef GAME_CHUDSKIPPROMPT_H
#define GAME_CHUDSKIPPROMPT_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/sGUIState.h"

class cHUDSkipPrompt : public cHUDComponent {
public:
    cHUDSkipPrompt(cHUD* hud, cHUDVariables* view);
    virtual ~cHUDSkipPrompt();
    virtual void render();
    virtual void update();

    void drawPrompt();

  cHUD* mpHud;
  cHUDVariables* mpView;                     // the HUD's view
  u8 mShowSkip;                            // the button and string 0x28
  u8 mShowSent;                            // the button and string 0x29
  u8 mShowCursor;                          // draws sprite 0x111 at the cursor x
  sGUIBounds mBounds;                      // what the last sprite draw covered (cSprite::draw's third argument)
  f32 mFade;                               // seconds, 0 to 0.5; / restart it
};

#endif
