// Font resource of the game's fonts: the file names are built from mName.
#ifndef GAME_CFONT_H
#define GAME_CFONT_H

#include "game/gtypes.h"
#include "MSL/internal/va_list.h"

struct sTextLayout;
struct sTextLayoutDirect;
struct sTextRect;

struct sFont;

struct sU8Color;
struct sVec2;

class cTextureGroup;

class cFont {
public:
    cFont();
    ~cFont();

    static void operator delete(void* block);   // inline in cFont: the destructor calls the heap release directly

  u8* mpGlyphWidths;                    // bitmap fonts: one width byte per glyph
  u32 mGlyphCount;                    // bitmap fonts: the glyph count (the .fnc file's size)
  u8* mpGlyphRecords;                    // bitmap fonts: 8-byte glyph records built from the 11 x 11 page grid
  u8 mIsBitmap;                   // the last argument of fontLoadFiles
  u8 pad_00D[3];
  u32 mFileSize;                  // the size of the .wdf glyph file
  u8* mpGlyphFile;                    // the .wdf glyph file (gameFileLoadAndSwap): 8-byte records, then kerning pairs
  u8* mpKerning;                  // past the last glyph's kerning pairs
  char mName[0x100];
  cTextureGroup* mpTextureGroup;          // the texture group of the glyph pages (textureGroupLoadFromFile)
  u32 mPageCount;                 // glyph pages: one sprite each
  void** mpPageSprites;                 // the page sprites
  u32 mCellCount;                 // glyph cells
  void* mpData;
  s16 mCellMax14;                 // the largest of the cells' two s16 values (from -0x8000)
  s16 mCellMax16;
  u32 mArenaKey;                    // arena key (0: the heap); the blocks are pushed with key + 1 .. + 3
};

extern "C" {
int fontLoadFiles(cFont* font, const char* dir, const char* name, int a, int b, int c); // 0 when a file is missing
void fontRelease(cFont* font);
u32 fontGetScaledHeight(void* font);
u32 textMeasureWidth(void* font, const wchar_t* text);
void textDrawAligned(void* font, const wchar_t* text, const sVec2* pos, sU8Color* colour, sU8Color*, int mode, int order);
void textDrawWide(void* font, const wchar_t* text, const sVec2* pos, sU8Color* colour, int mode, int order, int line);
void textDrawWideOutlined(void* font, const wchar_t* text, sVec2* pos, int right, sU8Color* colour, sU8Color* outline, int mode, int layer);
void fontCellInit(void* object, cFont* font, u32 index, u8 bitmap);
int textMeasureWideHeight(void* font, const sVec2* topLeft, const sVec2* bottomRight, const wchar_t* text);  // the text's height in the box
void textDrawNarrowFormatted(void* font, const f32* pos, const u8* colour, const char* format, ...);
void textDrawInBox(void* font, const wchar_t* text, const sVec2* pos, const sVec2* size, const sVec2* offset, const u8* colour, u32 layer, int flag);  // JP's message box
void textDrawInBoxOutlined(sFont* font, const wchar_t* text, const sVec2* pos, const sVec2* size, const sVec2* offset, const u8* colour, const u8* outline, s32 layer, int flag);  // text with a one-pixel outline (four textDrawInBox draws)
int fontLoad(cFont* font, int file, int table, int arena, int heap, int bitmap);
int textApplyColourCode(const char* name, sU8Color* colour);
int textParseColourCode(const char* code, sU8Color* colour);
int textParseWideColourCode(const wchar_t* code, sU8Color* colour);
int textSplitLines(wchar_t* text, s32* starts, int);  // text, line starts, their count (unread)
s16 fontGetKerning(sFont* font, u16 left, u16 right);
sTextLayoutDirect* textLayoutDirectDestruct(sTextLayoutDirect* layout, int doDelete);
u32 fontGetGlyphIndex(sFont* font, u32 ch);
void textLayoutDirectEnd(sTextLayoutDirect*);
void fontGetGlyphPenSpan(sFont* font, u16 left, u16 right, int bias, s16* outX, s16* outEnd);
// the engine's own functions that it calls before it defines them
void textAllocateBuffers();
void textDrawWideUpToEdge(void* font, const wchar_t* text, sVec2* pos, int right, sU8Color* colour, int mode, int layer);
void textLayoutAlignLine(sTextLayout* layout, int last);
void textLayoutApplyOffset(sTextLayoutDirect* layout);
void textLayoutDirectDrawBitmapChar(sTextLayoutDirect* layout, u32 ch);
void textLayoutDirectDrawGlyph(sTextLayoutDirect* layout, u16 index);
void textLayoutDirectGetBounds(const sTextLayoutDirect* layout, sTextRect* bounds);
void textLayoutDirectGrowBoundsToPart(sTextLayoutDirect* layout, const u8* part);
void textLayoutDirectInit(sTextLayoutDirect* layout);
void textLayoutDirectLayOutChar(sTextLayoutDirect* layout, u32 ch);
void textLayoutDirectLayOutWide(sTextLayoutDirect* layout, const wchar_t* text);
void textLayoutDirectLayOutWideCount(sTextLayoutDirect* layout, const wchar_t* __restrict text, u32 length);
void textLayoutDirectResetPenState(sTextLayoutDirect* layout);
void textLayoutDirectSetBox(sTextLayoutDirect* layout, const sTextRect* box);
void textLayoutDirectSetPen(sTextLayoutDirect* layout, const sVec2* pen);
void textLayoutDrawQueued(sTextLayout* layout);
void textLayoutLayOutChar(sTextLayout* layout, wchar_t ch);
void textLayoutLayOutFormat(sTextLayout* layout, const char* format, va_list args);
void textLayoutLayOutNarrow(sTextLayout* layout, const char* text);
void textLayoutLayOutNarrowCount(sTextLayout* layout, const char* __restrict text, u32 length);
void textLayoutLayOutWideCount(sTextLayout* layout, const wchar_t* __restrict text, u32 length);
void textLayoutNewLine(sTextLayout* layout);
void textLayoutPushPenState(sTextLayout* layout);
void textLayoutQueueBitmapChar(sTextLayout* layout, u32 ch);
void textLayoutQueueGlyph(sTextLayout* layout, const u8* glyph);
void textLayoutQueueGlyphParts(sTextLayout* layout, u16 index);
void textLayoutStartNextLine(sTextLayoutDirect* layout);
void textSetColourCodeBlend(f32 value);
sTextLayout* textLayoutDestruct(sTextLayout* layout, int doDelete);
void textLayoutGrowBoundsToGlyphs(sTextLayout* __restrict layout, sTextRect* bounds);
void textLayoutInit(sTextLayout* layout);
void textLayoutLayOutWide(sTextLayout* layout, const wchar_t* text);
void textLayoutResetPenState(sTextLayout* layout);
void textLayoutResetQueues(sTextLayout* layout);
void textLayoutSetBox(sTextLayout* layout, const sTextRect* box);
void textLayoutSetColour(sTextLayout* layout, const sU8Color* colour);
void textLayoutSetPen(sTextLayout* layout, const sVec2* pen);
// the engine's own functions that it calls before it defines them
void textDrawNarrow(void* font, const char* text, sVec2* pos, sU8Color* colour, int a, int order, int b);
}

#endif
