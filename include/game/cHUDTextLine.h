// A line of HUD text: the second base of the HUD items below
// (cHUDFramedText and its derived classes, after the pool item base). Five virtuals; the first two are
// inline defaults, the others are pure.
#ifndef GAME_CHUDTEXTLINE_H
#define GAME_CHUDTEXTLINE_H

#include "game/net/sVec2.h"
#include "game/sGUIState.h"
#include "game/version.h"

class cHUD;
class cHUDFramedText;

class cHUDTextLine {
public:
    cHUDTextLine(cHUD*, int, bool, sGUIColour);   // (hud, text id, shadow, colour)
    // getFramedText is overloaded (const first): hudMenuActOnSelection reads the const one's item, writes
    // through the other
    virtual const cHUDFramedText* getFramedText() const;   // (cHUDPauseMenu): 0
    virtual cHUDFramedText* getFramedText();              // (cHUDPauseMenu): the hoverable item (cHUDFramedText: itself), 0 for none
    virtual void draw() = 0;                    // the items' draw
    virtual void update() = 0;
    virtual bool updateHover() = 0;

#if BUILD_VERSION >= BW2_JP
    sVec2 drawText(sVec2 pos, int glyphSpacing = -100, int lineGap = -100);   // JP
#else
    sVec2 drawText(sVec2 pos);                  // draws the text centred on pos, returns the text's size
#endif

  int mTextId;                     // string table entry (cMissionData::getTextAux); -1: none
  sVec2 mPos;                      // where the text is drawn
  cHUD* mpHud;                     // the HUD whose layout holds the item's sprites
  f32 mAlpha;                      // 1 at construction; scales the alpha of everything drawn
  bool mDimmed;                    // frame drawn at half alpha; blocks the hover
  bool mHoverable;                 // 1 at construction; hover needs it
  bool mShadow;                    // text drawn with textDrawAligned instead of textDrawWide
  u8 pad_1B;
  sU8Color mColour;                // the text colour; its alpha is replaced by alpha * 255 when drawn
};

#endif
