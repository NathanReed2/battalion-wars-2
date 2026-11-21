// A clickable HUD item.
#ifndef GAME_CHUDCLICKABLETEXT_H
#define GAME_CHUDCLICKABLETEXT_H

#include "game/cHUDFramedText.h"

class cHUDClickableText : public cHUDFramedText {
public:
    inline cHUDClickableText(bool shadow, sGUIColour colour);
    virtual void update();                      // hover feedback; opens the pause menu page 2 on the 0xFA7 button over the item or the 0xFA8 button anywhere
};

#endif
