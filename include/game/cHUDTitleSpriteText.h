// A HUD item with a sprite and a string.
#ifndef GAME_CHUDTITLESPRITETEXT_H
#define GAME_CHUDTITLESPRITETEXT_H

#include "game/cHUDSpriteText.h"

class cHUDTitleSpriteText : public cHUDSpriteText {
public:
    cHUDTitleSpriteText(int, int, int, bool, sGUIColour);    // (widget id, mode, text id, shadow, colour)
    virtual void draw();                            // the text and the sprite, and the area they take
};

#endif
