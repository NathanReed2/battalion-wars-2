// A font of gFontTable.mpFonts, drawn with textDrawInBox in cFont
#ifndef GAME_NET_SFONT_H
#define GAME_NET_SFONT_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/sHeapArena.h"
#if BUILD_VERSION >= BW2_JP
#endif

// The font's glyph tables: the glyph records, the number of glyph pages, the line gap
struct sFontData {
  u8 pad_000[0x14];
  u8* mpGlyphs;               // fontGetKerning: 8-byte glyph records, then 4-byte kerning pairs
  u8 pad_018[0x108];
  u32 mPageCount;             // textLayoutResetQueues clears that many buckets
  u8 pad_124[0xE];
  s16 mLineGap;               // textLayoutStartNextLine adds it to the pen y
};

// The first and last character of the font's range
struct sFontRange {
  u16 mFirst;
  u16 mBase;
};

struct sFont {
#if BUILD_VERSION >= BW2_JP
    // JP: cFontTable fills the empty font slots with copies of the first font, from the engine heap
    static void* operator new(unsigned long size) { return heapAlloc(size, 1, 10); }
    sFont(sFont& other);
#endif
  u8 mIsBitmap;                // take the other path when it is zero
  u8 pad_01[3];
  u32 mVersion;
  sFontData* mpData;           // copies it into the text layout (mpFontData)
  sFontRange* mpRange;
  u8* mpIndex;                 // the character -> glyph tables (page 0, then one per page)
  s16 mBaseline;
  s16 mHeight;                 // line height
  f32 mKernFactor;             // SetFontKernFactor
  f32 mScale;                  // set around the typed lines; SetFontLeadFactor
};

#endif
