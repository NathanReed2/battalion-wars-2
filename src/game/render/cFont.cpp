// Engine set-up, the "Flat Decal" objects, the font and the text layout.
#include "game/engine_unit_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/sTextLayout.h"
#include "game/gamefile_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/sFreelistSlot.h"
#include "game/cFreelist.h"
#include "game/cGameFile.h"
#include "game/cFont.h"
#include "game/cFlatDecal.h"
#include "game/vsprintf.h"
#include "game/net/libc.h"
#include <stdio.h>
#include <string.h>
#include "game/net/cDiscErrorScreen.h"
#include "game/skinning_calls.h"
#include "game/sprite_calls.h"
#include "game/kuju_ps.h"
#include "game/sSprite.h"
#include "game/cMatrix4x4.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/sSpriteTextureRequest.h"
#include "game/cTextureGroup.h"
#include "game/boot_screens_calls.h"
#include "game/scalar_ops.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/sHeapArena.h"
#include "game/textureLayer.h"
#include "game/video.h"
#include <ctype.h>

extern cViewer* gCurrentView;          // the current view
extern u16 gSpriteFlagMask;                    // sprite flag mask (sSprite)
extern u32 gRetracesPerFrame;                    // frames per update
extern f32 gVideoFrameSeconds;                    // seconds per frame
extern u32 gFrameCounter;                    // frame counter
extern const f32 kS16MaxF;              // 32767 (cBezierDecal): the right edge of an unbounded box

// the larger of two s16
static inline s16 maxS16(s16 a, s16 b) {
    if (a > b) {
        b = a;
    }
    return b;
}

// the difference through its own inline
static inline f32 diffOf(f32 a, f32 b) {
    return a - b;
}

// min / max writing the kept operand's register (the if form keeps the result in place)
static inline f32 minfInPlace(f32 a, f32 b) {
    f32 d = diffOf(a, b);
    if (d >= 0.0f) {
        a = b;
    }
    return a;
}

static inline f32 maxfInPlace(f32 a, f32 b) {
    f32 d = diffOf(a, b);
    if (d >= 0.0f) {
        b = a;
    }
    return b;
}

extern "C" {
s32 textureGroupGetCount(void* group);
}

// queued glyph chains per glyph page, and the text buffer of the formatted calls
sTextGlyph* sTextGlyphPageHeads[16];
char gTextFormatBuffer[0x1388];

s32 kTextGlyphOffsetY = 2;
s32 kTextMultiByteGlyphSpacing = -1;
s32 gBitmapFontLineGapExtra = 1;
f32 sTextColourCodeBlend = 1.0f;

#if BUILD_VERSION < BW2_JP   // JP: one spacing for every glyph
s32 sTextGlyphSpacing = kTextMultiByteGlyphSpacing + 1;   // set by the static initialiser
#endif
sTextLayout* sCurrentTextLayout;                  // the current text layout
sTextState* sTextStateStack;                   // pen / colour stack
s32 sTextStateTop;                           // its top
s32 sTextLineStart;
s32 sTextAlignment;
u8 sTextPenAwaitsOffset;                            // the top's pen waits for the layout's offset
sTextGlyph* sTextGlyphRecords;                   // queued glyphs
s32 sTextGlyphRecordCount;                           // how many

void textAllocateBuffers() {
    sTextStateStack = (sTextState*)heapAlloc(0x2C00, gCurrentMemoryFrame, 4);
    memset(sTextStateStack, 0, 0x2C00);
    sTextGlyphRecords = (sTextGlyph*)heapAlloc(0x6000, gCurrentMemoryFrame, 4);
    memset(sTextGlyphRecords, 0, 0x6000);
}

cFont::cFont() {
    mpGlyphFile = 0;
    mpTextureGroup = 0;
    mpPageSprites = 0;
    mpData = 0;
    mArenaKey = 0;
    mpGlyphRecords = 0;
    mGlyphCount = 0;
    mpGlyphWidths = 0;
}

inline void cFont::operator delete(void* block) {
    heapReleaseNoop(block, sizeof(cFont), 1, 10);
}

cFont::~cFont() {
}

// a font from its open files: the glyph pages' texture group (table), then for a bitmap font its width bytes
// (file) and the 11 x 11 grid of 22-pixel glyph records per page, else the swapped .wdf glyph file and the end of its
// kerning pairs; one sprite per page (named after the font and the page), then the glyph cells and their maxima. The
// blocks come from the arena (key + 1 .. + 3) when a key is given, else from the heap
int fontLoad(cFont* font, int file, int table, int arena, int heap, int bitmap) {
    u32 cellIndex;
    u32 pageIndex;
    int inArena = 0;
    font->mArenaKey = arena;
    if (arena) {
        textureSetArenaKey(arena);
        inArena = 1;
    }
    font->mpTextureGroup = (cTextureGroup*)textureGroupLoadFromFile(table, getGameFile(table)->mName, inArena, heap);
    font->mIsBitmap = bitmap;
    if ((u8)bitmap) {
        font->mPageCount = textureGroupGetCount((void*)font->mpTextureGroup);
        u32 count = getGameFileSize(file);
        font->mGlyphCount = count;
        if (font->mArenaKey) {
            u32 scaledCount = count * 8;
            u8* block = (u8*)arenaPushBlock(font->mArenaKey + 1, scaledCount + count, 10);
            font->mpGlyphRecords = block;
            font->mpGlyphWidths = block + scaledCount;
            readGameFile(file, font->mpGlyphWidths, font->mGlyphCount);
        } else {
            font->mpGlyphRecords = (u8*)heapAlloc(count * 8, heap, 10);
            font->mpGlyphWidths = (u8*)readWholeGameFile(file, &font->mGlyphCount, heap);
        }
        u32 i;
        u8 page = 0;
        u8 row = 0;
        u8 column = 0;
        for (i = 0; i < font->mGlyphCount; i++) {
            u8* record = &font->mpGlyphRecords[i * 8];
            record[0] = page;
            record[2] = column * 22;
            record[3] = row * 22 + 1;
            record[4] = 0;
            record[5] = 0;
            record[6] = font->mpGlyphWidths[i];
            record[7] = 20;
            if (++column == 11) {
                row++;
                column = 0;
                if (row == 11) {
                    row = 0;
                    page++;
                }
            }
        }
        font->mCellCount = 1;
    } else {
        u32 key = font->mArenaKey ? font->mArenaKey + 1 : 0;
        u8* glyphs = (u8*)gameFileLoadAndSwap(file, &font->mFileSize, heap, key);
        font->mpGlyphFile = glyphs;
        font->mCellCount = *(u16*)(glyphs + 4);
        u8* range = glyphs + (font->mCellCount - 1) * 8;
        u8* last = glyphs + (*(u16*)(range + 0xA) + (*(u16*)(range + 0xC) - *(u16*)(range + 8))) * 8;
        u8* kerning = glyphs + 0x20 + (*(u16*)(last + 0x16) + last[0x14] - 1) * 8;
        kerning += (last[0x15] / 2 + last[0x15] % 2) * 8;
        font->mpKerning = kerning;
        font->mPageCount = *(u16*)(glyphs + 6);
    }
    if (font->mArenaKey) {
        font->mpPageSprites = (void**)arenaPushBlock(font->mArenaKey + 2, font->mPageCount * 4, 10);
    } else {
        font->mpPageSprites = (void**)heapAlloc(font->mPageCount * 4, heap, 10);
    }
    for (pageIndex = 0; pageIndex != font->mPageCount; pageIndex++) {
        char name[0x100];
        if (font->mIsBitmap) {
            sprintf(name, "%.10s%d", font->mName, pageIndex);
        } else {
            sprintf(name, "%s%d", font->mName, pageIndex);
        }
        sSpriteTextureRequest request;
        strncpy(request.mName, name, 16);
        request.mName2[0] = 0;
        request.mFlagsA = 0x1400;
        request.mFlagsB = 0x1400;
        void* sprite = spriteFreelistTake(0x4C);
        if (sprite) {
            sprite = spriteInitFromTextureRequest(sprite, &request, 0);
        }
        font->mpPageSprites[pageIndex] = sprite;
    }
    if (font->mArenaKey) {
        font->mpData = arenaPushBlock(font->mArenaKey + 3, font->mCellCount * 0x20, 10);
    } else {
        font->mpData = heapAlloc(font->mCellCount * 0x20, heap, 10);
    }
    font->mCellMax14 = font->mCellMax16 = -0x8000;
    for (cellIndex = 0; cellIndex != font->mCellCount; cellIndex++) {
        u8* cell = (u8*)font->mpData + cellIndex * 0x20;
        if (cell) {
            fontCellInit(cell, font, cellIndex, font->mIsBitmap);
        }
        font->mCellMax14 = maxS16(font->mCellMax14, *(s16*)((u8*)font->mpData + cellIndex * 0x20 + 0x14));
        font->mCellMax16 = maxS16(font->mCellMax16, *(s16*)((u8*)font->mpData + cellIndex * 0x20 + 0x16));
    }
    return 1;
}

int fontLoadFiles(cFont* font, const char* dir, const char* name, int a, int b, int c) {
    char path[0x100];
    int file;
    int table;
    int result = 0;
    strcpy(font->mName, name);
    if (c) {
        sprintf(path, "%s.wdf", font->mName);
    } else {
        sprintf(path, "%s0.fnc", font->mName);
    }
    file = openGameFile(dir, path, 1);
    if (file >= 0) {
        sprintf(path, "%s.btf", font->mName);
        table = openGameFile(dir, path, 1);
        if (table >= 0) {
            result = fontLoad(font, file, table, a, b, c);
            closeGameFile(table);
        }
        closeGameFile(file);
    }
    return result;
}

// gives back what fontLoad took: the glyph cells, the page sprites, the glyph files or records (one arena
// block each, else heap blocks of their sizes) and the texture group
void fontRelease(cFont* font) {
    if (font->mpData) {
        if (font->mArenaKey) {
            arenaPopBlock(font->mArenaKey + 3, 10);
        } else {
            heapReleaseNoop(font->mpData, font->mCellCount * 0x20, 1, 10);
        }
        font->mpData = 0;
    }
    if (font->mpPageSprites) {
        for (u32 i = 0; i < font->mPageCount; i++) {
            spriteDestruct((sSprite*)font->mpPageSprites[i], 1);
            font->mpPageSprites[i] = 0;
        }
        if (font->mArenaKey) {
            arenaPopBlock(font->mArenaKey + 2, 10);
        } else {
            heapReleaseNoop(font->mpPageSprites, font->mPageCount * 4, 1, 10);
        }
        font->mpPageSprites = 0;
    }
    if (font->mpGlyphFile || font->mpGlyphRecords) {
        if (font->mArenaKey) {
            arenaPopBlock(font->mArenaKey + 1, 10);
        } else {
            if (font->mpGlyphFile) {
                heapReleaseNoop(font->mpGlyphFile, font->mFileSize, 1, 10);
            }
            if (font->mpGlyphRecords) {
                heapReleaseNoop(font->mpGlyphRecords, font->mGlyphCount * 8, 1, 10);
            }
            if (font->mpGlyphWidths) {
                heapReleaseNoop(font->mpGlyphWidths, font->mGlyphCount, 1, 10);
            }
        }
    }
    font->mpGlyphWidths = 0;
    font->mpGlyphRecords = 0;
    font->mpGlyphFile = 0;
    if (font->mpTextureGroup) {
        delete font->mpTextureGroup;
        font->mpTextureGroup = 0;
    }
    font->mFileSize = 0;
    font->mpKerning = 0;
    font->mPageCount = 0;
    font->mCellCount = 0;
    font->mName[0] = 0;
}

// a glyph cell of a font (0x20 bytes, fontLoad makes mCellCount of them)
struct sFontCell {
  u8 mIsBitmap;
  u8 pad_01[3];
  u32 mIndex;
  cFont* mpFont;
  const u16* mpRange;              // first character, glyph base, end character
  const u8* mpKerning;
  s16 mWidth;                      // the glyphs' extent (bitmap fonts: the widest glyph)
  s16 mHeight;                     // (bitmap fonts: 22)
  f32 mScaleX;
  f32 mScaleY;
};

static inline s16 minS16(s16 a, s16 b) {
    if (a < b) {
        b = a;
    }
    return b;
}

// a glyph cell: a bitmap font's widest glyph and the grid height, else the extent of the glyph boxes of the
// cell's character range (the .wdf records 8 bytes from the range's glyphs, x / y as s8 plus u8 width / height)
// a glyph's 8-byte record: the range's base (range[1]) plus the character's offset from its first
static inline const u8* glyphRecordOf(const u8* data, const u16* range, u32 ch, u32 first) {
    return data + ((u16)ch + range[1] - first) * 8;
}
void fontCellInit(void* object, cFont* font, u32 index, u8 bitmap) {
    u32 end;
    const u16* range;
    u32 first;
    u32 ch;
    sFontCell* cell = (sFontCell*)object;
    cell->mIsBitmap = bitmap;
    cell->mIndex = index;
    cell->mpFont = font;
    cell->mScaleX = 1.0f;
    cell->mScaleY = 1.0f;
    if (cell->mIsBitmap) {
        cell->mpRange = 0;
        cell->mpKerning = 0;
        cell->mWidth = 0;
        for (u32 i = 0; i < cell->mpFont->mGlyphCount; i++) {
            cell->mWidth = maxS16(font->mpGlyphWidths[i], cell->mWidth);
        }
        cell->mHeight = 22;
    } else {
        range = (const u16*)(font->mpGlyphFile + index * 8 + 8);
        cell->mpRange = range;
        // past the 8-byte header and the offset table, at this cell's offset
        cell->mpKerning = font->mpKerning + 8 + (font->mCellCount - 1) * 4 + ((const u32*)font->mpKerning)[index + 1];
        s16 left = 0x7FFF;
        s16 right = -0x8000;
        s16 top = 0x7FFF;
        s16 bottom = -0x8000;
        first = range[0];
        end = range[2];
        for (ch = first; ch != end; ch++) {
            const u8* data = font->mpGlyphFile;
            const u8* box = &(data + 0x18)[*(const u16*)(glyphRecordOf(data, range, ch, first) + 0x16) * 8];
            u32 count = glyphRecordOf(data, range, ch, first)[0x14];
            for (u32 n = 0; n != count; n++) {
                left = minS16(left, (s8)box[4]);
                right = maxS16(right, (s8)box[4] + box[6]);
                top = minS16(top, (s8)box[5]);
                bottom = maxS16(bottom, (s8)box[5] + box[7]);
                box += 8;
            }
        }
        cell->mWidth = right - left;
        cell->mHeight = bottom - top;
    }
}

#if BUILD_VERSION >= BW2_JP
// JP: a copy of a font (cFontTable's derived slots)
sFont::sFont(sFont& other) {
    mIsBitmap = other.mIsBitmap;
    mVersion = other.mVersion;
    mpData = other.mpData;
    mpRange = other.mpRange;
    mpIndex = other.mpIndex;
    mBaseline = other.mBaseline;
    mHeight = other.mHeight;
    mKernFactor = other.mKernFactor;
    mScale = other.mScale;
}
#endif

u32 fontGetGlyphIndex(sFont* font, u32 ch) {
    if (ch < 0x20) {
        return ch;
    }
    u16* page;
    u32 high = (ch & 0xFF00) >> 8;
    if (high == 0) {
        page = (u16*)(font->mpIndex + 0x104);
    } else {
        page = (u16*)(font->mpIndex + (font->mpIndex[high + 4] - 1) * 0x200 + 0x104);
    }
    return page[ch & 0xFF];
}

// the pairs counted up to != count, from the glyph data's kerning table; the factor divided by 256
s16 fontGetKerning(sFont* font, u16 left, u16 right) {
    sFontRange* range = font->mpRange;
    u8* glyphs = font->mpData->mpGlyphs;
    u8* glyph = glyphs + (right + range->mBase - range->mFirst) * 8;
    if (left != 0 && right != 0) {
        u8* pair = (glyphs + 0x20) + (*(u16*)(glyph + 0x16) + glyph[0x14] - 1) * 8;
        for (u32 i = 0; i != glyph[0x15]; i++) {
            if (*(u16*)pair > left) {
                break;
            }
            if (*(u16*)pair == left) {
                return (s16)((f32)*(s16*)(pair + 2) * font->mKernFactor / 256.0f);
            }
            pair += 4;
        }
    }
    return 0;
}

// the glyph indices are u16; the factor divided by 256 as in fontGetKerning
void fontGetGlyphPenSpan(sFont* font, u16 left, u16 right, int bias, s16* outX, s16* outEnd) {
    sFontRange* range = font->mpRange;
    u8* glyphs = font->mpData->mpGlyphs;
    u8* glyph = glyphs + (right + range->mBase - range->mFirst) * 8;
    *outX = bias + fontGetKerning(font, left, right);
    s16 end = (s16)((f32)*(u32*)(glyph + 0x10) * font->mKernFactor / 256.0f + (f32)*outX);
    *outEnd = end + 1;
}

void textLayoutInit(sTextLayout* layout) {
    layout->mpFontData = 0;
    layout->mpFont = 0;
    sCurrentTextLayout = layout;
    layout->mBox.mMin.y = 0.0f;
    layout->mBox.mMin.x = 0.0f;
    f32 width = gScreenSize[0];
    layout->mBox.mMax.x = width;
    layout->mWidth = (s16)width;
    layout->mBox.mMax.y = gScreenSize[1];
    layout->mLayer = gDrawLayerCount;
    layout->mPreviousGlyph = 0;
    layout->mOffset.y = 0.0f;
    layout->mOffset.x = 0.0f;
    layout->mLineStartX = 0;
    layout->mEscape = 0;
    layout->mBreakPending = 0;
    sTextStateTop = 0;
    sTextLineStart = 0;
    sTextAlignment = 0;
}

sTextLayout* textLayoutDestruct(sTextLayout* layout, int doDelete) {
    if (layout) {
        sCurrentTextLayout = 0;
        if (doDelete > 0) {
            heapReleaseNoop(layout, sizeof(sTextLayout), 1, 10);
        }
    }
    return layout;
}

void textLayoutSetBox(sTextLayout* layout, const sTextRect* box) {
    layout->mBox = *box;
    layout->mWidth = (s16)(layout->mBox.mMax.x - layout->mBox.mMin.x);
}

void textLayoutResetPenState(sTextLayout* layout) {
    sTextStateStack->mPen.x = 0.0f;
    sTextStateStack->mPen.y = 0.0f;
    sTextStateStack->mColour.r = 255;
    sTextStateStack->mColour.g = 255;
    sTextStateStack->mColour.b = 255;
    sTextStateStack->mColour.a = 255;
    layout->mEscape = 0;
    layout->mBreakPending = 0;
}

// the sum of two 2-vectors by value (the sum is built in a stack temporary and copied out)
static inline sVec2 vec2Add(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

// the state copied whole: the pen a nested pair (a block move, two loads, two stores) and the colour one word
void textLayoutPushPenState(sTextLayout* layout) {
    if (sTextPenAwaitsOffset) {
        int top = sTextStateTop + 1;
        sTextStateTop = top;
        sTextStateStack[top] = sTextStateStack[top - 1];
        sVec2 moved = vec2Add(sTextStateStack[sTextStateTop - 1].mPen, layout->mOffset);
        sTextState* cur = &sTextStateStack[sTextStateTop];
        cur->mPen.x = moved.x;
        cur->mPen.y = moved.y;
        layout->mOffset.y = 0.0f;
        layout->mOffset.x = 0.0f;
        sTextPenAwaitsOffset = 0;
    }
}

void textLayoutSetPen(sTextLayout* layout, const sVec2* pen) {
    textLayoutPushPenState(layout);
    sTextState* state = &sTextStateStack[sTextStateTop];
    state->mPen.x = pen->x;
    state->mPen.y = pen->y;
}

// the next line: the pen state pushed, the line finished (textLayoutAlignLine), the pen back to the line start and down
// by the line height (bitmap fonts: the font data's line gap plus gBitmapFontLineGapExtra); the line starts at this state
void textLayoutNewLine(sTextLayout* layout) {
    textLayoutPushPenState(layout);
    layout->mBreakPending = 1;
    textLayoutAlignLine(layout, 0);
    sTextStateStack[sTextStateTop].mPen.x = (f32)layout->mLineStartX;
    if (layout->mpFont->mIsBitmap) {
#if BUILD_VERSION >= BW2_JP
        f32 scale = layout->mpFont->mScale;          // JP: the font's line gap scaled
        sTextStateStack[sTextStateTop].mPen.y += gBitmapFontLineGapExtra + (s16)layout->mpFontData->mLineGap * scale;
#else
        sTextStateStack[sTextStateTop].mPen.y += (f32)(gBitmapFontLineGapExtra + layout->mpFontData->mLineGap);
#endif
    } else {
        s16 height = (s16)(layout->mpFont->mHeight * layout->mpFont->mScale);
        sTextStateStack[sTextStateTop].mPen.y += height;
    }
    sTextLineStart = sTextStateTop;
    layout->mEscape = 0;
    layout->mBreakPending = 0;
}

void textLayoutSetColour(sTextLayout* layout, const sU8Color* colour) {
    textLayoutPushPenState(layout);
    sTextStateStack[sTextStateTop].mColour = *colour;
}

void textLayoutQueueGlyph(sTextLayout* layout, const u8* glyph) {
    sTextGlyph* record = &sTextGlyphRecords[sTextGlyphRecordCount++];
    record->mpState = &sTextStateStack[sTextStateTop];
    record->mpGlyph = glyph;
    record->mX = layout->mBox.mMin.x + layout->mOffset.x;
    record->mY = layout->mBox.mMin.y + layout->mOffset.y;
    record->mbFlushed = 0;
    record->mpNext = sTextGlyphPageHeads[*glyph];
    sTextGlyphPageHeads[*glyph] = record;
}

#if BUILD_VERSION >= BW2_JP
// JP: the width a two-byte bitmap character takes with the spacing (a one-byte one counts 1)
extern "C" u8 fontGetBitmapCharWidth(sFont* font, u32 ch) {
    u8 page = ch >> 8;
    if (page == 0) {
        return 1;
    }
    f32 kern = font->mKernFactor - 1.0f;
    s16 spacing = kTextMultiByteGlyphSpacing + kern;
    page -= 0xB0;
    u8 cell = (u8)ch - 0x40;
    u16 index = cell + page * 0x79;
    const u8* glyph = ((cFont*)font->mpData)->mpGlyphRecords + index * 8;
    return glyph[6] + spacing;
}
#endif

// queues a bitmap font's character: one byte (0x20-0x7F) or two (the high byte 0xB0 on, the low 0x40 on: page
// high - 0xB0, 0x79 glyphs a page); the pen moves on by the glyph's width plus the spacing (sTextGlyphSpacing for the first
// 0x80 glyphs, else kTextMultiByteGlyphSpacing)
void textLayoutQueueBitmapChar(sTextLayout* layout, u32 ch) {
    u8 page = ch >> 8;
#if BUILD_VERSION >= BW2_JP
    u8 cell = ch & 0xFF;     // JP: as textLayoutDirectDrawBitmapChar
#else
    u8 cell = ch;
#endif
    if (page == 0) {
        if (cell >= 0x20 && cell <= 0x7F) {
            cell -= 0x20;
        } else {
            return;
        }
    } else {
        page -= 0xB0;
        cell -= 0x40;
    }
    u16 index = cell + page * 0x79;
    const u8* glyph = ((cFont*)layout->mpFontData)->mpGlyphRecords + index * 8;
#if BUILD_VERSION >= BW2_JP
    f32 kern = layout->mpFont->mKernFactor - 1.0f;      // JP: one spacing for every glyph, with the kern factor
    s16 spacing = kTextMultiByteGlyphSpacing + kern;
#else
    s16 spacing = index < 0x80 ? sTextGlyphSpacing : kTextMultiByteGlyphSpacing;
#endif
    sTextGlyph* record = &sTextGlyphRecords[sTextGlyphRecordCount++];
    f32 gap = spacing;                      // converted and not used
    f32 width = glyph[6];
    record->mbFlushed = 0;
    record->mpState = &sTextStateStack[sTextStateTop];
    record->mpGlyph = glyph;
    record->mX = layout->mBox.mMin.x + layout->mOffset.x;
    record->mY = (f32)kTextGlyphOffsetY + (layout->mBox.mMin.y + layout->mOffset.y);
    record->mpNext = sTextGlyphPageHeads[page];
    sTextGlyphPageHeads[page] = record;
    s16 x = (f32)spacing + (layout->mOffset.x + (f32)glyph[6]);
    layout->mOffset.x = x;
    sTextPenAwaitsOffset = 1;
}

// lines up the pen states of the line (sTextLineStart up to the top) by the alignment sTextAlignment: 1 centred,
// 2 to the right, 3 justified (not at a forced break or the text's end), 4 justified; the line's width is the top's
// pen less the trailing space's advance (unless the line ends at a break)
void textLayoutAlignLine(sTextLayout* layout, int last) {
    if (last && layout->mpFont->mIsBitmap) {
        textLayoutPushPenState(layout);
    }
    f32 width = sTextStateStack[sTextStateTop].mPen.x;
    if (!layout->mBreakPending && !last) {
        int glyph = fontGetGlyphIndex(layout->mpFont, ' ');
        sFont* font = layout->mpFont;
        sFontRange* range = font->mpRange;
        u8* glyphs = font->mpData->mpGlyphs;
        const u8* record = glyphs + ((u16)glyph + range->mBase - range->mFirst) * 8;
        width -= (f32)((*(const u32*)(record + 0x10) >> 8) + 1);
    }
    switch (sTextAlignment) {
    case 0:
        break;
    case 1: {
        f32 shift = (f32)layout->mWidth - width;
        shift *= 0.5f;
        for (u32 i = sTextLineStart; i < sTextStateTop; i++) {
            sTextStateStack[i].mPen.x += shift;
        }
        break;
    }
    case 2: {
        f32 shift = (f32)layout->mWidth - width;
        for (u32 i = sTextLineStart; i < sTextStateTop; i++) {
            sTextStateStack[i].mPen.x += shift;
        }
        break;
    }
    case 3:
        if (last || layout->mBreakPending) {
            break;
        }
    case 4: {
        f32 spare = (f32)layout->mWidth - width;
        int gaps = sTextStateTop - sTextLineStart - 1;
        if (gaps > 0) {
            f32 step = spare / gaps;
            f32 shift = 0.0f;
            for (u32 i = sTextLineStart + 1; i < sTextStateTop; i++) {
                shift += step;
                sTextStateStack[i].mPen.x += shift;
            }
        }
        break;
    }
    }
}

// queues the parts of a glyph (index into the font's records) after the previous one (mPreviousGlyph, for the
// kerning); when it ends past the box's width the line is finished (textLayoutAlignLine) and the pen moves to the next line
void textLayoutQueueGlyphParts(sTextLayout* layout, u16 index) {
    sTextPenAwaitsOffset = 1;
    sFont* font = layout->mpFont;
    sFontRange* range = font->mpRange;
    u8* glyphs = font->mpData->mpGlyphs;
    const u8* glyph = glyphs + (index + range->mBase - range->mFirst) * 8;
    const u8* part = &(glyphs + 0x18)[*(const u16*)(glyph + 0x16) * 8];
    u32 count = glyph[0x14];
    s16 start;
    s16 end;
    fontGetGlyphPenSpan(layout->mpFont, layout->mPreviousGlyph, index, (s16)layout->mOffset.x, &start, &end);
    s16 width = layout->mWidth;
    if (end <= width && (f32)end + sTextStateStack[sTextStateTop].mPen.x > (f32)width) {
        textLayoutAlignLine(layout, 0);
        sTextStateStack[sTextStateTop].mPen.x = (f32)layout->mLineStartX;
        s16 height = (s16)(layout->mpFont->mHeight * layout->mpFont->mScale);
        sTextStateStack[sTextStateTop].mPen.y += height;
        sTextLineStart = sTextStateTop;
    }
    layout->mOffset.x = (f32)start;
    for (u32 i = 0; i != count; i++) {
        textLayoutQueueGlyph(layout, part);
        part += 8;
    }
    layout->mOffset.x = (f32)end;
}

// lays out one character: a new line (10), a forced break at the next character (13), the escape 0x5C (or
// 0xB07C) that turns 'n' (or 0xB08E) into a new line and is itself a space; the line is broken before any other
// character after a 13; a space (and the end, 0) pushes the pen state
void textLayoutLayOutChar(sTextLayout* layout, wchar_t ch) {
    switch (ch) {
    case 10:
        if (layout->mpFont->mIsBitmap) {
#if BUILD_VERSION >= BW2_JP
            textLayoutPushPenState(layout);             // JP: the line so far is kept, the new one starts at the left
            layout->mOffset.x = 0.0f;
            sTextStateStack[sTextStateTop].mPen.x = 0.0f;
            f32 scale = layout->mpFont->mScale;          // JP: the font's line gap scaled
            layout->mOffset.y += gBitmapFontLineGapExtra + (s16)layout->mpFontData->mLineGap * scale;
#else
            layout->mOffset.x = 0.0f;
            layout->mOffset.y += (f32)(gBitmapFontLineGapExtra + layout->mpFontData->mLineGap);
#endif
        } else if (layout->mBreakPending) {
            textLayoutNewLine(layout);
        }
        return;
    case 13:
        layout->mBreakPending = 1;
        return;
    case 0x5C:
    case 0xB07C:
        layout->mEscape = 1;
        ch = ' ';
        break;
    case 'n':
    case 0xB08E:
        if (layout->mEscape) {
            textLayoutNewLine(layout);
            return;
        }
        layout->mEscape = 0;
    default:
        if (layout->mBreakPending) {
            textLayoutNewLine(layout);
        }
        layout->mEscape = 0;
        break;
    }
    if (ch >= 0x20) {
        if (layout->mpFont->mIsBitmap) {
            textLayoutQueueBitmapChar(layout, ch);
        } else {
            int glyph = fontGetGlyphIndex(layout->mpFont, ch);
            textLayoutQueueGlyphParts(layout, glyph);
        }
    }
    if (ch == 0x20 || ch == 0) {
        textLayoutPushPenState(layout);
    }
}

void textLayoutLayOutWide(sTextLayout* layout, const wchar_t* text) {
    int length = 0;
    while (text[length] != 0) {
        length++;
    }
    if (length != 0) {
        textLayoutLayOutWideCount(layout, text, length);
    }
}

void textLayoutLayOutNarrow(sTextLayout* layout, const char* text) {
    int length = strlen(text);
    if (length != 0) {
        textLayoutLayOutNarrowCount(layout, text, length);
    }
}

// a wide character as the narrow one it stands for: 0xB0xx is xx - 0x20 (the full-width forms), others below 0x7F as
// they are, the rest 0
static inline char wideToNarrow(u16 ch) {
    if (ch >= 0xB000 && ch < 0xB100) {
        return (u8)ch - 0x20;
    }
    if (ch < 0x7F) {
        return ch;
    }
    return 0;
}

// whether the text starts with a colour code: the escape (0x5C or 0xB07C) and 'c' or 'C'
static inline int isWideColourCode(const wchar_t* text) {
    if ((int)text[0] != 0x5C && text[0] != 0xB07Cu) {
        return 0;
    }
    char code = wideToNarrow(text[1]);
    if (code == 'c' || code == 'C') {
        return 1;
    }
    return 0;
}

// the value of a hex digit, -1 for other characters
static inline int hexDigit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

// a colour from its four bytes
static inline void setU8Colour(sU8Color* colour, u8 r, u8 g, u8 b, u8 a) {
    colour->r = r;
    colour->g = g;
    colour->b = b;
    colour->a = a;
}

// the colour codes of a text: a name, a colour and whether it blends into the current colour
struct sColourCode {
    char mName[3];
    u8 r;
    u8 g;
    u8 b;
    u8 mBlend;
};

// 14 bytes, the padding to the next 8-byte object after them
const sColourCode gTextColourCodes[2] = {
    {{'E', 'B', 'L'}, 0x34, 0xBE, 0xED, 0},
    {{'B', 'F', 'L'}, 0x34, 0xBE, 0xED, 1},
};

int textApplyColourCode(const char* name, sU8Color* colour) {
    for (const sColourCode* code = gTextColourCodes; code != gTextColourCodes + 2; code++) {
        if (strncmp(code->mName, name, 3) == 0) {
            if (code->mBlend) {
                sU8Color target;
                setU8Colour(&target, code->r, code->g, code->b, colour->a);
                psBlendColourRgba(colour, &target, 1.0f - sTextColourCodeBlend);
            } else {
                colour->r = code->r;
                colour->g = code->g;
                colour->b = code->b;
            }
            return 1;
        }
    }
    return 0;
}

// lays out a wide text: the colour codes (5 characters, textParseWideColourCode) change the pen state's colour, the other
// characters go through textLayoutLayOutChar; the last four and the end are laid out as they are
// text is __restrict
void textLayoutLayOutWideCount(sTextLayout* layout, const wchar_t* __restrict text, u32 length) {
    while (length >= 5) {
        if (isWideColourCode(text)) {
            sU8Color colour = sTextStateStack[sTextStateTop].mColour;
            if (textParseWideColourCode(text, &colour)) {
                textLayoutPushPenState(layout);
                sTextStateStack[sTextStateTop].mColour = colour;
            }
            length -= 5;
            text += 5;
        } else {
            textLayoutLayOutChar(layout, *text);
            length--;
            text++;
        }
    }
    do {
        textLayoutLayOutChar(layout, *text);
    } while (*text++ != 0);
}

// the colour of a colour code (after the escape and 'c'): three hex digits, one for each of r / g / b (the
// digit in both nibbles), else a name of three letters (any case) that textApplyColourCode knows
int textParseWideColourCode(const wchar_t* code, sU8Color* colour) {
    const wchar_t* text = code + 2;
    int digits[3];
    int ok = 1;
    for (u32 i = 0; i < 3 && ok; i++) {
        int digit = hexDigit(wideToNarrow(text[i]));
        digits[i] = digit;
        ok = digit >= 0;
    }
    if (ok) {
        colour->r = digits[0] | digits[0] << 4;
        colour->g = digits[1] | digits[1] << 4;
        colour->b = digits[2] | digits[2] << 4;
    } else {
        char name[3];
        name[0] = toupper(wideToNarrow(text[0]));
        name[1] = toupper(wideToNarrow(text[1]));
        name[2] = toupper(wideToNarrow(text[2]));
        if (!textApplyColourCode(name, colour)) {
            return 0;
        }
    }
    return 1;
}

// whether the text starts with a colour code: the escape (0x5C or 0xB07C) and 'c' or 'C'
static inline int isColourCode(const char* text) {
    if (text[0] != 0x5C && text[0] != 0xB07C) {
        return 0;
    }
    if (text[1] == 'c' || text[1] == 'C') {
        return 1;
    }
    return 0;
}

// lays out a narrow text as textLayoutLayOutWideCount does a wide one (colour codes through textParseColourCode)
// text __restrict
void textLayoutLayOutNarrowCount(sTextLayout* layout, const char* __restrict text, u32 length) {
    while (length >= 5) {
        if (isColourCode(text)) {
            sU8Color colour = sTextStateStack[sTextStateTop].mColour;
            if (textParseColourCode(text, &colour)) {
                textLayoutPushPenState(layout);
                sTextStateStack[sTextStateTop].mColour = colour;
            }
            length -= 5;
            text += 5;
        } else {
            textLayoutLayOutChar(layout, *text);
            length--;
            text++;
        }
    }
    do {
        textLayoutLayOutChar(layout, *text);
    } while (*text++ != 0);
}

// the colour of a narrow colour code, as textParseWideColourCode does a wide one
int textParseColourCode(const char* code, sU8Color* colour) {
    const char* text = code + 2;
    int digits[3];
    int ok = 1;
    for (u32 i = 0; i < 3 && ok; i++) {
        int digit = hexDigit(text[i]);
        digits[i] = digit;
        ok = digit >= 0;
    }
    if (ok) {
        colour->r = digits[0] | digits[0] << 4;
        colour->g = digits[1] | digits[1] << 4;
        colour->b = digits[2] | digits[2] << 4;
    } else {
        char name[3];
        name[0] = toupper(text[0]);
        name[1] = toupper(text[1]);
        name[2] = toupper(text[2]);
        if (!textApplyColourCode(name, colour)) {
            return 0;
        }
    }
    return 1;
}

void textLayoutLayOutFormat(sTextLayout* layout, const char* format, va_list args) {
    vsprintf(gTextFormatBuffer, format, args);
    textLayoutLayOutNarrow(layout, gTextFormatBuffer);
}

// grows the box to take in the corners
static inline void growBounds(sTextRect* bounds, const sVec2& low, const sVec2& high) {
    bounds->mMin.x = minfInPlace(low.x, bounds->mMin.x);
    bounds->mMin.y = minfInPlace(low.y, bounds->mMin.y);
    bounds->mMax.x = maxfInPlace(bounds->mMax.x, high.x);
    bounds->mMax.y = maxfInPlace(bounds->mMax.y, high.y);
}

// grows the box to take in a queued glyph's box from its low corner (u8 width / height + 1, added as integers)
static inline void growBoundsByGlyphSize(sTextRect* bounds, const sVec2& low, const u8* glyph) {
    sVec2 high = low;
    high.x += (f32)(glyph[6] + 1);
    high.y += (f32)(glyph[7] + 1);
    growBounds(bounds, low, high);
}

// grows the box to take in one queued glyph's box: its s8 offset from the pen plus the record's position
static inline void growBoundsToGlyph(sTextRect* bounds, const sTextGlyph* record) {
    sVec2 low;
    low.x = (f32)*(const s8*)(record->mpGlyph + 4) + (record->mpState->mPen.x + record->mX);
    low.y = (f32)*(const s8*)(record->mpGlyph + 5) + (record->mpState->mPen.y + record->mY);
    growBoundsByGlyphSize(bounds, low, record->mpGlyph);
}

static inline void growBoundsToQueuedGlyph(sTextRect* bounds, const sTextGlyph* record) {
    growBoundsToGlyph(bounds, record);
}

// grows the box to the queued glyphs: each glyph's box (its s8 offset from the pen plus the record's
// position, u8 width / height + 1)
void textLayoutGrowBoundsToGlyphs(sTextLayout* __restrict layout, sTextRect* bounds) {
    u32 pages = layout->mpFontData->mPageCount;
    for (u32 page = 0; page != pages; page++) {
        for (sTextGlyph* record = sTextGlyphPageHeads[page]; record != 0; record = record->mpNext) {
            growBoundsToQueuedGlyph(bounds, record);
        }
    }
}

// a screen x on a wide screen: squeezed to 3 / 4 plus 80.0f
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        return scale * x + offset;
    }
    return x;
}

// the font's page count, held in a local
static inline u32 pageCountOf(const sTextLayout* layout) {
    u32 count = layout->mpFontData->mPageCount;
    return count;
}

// draws the queued glyphs page by page (the line finished first, textLayoutAlignLine): each glyph part a textured box
// at its corner, its texels from the glyph's u8 corner less half a texel; on a wide screen the x are squeezed to 3 / 4
// plus 80.0f; the alpha compare is set to (1, 8) and back
void textLayoutDrawQueued(sTextLayout* layout) {
    u8 func;
    u32 page;
    int mode;
    textLayoutAlignLine(layout, 1);
    draw2dBeginState();
    mode = gAlphaTestMode;
    func = gAlphaCompareReference;
    if (mode != 1 || func != 8) {
        gxSetAlphaCompareMode(1, 8);
    }
    u32 pages = pageCountOf(layout);
    for (page = 0; page != pages; page++) {
        sTextGlyph* record = sTextGlyphPageHeads[page];
        if (record != 0) {
            spriteBindWithTevColour3((sSprite*)((cFont*)layout->mpFontData)->mpPageSprites[page]);
            for (; record != 0; record = record->mpNext) {
                sVec2 low;
                low.x = (f32)*(const s8*)(record->mpGlyph + 4) + (record->mpState->mPen.x + record->mX);
                low.y = (f32)*(const s8*)(record->mpGlyph + 5) + (record->mpState->mPen.y + record->mY);
                sVec2 high = low;
                high.x += (f32)(record->mpGlyph[6] + 1);
                high.y += (f32)(record->mpGlyph[7] + 1);
                sVec2 uvLow;
                uvLow.x = (f32)record->mpGlyph[2] - 0.5f;
                uvLow.y = (f32)record->mpGlyph[3] - 0.5f;
                sVec2 uvHigh = uvLow;
                uvHigh.x += 1.0f + (f32)record->mpGlyph[6];
                uvHigh.y += 1.0f + (f32)record->mpGlyph[7];
                low.x = squeezeX(low.x);
                high.x = squeezeX(high.x);
                draw2dTexturedBoxFloatsInState(&low, &high, layout->mLayer, &uvLow, &uvHigh, &record->mpState->mColour);
            }
        }
    }
    textLayoutResetQueues(layout);
    if (mode != gAlphaTestMode || gAlphaCompareReference != func) {
        gxSetAlphaCompareMode(mode, func);
    }
    draw2dEndState();
}

void textLayoutResetQueues(sTextLayout* layout) {
    sTextStateTop = 0;
    sTextLineStart = 0;
    sTextPenAwaitsOffset = 0;
    sTextGlyphRecordCount = 0;
    memset(sTextGlyphPageHeads, 0, layout->mpFontData->mPageCount * 4);
}

void textLayoutDirectInit(sTextLayoutDirect* layout) {
    layout->mpFontData = 0;
    layout->mpFont = 0;
    layout->mBox.mMin.y = 0.0f;
    layout->mBox.mMin.x = 0.0f;
    f32 width = gScreenSize[0];
    layout->mBox.mMax.x = width;
    layout->mWidth = (s16)width;
    layout->mBox.mMax.y = gScreenSize[1];
    layout->mPreviousGlyph = 0;
    layout->mOffset.y = 0.0f;
    layout->mOffset.x = 0.0f;
    layout->mLineStartX = 0;
    layout->mBounds.mMin.y = 0.0f;
    layout->mBounds.mMin.x = 0.0f;
    layout->mBounds.mMax.y = 0.0f;
    layout->mBounds.mMax.x = 0.0f;
}

sTextLayoutDirect* textLayoutDirectDestruct(sTextLayoutDirect* layout, int doDelete) {
    if (layout && doDelete > 0) {
        heapReleaseNoop(layout, 0x2C, 1, 10);
    }
    return layout;
}

void textLayoutDirectSetBox(sTextLayoutDirect* layout, const sTextRect* box) {
    layout->mBox = *box;
    layout->mWidth = (s16)(layout->mBox.mMax.x - layout->mBox.mMin.x);
}

void textLayoutDirectResetPenState(sTextLayoutDirect* layout) {
    layout->mColour.r = 255;
    layout->mPen.x = 0.0f;
    layout->mPen.y = 0.0f;
    layout->mColour.g = 255;
    layout->mColour.b = 255;
    layout->mColour.a = 255;
}

// the pen moved by the offset, returned by value (its temporary takes the stack slot above the result's)
static inline sVec2 textLayoutDirectOffsetPen(const sTextLayoutDirect* layout) {
    sVec2 pen;
    pen.x = layout->mPen.x + layout->mOffset.x;
    pen.y = layout->mPen.y + layout->mOffset.y;
    return pen;
}

void textLayoutApplyOffset(sTextLayoutDirect* layout) {
    sVec2 moved = textLayoutDirectOffsetPen(layout);
    layout->mPen.x = moved.x;
    layout->mPen.y = moved.y;
    layout->mOffset.y = 0.0f;
    layout->mOffset.x = 0.0f;
}

void textLayoutDirectSetPen(sTextLayoutDirect* layout, const sVec2* pen) {
    textLayoutApplyOffset(layout);
    layout->mPen.x = pen->x;
    layout->mPen.y = pen->y;
}

void textLayoutStartNextLine(sTextLayoutDirect* layout) {
    textLayoutApplyOffset(layout);
    layout->mPen.x = (f32)layout->mLineStartX;
    if (layout->mpFont->mIsBitmap) {
#if BUILD_VERSION >= BW2_JP
        f32 scale = layout->mpFont->mScale;          // JP: the font's line gap scaled
        layout->mPen.y += gBitmapFontLineGapExtra + (s16)layout->mpFontData->mLineGap * scale;
#else
        layout->mPen.y += (f32)(gBitmapFontLineGapExtra + layout->mpFontData->mLineGap);
#endif
    } else {
        s16 height = (s16)(layout->mpFont->mHeight * layout->mpFont->mScale);
        layout->mPen.y += height;
    }
}

// growBounds to the part's box from its low corner (u8 width / height + 1)
static inline void growBoundsBySize(sTextRect* bounds, const sVec2& low, const u8* part) {
    sVec2 high = low;
    high.x += 1.0f + (f32)part[6];
    high.y += 1.0f + (f32)part[7];
    growBounds(bounds, low, high);
}

// grows the layout's bounds to a glyph part drawn at the pen: the part's low corner is its s8 offset from the origin (the
// box corner plus the layout's offset) plus the pen
static inline void growBoundsToPartAtPen(sTextLayoutDirect* layout, const u8* part) {
    sVec2 origin;
    origin.x = layout->mBox.mMin.x + layout->mOffset.x;
    origin.y = layout->mBox.mMin.y + layout->mOffset.y;
    sVec2 low;
    low.x = (f32)*(const s8*)(part + 4) + (layout->mPen.x + origin.x);
    low.y = (f32)*(const s8*)(part + 5) + (layout->mPen.y + origin.y);
    growBoundsBySize(&layout->mBounds, low, part);
}

static inline void growBoundsToPart(sTextLayoutDirect* layout, const u8* part) {
    growBoundsToPartAtPen(layout, part);
}

void textLayoutDirectGrowBoundsToPart(sTextLayoutDirect* layout, const u8* part) {
    growBoundsToPart(layout, part);
}

// draws a bitmap font's character at the pen as textLayoutQueueBitmapChar queues it (the same pages and spacing); a glyph that
// ends past the box's width starts a new line first
void textLayoutDirectDrawBitmapChar(sTextLayoutDirect* layout, u32 ch) {
    u8 page = ch >> 8;
    u8 cell = ch & 0xFF;
    if (page == 0) {
        if (cell >= 0x20 && cell <= 0x7F) {
            cell -= 0x20;
        } else {
            return;
        }
    } else {
        page -= 0xB0;
        cell -= 0x40;
    }
    u16 index = cell + page * 0x79;
    const u8* glyph = ((cFont*)layout->mpFontData)->mpGlyphRecords + index * 8;
#if BUILD_VERSION >= BW2_JP
    f32 kern = layout->mpFont->mKernFactor - 1.0f;      // JP: one spacing for every glyph, with the kern factor
    s16 spacing = kTextMultiByteGlyphSpacing + kern;
#else
    s16 spacing = index < 0x80 ? sTextGlyphSpacing : kTextMultiByteGlyphSpacing;
#endif
    s16 end = (f32)spacing + (layout->mOffset.x + (f32)glyph[6]);
    s16 width = layout->mWidth;
    if (end <= width && layout->mPen.x + (f32)end > (f32)width) {
        layout->mPen.x = 0.0f;
#if BUILD_VERSION >= BW2_JP
        f32 scale = layout->mpFont->mScale;          // JP: the font's line gap scaled
        layout->mPen.y += gBitmapFontLineGapExtra + (s16)layout->mpFontData->mLineGap * scale;
#else
        layout->mPen.y += (f32)(gBitmapFontLineGapExtra + layout->mpFontData->mLineGap);
#endif
    }
    growBoundsToPart(layout, glyph);
    layout->mOffset.x = end;
}

// draws the parts of a glyph (index into the font's records) after the previous one (mPreviousGlyph, for the kerning)
// as textLayoutQueueGlyphParts queues them; a glyph that ends past the box's width starts a new line first
void textLayoutDirectDrawGlyph(sTextLayoutDirect* layout, u16 index) {
    sFont* font = layout->mpFont;
    u8* glyphs = font->mpData->mpGlyphs;
    const u8* glyph = glyphs + (index + font->mpRange->mBase - font->mpRange->mFirst) * 8;
    const u8* part = &(glyphs + 0x18)[*(const u16*)(glyph + 0x16) * 8];
    u32 count = glyph[0x14];
    s16 start;
    s16 end;
    fontGetGlyphPenSpan(font, layout->mPreviousGlyph, index, (s16)layout->mOffset.x, &start, &end);
    if (end <= layout->mWidth && layout->mPen.x + (f32)end > (f32)layout->mWidth) {
        layout->mPen.x = 0.0f;
        s16 height = (s16)(layout->mpFont->mHeight * layout->mpFont->mScale);
        layout->mPen.y += height;
    }
    layout->mOffset.x = (f32)start;
    for (u32 i = 0; i != count; i++) {
        textLayoutDirectGrowBoundsToPart(layout, part);
        part += 8;
    }
    layout->mOffset.x = (f32)end;
}

void textLayoutDirectLayOutChar(sTextLayoutDirect* layout, u32 ch) {
    switch (ch) {
    case 13:
        break;
    case 10:
        if (layout->mpFont->mIsBitmap) {
            layout->mOffset.x = 0.0f;
#if BUILD_VERSION >= BW2_JP
            f32 scale = layout->mpFont->mScale;          // JP: the font's line gap scaled
            layout->mOffset.y += gBitmapFontLineGapExtra + (s16)layout->mpFontData->mLineGap * scale;
#else
            layout->mOffset.y += (f32)(gBitmapFontLineGapExtra + layout->mpFontData->mLineGap);
#endif
        } else {
            textLayoutStartNextLine(layout);
        }
        break;
    }
    if (ch >= 0x20) {
        if (layout->mpFont->mIsBitmap) {
            textLayoutDirectDrawBitmapChar(layout, ch);
        } else {
            int glyph = fontGetGlyphIndex(layout->mpFont, ch);
            textLayoutDirectDrawGlyph(layout, (u16)glyph);
        }
    }
    if (ch == 0x20 || ch == 0) {
        textLayoutApplyOffset(layout);
    }
}

void textLayoutDirectLayOutWide(sTextLayoutDirect* layout, const wchar_t* text) {
    int length = 0;
    while (text[length] != 0) {
        length++;
    }
    if (length != 0) {
        textLayoutDirectLayOutWideCount(layout, text, length);
    }
}

// lays out a wide text directly as textLayoutLayOutWideCount queues one (the colour codes set the layout's colour)
// text is __restrict
void textLayoutDirectLayOutWideCount(sTextLayoutDirect* layout, const wchar_t* __restrict text, u32 length) {
    while (length >= 5) {
        if (isWideColourCode(text)) {
            textParseWideColourCode(text, &layout->mColour);
            length -= 5;
            text += 5;
        } else {
            textLayoutDirectLayOutChar(layout, *text);
            length--;
            text++;
        }
    }
    do {
        textLayoutDirectLayOutChar(layout, *text);
    } while (*text++ != 0);
}

// the layout's bounds
void textLayoutDirectGetBounds(const sTextLayoutDirect* layout, sTextRect* bounds) {
    *bounds = layout->mBounds;
}

void textLayoutDirectEnd(sTextLayoutDirect*) {
}

void textSetColourCodeBlend(f32 value) {
    sTextColourCodeBlend = value;
}

// pos points to const; the width in a local, as textDrawWide
void textDrawAligned(void* font, const wchar_t* text, const sVec2* pos, sU8Color* colour, sU8Color*, int mode, int order) {
    sVec2 at = *pos;
    switch (mode) {
    case 2: {
        s16 width = textMeasureWidth(font, text);
        at.x -= (f32)width;
        break;
    }
    case 1: {
        u32 width = textMeasureWidth(font, text);
        at.x -= (f32)(s16)(width >> 1);
        break;
    }
    }
    textDrawWide(font, text, &at, colour, 0, order, 0);
}

// the newline case clears the escape flag first and stores it as the line's end
int textSplitLines(wchar_t* text, s32* starts, int) {
    int escape = 0;
    int lines = 1;
    int slot = 1;
    int i = 0;
    starts[0] = 0;
    while (*text != 0) {
        switch (*text) {
        case '\n':
            escape = 0;
            starts[slot++] = i + 1;
            *text = escape;
            lines++;
            break;
        case '\r':
            *text = ' ';
            escape = 0;
            break;
        case '\\':
            *text = ' ';
            escape = 1;
            break;
        case 'n':
            if (escape) {
                starts[slot++] = i + 1;
                lines++;
                *text = 0;
            }
            escape = 0;
            break;
        default:
            escape = 0;
            break;
        }
        text++;
        i++;
    }
    return lines;
}

void textDrawNarrow(void* font, const char* text, sVec2* pos, sU8Color* colour, int a, int order, int b) {
    wchar_t wide[0x200];
    wchar_t* out = wide;
    while (*text != 0) {
        *out = (u8)*text;
        text++;
        out++;
    }
    *out = 0;
    textDrawWide(font, wide, pos, colour, a, order, b);
}

// draws a wide text at pos (mode 1 centred, 2 right-aligned, bit 10 with a black outline); a text of several
// lines (textSplitLines) is drawn line by line, each the font's scaled height below the last
void textDrawWide(void* font, const wchar_t* text, const sVec2* pos, sU8Color* colour, int mode, int order, int line) {
    if (line == 0) {
        wchar_t buffer[0x200];
        s32 starts[0x40];
        const wchar_t* in = text;
        wchar_t* out = buffer;
        int length = 0;
        while (*in != 0) {
            *out = *in;
            in++;
            out++;
            length++;
        }
        buffer[length] = 0;
        u32 lines = textSplitLines(buffer, starts, 0x40);
        if (lines > 1) {
            sVec2 at = *pos;
            s32* start = starts;
            sFont* f = (sFont*)font;
            for (u32 i = 0; i < lines; i++) {
                textDrawWide(font, buffer + *start, &at, colour, mode, order, 1);
                s16 height = (s16)(f->mHeight * f->mScale);
                at.y += (f32)height;
                start++;
            }
            return;
        }
    }
    sVec2 at = *pos;
    if ((mode >> 10) & 1) {
        sU8Color black;
        black.r = 0;
        black.g = 0;
        black.b = 0;
        black.a = 0xFF;
        textDrawAligned(font, text, pos, colour, &black, mode, order);
        return;
    }
    switch (mode) {
    case 2: {
        s16 width = textMeasureWidth(font, text);
        at.x -= (f32)width;
        break;
    }
    case 1: {
        u32 width = textMeasureWidth(font, text);
        at.x -= (f32)(s16)(width >> 1);
        break;
    }
    }
    sTextLayout layout;
    textLayoutInit(&layout);
    sTextRect box = layout.mBox;
    box.mMax.x = kS16MaxF;
    textLayoutSetBox(&layout, &box);
    layout.mLayer = order;
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    textLayoutResetPenState(&layout);
    textLayoutSetPen(&layout, &at);
    textLayoutSetColour(&layout, colour);
    textLayoutLayOutWide(&layout, text);
    textLayoutDrawQueued(&layout);
    textLayoutDestruct(&layout, -1);
}

// draws a wide text with an outline: the outline colour at the four diagonal offsets, then the text; mode 1
// centres it on pos up to the right edge, 2 right-aligns it
void textDrawWideOutlined(void* font, const wchar_t* text, sVec2* pos, int right, sU8Color* colour, sU8Color* outline, int mode,
                 int layer) {
    sVec2 at = *pos;
    switch (mode) {
    case 2: {
        s16 width = textMeasureWidth(font, text);
        at.x -= (f32)width;
        break;
    }
    case 1: {
        s16 width = textMeasureWidth(font, text);
        s16 room = (s16)((f32)right - pos->x);
        room = room * 2;
        if (room < width) {
            width = room;
        }
        at.x -= (f32)(width / 2);
        break;
    }
    }
    for (s16 dx = -1; dx < 2; dx += 2) {
        for (s16 dy = -1; dy < 2; dy += 2) {
            sVec2 offset = at;
            offset.x += (f32)dx;
            offset.y += (f32)dy;
            textDrawWideUpToEdge(font, text, &offset, right + dx, outline, 0, layer);
        }
    }
    textDrawWideUpToEdge(font, text, &at, right, colour, 0, layer);
}

// draws a wide text in the box from pos (whole pixels) to the right edge; bit 10 of the mode draws it outlined
// in black
void textDrawWideUpToEdge(void* font, const wchar_t* text, sVec2* pos, int right, sU8Color* colour, int mode, int layer) {
    if ((mode >> 10) & 1) {
        sU8Color black;
        black.r = 0;
        black.g = 0;
        black.b = 0;
        black.a = 0xFF;
        textDrawWideOutlined(font, text, pos, right, colour, &black, mode, layer);
        return;
    }
    sTextLayout layout;
    textLayoutInit(&layout);
    sTextRect box = layout.mBox;
    box.mMin.x = (f32)(s16)pos->x;
    box.mMin.y = (f32)(s16)pos->y;
    box.mMax.x = (f32)(s16)right;
    textLayoutSetBox(&layout, &box);
    layout.mLayer = layer;
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    textLayoutResetPenState(&layout);
    textLayoutSetColour(&layout, colour);
    textLayoutLayOutWide(&layout, text);
    textLayoutDrawQueued(&layout);
    textLayoutDestruct(&layout, -1);
}

// draws a wide text in a box with a one-pixel outline: the outline colour at the four diagonal offsets, then
// the text
void textDrawInBoxOutlined(sFont* font, const wchar_t* text, const sVec2* pos, const sVec2* size, const sVec2* offset,
                 const u8* colour, const u8* outline, s32 layer, int flag) {
    for (s16 dx = -1; dx < 2; dx += 2) {
        for (s16 dy = -1; dy < 2; dy += 2) {
            sVec2 at = *pos;
            sVec2 to = *size;
            sVec2 pen = *offset;
            at.x += (f32)dx;
            at.y += (f32)dy;
            to.x += (f32)dx;
            to.y += (f32)dy;
            pen.x += (f32)dx;
            pen.y += (f32)dy;
            textDrawInBox(font, text, &at, &to, &pen, outline, layer, flag);
        }
    }
    textDrawInBox(font, text, pos, size, offset, colour, layer, flag);
}

void textDrawInBox(void* font, const wchar_t* text, const sVec2* pos, const sVec2* size, const sVec2* offset,
                 const u8* colour, u32 layer, int flag) {
    sTextLayout layout;
    textLayoutInit(&layout);
    sTextRect box = layout.mBox;
    box.mMin.x = pos->x;
    box.mMin.y = pos->y;
    box.mMax.x = size->x;
    box.mMax.y = size->y;
    textLayoutSetBox(&layout, &box);
    layout.mLayer = layer;
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    sTextAlignment = flag;
    textLayoutResetPenState(&layout);
    textLayoutSetColour(&layout, (const sU8Color*)colour);
    textLayoutSetPen(&layout, offset);
    textLayoutLayOutWide(&layout, text);
    textLayoutDrawQueued(&layout);
    textLayoutDestruct(&layout, -1);
}

// draws a formatted narrow text at pos in the box up to x 32767
void textDrawNarrowFormatted(void* font, const f32* pos, const u8* colour, const char* format, ...) {
    sTextLayout layout;
    textLayoutInit(&layout);
    sTextRect box = layout.mBox;
    va_list args;
    box.mMax.x = kS16MaxF;
    textLayoutSetBox(&layout, &box);
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    textLayoutResetPenState(&layout);
    textLayoutSetPen(&layout, (const sVec2*)pos);
    textLayoutSetColour(&layout, (const sU8Color*)colour);
    va_start(args, format);
    textLayoutLayOutFormat(&layout, format, args);
    textLayoutDrawQueued(&layout);
    textLayoutDestruct(&layout, -1);
}

// the pen origin of the measured text (whole pixels)
struct sTextOrigin {
    s16 x;
    s16 y;
};
extern const sTextOrigin kTextPenOrigin = {0, 0};

static inline sVec2 vec2(s16 x, s16 y) {
    sVec2 v;
    v.x = x;
    v.y = y;
    return v;
}

// the width of a wide text in pixels (laid out without drawing in a box of 32767 x 32767)
u32 textMeasureWidth(void* font, const wchar_t* text) {
    sTextLayoutDirect layout;
    textLayoutDirectInit(&layout);
    sTextRect box;
    box.mMin.y = 0.0f;
    box.mMin.x = 0.0f;
    box.mMax.y = kS16MaxF;
    box.mMax.x = kS16MaxF;
    textLayoutDirectSetBox(&layout, &box);
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    textLayoutDirectResetPenState(&layout);
    sVec2 pen = vec2(kTextPenOrigin.x, kTextPenOrigin.y);
    textLayoutDirectSetPen(&layout, &pen);
    textLayoutDirectLayOutWide(&layout, text);
    box.mMin.y = 0.0f;
    box.mMin.x = 0.0f;
    box.mMax.y = 0.0f;
    box.mMax.x = 0.0f;
    textLayoutDirectGetBounds(&layout, &box);
    textLayoutDirectEnd(&layout);
    u32 width = box.mMax.x - box.mMin.x;
    textLayoutDirectDestruct(&layout, -1);
    return width;
}

// the height of a wide text laid out in the box from topLeft to bottomRight (whole pixels)
int textMeasureWideHeight(void* font, const sVec2* topLeft, const sVec2* bottomRight, const wchar_t* text) {
    sTextLayoutDirect layout;
    textLayoutDirectInit(&layout);
    sVec2 pen = {0.0f, 0.0f};
    sTextRect box = layout.mBox;
    box.mMin.x = pen.x;
    box.mMin.y = pen.y;
    box.mMax.x = (f32)(s16)(bottomRight->x - topLeft->x);
    box.mMax.y = (f32)(s16)(bottomRight->y - topLeft->y);
    textLayoutDirectSetBox(&layout, &box);
    layout.mpFont = (sFont*)font;
    layout.mpFontData = ((sFont*)font)->mpData;
    textLayoutDirectResetPenState(&layout);
    textLayoutDirectSetPen(&layout, &pen);
    textLayoutDirectLayOutWide(&layout, text);
    box.mMin.y = 0.0f;
    box.mMin.x = 0.0f;
    box.mMax.y = 0.0f;
    box.mMax.x = 0.0f;
    textLayoutDirectGetBounds(&layout, &box);
    textLayoutDirectEnd(&layout);
    u32 height = box.mMax.y - box.mMin.y;
    textLayoutDirectDestruct(&layout, -1);
    return height;
}

u32 fontGetScaledHeight(void* font) {
    return (s16)(((sFont*)font)->mHeight * ((sFont*)font)->mScale);
}

