// A HUD item with a sprite beside its text.
#ifndef GAME_CHUDSPRITETEXT_H
#define GAME_CHUDSPRITETEXT_H

#include "game/cHUDFramedText.h"

class cHUDSpriteText : public cHUDFramedText {
public:
    cHUDSpriteText(int, int, bool, sGUIColour = kColourByteBlack);     // (widget id, mode, shadow, colour)
    virtual ~cHUDSpriteText() {}                  // inline, so the owners of the items do not call it
    virtual void draw();                        // by mode, the frame and the text, or the text and the sprite

    void drawSpriteBeside(f32);                 // the text left (side -1) or right (side 1) of the sprite
    void drawSprite();                          // the sprite at the text's position

  int mWidgetId;                   // the sprite in the HUD's layout (cHUD::getWidget)
  int mMode;                       // 0-3: where the sprite sits
};

#endif
