// A HUD component that fades in and out: the base of the HUD menu pages.
// The destructor and render are inline.
#ifndef GAME_CHUDMENUPAGE_H
#define GAME_CHUDMENUPAGE_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/net/cHUDComponent.h"
#include "game/net/sVec2.h"

class cHUD;

class cHUDMenuPage : public cHUDComponent {
public:
    cHUDMenuPage(int value, cHUD* hud);
    virtual ~cHUDMenuPage() {}
    virtual void render() {}
    virtual void update();                          // updatePage, then the fade timer
    virtual void show(s8 flag, bool feedback);
    virtual void hide(s8 flag, bool feedback);
    virtual bool isShown();                         // shown and the fade is over
    virtual bool isHidden();                        // hidden and the fade is over
#if BUILD_VERSION >= BW2_JP
    virtual int isListInactive();                   // JP: 0 (cHUDPausePage: the shown list's flag); the pause menu skips its page buttons while set
#endif
    virtual void updatePage() = 0;
    virtual void drawFrame(const sVec2* pos, f32 x, f32 y, int flag);

  u8 mShow;                            // 1 after show, 0 after hide
  int mpMenu;                          // the constructor's first argument
  f32 mFade;                           // seconds left of the fade (0.3 after show / hide), counted down by update
  u8 mSlideKind;                           // the flag argument of show / hide
  int mTitleTextId;                          // 0x86 from the constructor
};

extern "C" void hudDrawNineSpriteFrame(cHUD* hud, const sVec2* pos, const sVec2* size, int flag);

extern "C" {
void hudComponentUpdateSlidePosition(cHUDMenuPage* self);
void hudReduceFadeByFrameTime(cHUDMenuPage* self);
void slideValueClamp01(cHUDMenuPage*, f32* value);
}

#endif
