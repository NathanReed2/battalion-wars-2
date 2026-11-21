// The prompt the HUD shows for the player's current interaction target: an icon and a line of text at the cursor
#ifndef GAME_CHUDINTERACTIONPROMPT_H
#define GAME_CHUDINTERACTIONPROMPT_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cSprite.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"

class cHUDInteractionPrompt : public cHUDComponent {
public:
    cHUDInteractionPrompt(cHUD* hud, cHUDVariables* view);
    virtual ~cHUDInteractionPrompt();
    virtual void render();
    virtual void update();

    void setEnabled(u8 enabled);
    bool isActive();
    void updateState();
    void chooseTargetPrompt();                                // state 2: the prompt for the interaction target
    void chooseDefault();                               // no target
    void updateFade();
    void setFade(f32 time);

    static void selectPrompt(cHUD* hud, int mode, cSprite** icon, const wchar_t** text, cSprite** background,
                             cOrderUnit* target);

  cHUD* mpHud;
  cHUDVariables* mpView;                      // the HUD's view
  cSprite* mpIcon;
  cSprite* mpPrevIcon;
  cSprite* mpBackground;
  f32 mIconAlpha;
  f32 mIconFadeTime;
  f32 mTextAlpha;
  f32 mTextFadeTime;
  const wchar_t* mpText;
  u8 mEnabled;
  u8 pad_59[3];
  f32 mPosX;
  f32 mPosY;
  s32 mState;                              // 0: fixed position, 2: at the cursor
  s32 mMode;                               // prompt kind for state 0
};

#endif
