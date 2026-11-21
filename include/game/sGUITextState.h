// The state a text box widget and the scripted text hand to the text drawing: sGUIState with the
// text, the box size, the font and the justification behind it (stack locals).
#ifndef GAME_SGUITEXTSTATE_H
#define GAME_SGUITEXTSTATE_H

#include "game/sGUIState.h"
#include "game/cFxStringBuf.h"

struct sGUITextState : sGUIState {
    sGUITextState();
    ~sGUITextState() {}
  cFxStringBuf mText;
  sVec2 mSize;
  void* mpFont;                        // an entry of gFontTable
  int mJustify;                        // eGUIJustification: the last argument of textDrawInBox
};

#endif
