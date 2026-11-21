// A fading HUD component: two items at the
// end, a clickable one and a sprite and string one.
#ifndef GAME_CHUDCONTROLLERSCREENPAGE_H
#define GAME_CHUDCONTROLLERSCREENPAGE_H

#include "game/cHUDMenuPage.h"
#include "game/cHUDClickableText.h"
#include "game/cHUDPageTitle.h"

class cSprite;
class cUnit;
class cHUDPopupBox;
struct sVec2;

class cHUDPauseMenu;

class cHUDControllerScreenPage : public cHUDMenuPage {
public:
    cHUDControllerScreenPage(int value, cHUD* hud);
    virtual ~cHUDControllerScreenPage();
    virtual void render();
    virtual void updatePage();                            // updates the two items while shown

  f32 mZoom;                          // 1.0 from the constructor
  f32 mZoomTarget;
  u8 mbZooming;
  u8 pad_49[3];
  sVec2 mPanOffset;
  sVec2 mPanTarget;
  u8 mbHighlight;
  u8 pad_5D[3];
  cHUDClickableText mItem60;                // built by the constructor; the destructor leaves them alone
  cHUDPageTitle mItemA8;

    cHUDPauseMenu* menu() { return reinterpret_cast<cHUDPauseMenu*>(mpMenu); }    // the constructor's first argument is the HUD's menu
    cHUDClickableText* item60() { return &mItem60; }
    cHUDPageTitle* itemA8() { return &mItemA8; }
};

extern "C" {
bool gameMatchesMultiplayerMode(const void*, int mode);
int hudGetControlLineTextId(const cHUDControllerScreenPage* self, u32 i);
void hudDrawBar(const sVec2* pos, f32 percent, cSprite* bar, f32 scale, cSprite* back, const u8* barColour, const u8* backColour, int viewScaled, int squeezed);  // (cHUDControllerScreenPage)
void hudDrawControlPictures(cHUDControllerScreenPage* self);
void hudDrawControlTexts(cHUDControllerScreenPage* self);
void hudDrawHealthAndAirBars(void*, const sVec2* pos, cUnit* unit, f32 scale, cSprite* bar, cSprite* back, int mode, int viewScaled);
void hudDrawStringTableText(cHUDControllerScreenPage* self, u32 id, sVec2* pos, int just, u8 highlight);
void hudListComponentClose(cHUDPopupBox* self);
void hudListComponentSetAlpha(cHUDPopupBox* self, f32 value);
void hudOffsetByHalfWidth(f32* out, cSprite* sprite, int mode, f32 scale);
}

#endif
