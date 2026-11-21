// The text layout objects of the font code: a layout holds the font, the box the text goes in and the pen;
// sTextLayout queues the glyphs, sTextLayoutDirect draws them as it goes.
#ifndef GAME_STEXTLAYOUT_H
#define GAME_STEXTLAYOUT_H

#include "game/gtypes.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/net/sFont.h"

// The corners of a text box, in pixels: (left, top) and (right, bottom). Two pairs, so a copy is a block move.
struct sTextRect {
    sVec2 mMin;
    sVec2 mMax;
};

// One entry of the pen / colour stack (sTextStateStack)
struct sTextState {
  sVec2 mPen;
    union {
  sU8Color mColour;
  u32 mColourWord;          // the state copy moves the colour as one word
    };
};

// One queued glyph (sTextGlyphRecords); the records of one glyph page are chained from sTextGlyphPageHeads
struct sTextGlyph {
  sTextGlyph* mpNext;
  sTextState* mpState;
  const u8* mpGlyph;           // the first byte is the glyph page
  f32 mX;
  f32 mY;
  u8 mbFlushed;
};

// A text layout: the font and its data, the box and the pen position
struct sTextLayout {
  sFontData* mpFontData;       // the font's data
  sFont* mpFont;
  sTextRect mBox;
  s16 mWidth;                  // box width
  s16 mLayer;                  // draw layer
  s16 mLineStartX;
  s16 mPreviousGlyph;
  sVec2 mOffset;               // pen offset not yet added to the stack's top
  u8 mEscape;
  u8 mBreakPending;
};

// The same with the pen and colour in the object
struct sTextLayoutDirect {
  sFontData* mpFontData;
  sFont* mpFont;
  sTextRect mBox;
  sTextRect mBounds;           // grows with the text
  s16 mWidth;
  s16 mLineStartX;
  s16 mPreviousGlyph;
  u8 pad_2E[2];
  sVec2 mOffset;
  sVec2 mPen;
  sU8Color mColour;
};

#endif
