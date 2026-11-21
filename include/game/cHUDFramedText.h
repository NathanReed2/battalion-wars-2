// A HUD item: a text line in a three-part frame. Primary base the
// pool item root, then cHUDTextLine. The overrides of cHUDTextLine's virtuals are declared in the table's order of
// direct entries (update, draw, updateHover, getFramedText const, getFramedText).
#ifndef GAME_CHUDFRAMEDTEXT_H
#define GAME_CHUDFRAMEDTEXT_H

#include "game/cPoolItem.h"
#include "game/cHUDTextLine.h"
#include "game/sGUIState.h"

extern sGUIColour kColourByteBlack;                 // the text shadow colour, the items' default colour

class cHUDFramedText : public cPoolItem, public cHUDTextLine {
public:
    cHUDFramedText(bool, sGUIColour = kColourByteBlack);    // (shadow, colour)
    virtual void update();                      // nothing
    virtual void draw();                        // the frame, then the text on it
    virtual bool updateHover();                 // hover = enabled and the cursor is in mBounds
    virtual const cHUDFramedText* getFramedText() const;  // returns this
    virtual cHUDFramedText* getFramedText();              // returns this

    void drawFrame(const int*, const int*);    // the frame of three sprites (left, middle, right); the second id set when hovered

  sGUIBounds mBounds;              // the area the item takes
  f32 mWidth;                      // 200 at construction: the width of the frame
  bool mHover;                     // the cursor is on the item
  int mConfirmTextId;                      // 11 at construction; the owners overwrite it, unread in cHUDFramedText
};

#endif
