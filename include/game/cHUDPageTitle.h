// A HUD item with a sprite and a string that clears its hover each update.
#ifndef GAME_CHUDPAGETITLE_H
#define GAME_CHUDPAGETITLE_H

#include "game/cHUDTitleSpriteText.h"

extern const int kNoConfirmTextId;                  // the item number the constructor stores

class cHUDPageTitle : public cHUDTitleSpriteText {
public:
    cHUDPageTitle(int widgetId, int mode, int textId, bool shadow, sGUIColour colour) : cHUDTitleSpriteText(widgetId, mode, textId, shadow, colour) { mConfirmTextId = kNoConfirmTextId; }
    virtual void update();
};

#endif
