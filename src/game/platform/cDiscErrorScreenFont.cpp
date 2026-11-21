// The disc-error screen's font drawing.
#include "game/net/cDiscErrorScreen.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/sVoice.h"
#include "game/sVoiceSlot.h"
#include "game/sAxChannel.h"
#include "game/sSampleBank.h"
#include "game/sDspHeader.h"
#include "game/cSample.h"
#include "game/cBlockAllocator.h"
#include "game/cMatrix4x4.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cCompoundFileLoader.h"
#include "game/gamefile_calls.h"
#include "game/net/libc.h"
#include "game/net/placement_new.h"
#include "game/kuju_ps.h"
#include "game/gx_fifo.h"
#include "game/cViewer.h"
#include "game/sUV16.h"
#include "revolution/GX.h"
#include "game/sGraphicsState.h"
#include "game/sLanguageText.h"
#include "game/msl_math_calls.h"
#include "game/gxTevCache.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "revolution/GX.h"
#include "revolution/AI.h"
#include "revolution/AX.h"
#include "revolution/DVD.h"
#include "revolution/MTX.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/sHeapArena.h"
#include "game/engine_core_calls.h"
#include "game/camera_fade_calls.h"
#include "game/texture_layer_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/wiimoteSpeaker.h"
#include "game/soundEngine.h"
#include "game/net/cBackgroundThread.h"
#include "game/drawState.h"
#include "game/sSprite.h"
#include "game/cAnimatedModel.h"
#include "game/cShoreGrids.h"
#include "game/engineConstants.h"
#include "game/textureLayer.h"
#include "game/video.h"

// SDK functions this unit uses that the SDK headers do not declare.
struct OSFontHeader;
// The OS font header as far as the game reads it (OSFontHeader of revolution/OS/OSFont.h; the name is the SDK's) and the GX
// texture object.
struct sFontHeader {
  u16 type;
  u16 firstChar;
  u16 lastChar;
  u16 invalidChar;
  u16 ascent;
  u16 descent;
  u16 width;
  u16 leading;
  u16 cellWidth;
  u16 cellHeight;
  u32 sheetSize;
  u16 sheetFormat;
  u16 sheetNumCol;
  u16 sheetNumRow;
  u16 sheetWidth;
  u16 sheetHeight;
  u16 widthTableOfs;
  u32 sheetImageOfs;
  u32 sheetFullSize;
  u8 c0;
  u8 c1;
  u8 c2;
  u8 c3;
};

extern "C" {
void OSReport(const char*, ...);
// AX / MIX functions the SDK headers do not declare.
void MIXInitChannel(AXVPB* vpb, u32 mode, int input, int auxA, int auxB, int auxC, int pan, int span, int fader);
void MIXUpdateSettings();
int stricmp(const char* a, const char* b);
char* strrchr(const char* string, int c);
double log10(double x);
int strnicmp(const char* a, const char* b, int length);
char* strstr(const char* haystack, const char* needle);
int printf(const char* format, ...);
void MIXInit();
void MIXSetPan(AXVPB* vpb, int pan);
void MIXSetSPan(AXVPB* vpb, int span);
void AXSetVoiceAdpcm(AXVPB* vpb, const AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* vpb, const AXPBADPCMLOOP* loop);
}

// Functions of other files.
extern "C" {
// called by delete[] (soundBankDestruct)
void __destroy_new_array3(void* array, void (*destructor)(void*, int), void (*deleteArray)(void*), int);
void MIXReleaseChannel(AXVPB* vpb);
void MIXSetFader(AXVPB* vpb, int volume);
void MIXSetSoundMode(u32 mode);
void discIconInitTexObj(cDiscErrorScreen*);
}

extern f32 gScreenSize[];
extern u8 kColourByteBlack[4];                      // the clear colour
extern s32 gDrawLayerCount;                        // number of draw layers
extern GXRenderModeObj* gRenderMode;               // the render mode in use

extern f32 gScreenSizeCopy[];                      // [1]: the font's vertical position (the screen's first value)
extern s32 gCurrentMemoryFrame;                        // heap of the level being set up (1 or 2)
extern u32 gFrameCounter;
extern f32 gVideoFrameSeconds;
extern u32 gRetracesPerFrame;

GXTexObj gDiscErrorTexObjs[4];                       // the four messages of the disc-error screen, drawn once and saved as textures

static inline sFontHeader* fontOf(cDiscErrorScreen* screen) {
    return (sFontHeader*)screen->mpFontData;
}

extern "C" {

// draws one glyph: the screen rectangle from left / top, the texture rectangle from texLeft / texTop
void screenDrawFontGlyph(cDiscErrorScreen* screen, int left, int top, int texLeft, int texTop) {
    s16 x;
    s16 right;
    f32 layer = (f32)(u32)(gDrawLayerCount - 1);
    sFontHeader* font = (sFontHeader*)screen->mpFontData;
    x = left;
    s16 y = top;
    s16 bottom;
    s16 u;
    u = texLeft;
    right = x + font->cellWidth;
    s16 uRight;
    s16 v;
    bottom = y + font->cellHeight;
    uRight = texLeft + font->cellWidth;
    s16 vBottom = texTop + font->cellHeight;
    v = texTop;
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    gGxFifo.f = (f32)x;
    gGxFifo.f = (f32)y;
    gGxFifo.f = layer;
    gGxFifo.ui = 0xFFFFFFFF;
    gGxFifo.f = (f32)u;
    gGxFifo.f = (f32)v;
    gGxFifo.f = (f32)right;
    gGxFifo.f = (f32)y;
    gGxFifo.f = layer;
    gGxFifo.ui = 0xFFFFFFFF;
    gGxFifo.f = (f32)uRight;
    gGxFifo.f = (f32)v;
    gGxFifo.f = (f32)right;
    gGxFifo.f = (f32)bottom;
    gGxFifo.f = layer;
    gGxFifo.ui = 0xFFFFFFFF;
    gGxFifo.f = (f32)uRight;
    gGxFifo.f = (f32)vBottom;
    gGxFifo.f = (f32)x;
    gGxFifo.f = (f32)bottom;
    gGxFifo.f = layer;
    gGxFifo.ui = 0xFFFFFFFF;
    gGxFifo.f = (f32)u;
    gGxFifo.f = (f32)vBottom;
}

void screenLoadFontSheet(cDiscErrorScreen* screen, void* image) {
    GXTexObj texObj;
    f32 matrix[3][4];
    GXInitTexObj(&texObj, image, fontOf(screen)->sheetWidth, fontOf(screen)->sheetHeight, (GXTexFmt)(fontOf(screen)->sheetFormat), GX_CLAMP, GX_CLAMP, 0);
    GXInitTexObjLOD(&texObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, 0, 0, GX_ANISO_1);
    GXLoadTexObj(&texObj, GX_TEXMAP0);
    PSMTXScale(matrix, 1.0f / (f32)fontOf(screen)->sheetWidth, 1.0f / (f32)fontOf(screen)->sheetHeight, 1.0f);
    GXLoadTexMtxImm(matrix, 0x1E, GX_MTX_2x4);
    if (gGraphicsState.mNumIndStages) {
        gGraphicsState.mNumIndStages = 0;
        GXSetNumIndStages(0);
    }
    if (gGraphicsState.mNumTexGens != 1) {
        gGraphicsState.mNumTexGens = 1;
        GXSetNumTexGens(1);
    }
    if (gGraphicsState.mTexCoordGen[0] != 0x01F43C41) {
        gGraphicsState.mTexCoordGen[0] = 0x01F43C41;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x1E, 0, 0x7D);
    }
}

int osFontMeasureLine(const char* text) {
    int total = 0;
    while (*text != 0 && *text != '\n') {
        u32 width = 0;
        text = OSGetFontWidth(text, &width);
        total += width;
    }
    return total;
}

u32 screenDrawCentredText(cDiscErrorScreen* screen, int x, int y, const char* text) {
    u32 lineWidth = 0x280 - x * 2;
    u32 cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
    int lineY = 0;
    while (*(const u16*)text != 0) {
        if (*(const u16*)text == 0x0D0A) {
            text += 2;
            cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
            lineY += fontOf(screen)->cellHeight;
            continue;
        }
        u32 texX;
        u32 texY;
        u32 glyphWidth;
        void* texture;
        text = OSGetFontTexture(text, &texture, &texX, &texY, &glyphWidth);
        screenLoadFontSheet(screen, texture);
        if (cursor + glyphWidth >= lineWidth - x) {
            cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
            lineY += fontOf(screen)->cellHeight;
        }
        screenDrawFontGlyph(screen, x + cursor, y + lineY, texX, texY);
        cursor += glyphWidth;
    }
    return cursor;
}

u32 screenDrawCentredTextOneByte(cDiscErrorScreen* screen, int x, int y, const char* text) {
    u32 lineWidth = 0x280 - x * 2;
    u32 cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
    int lineY = 0;
    while (*(const u8*)text != 0) {
        if (*(const u8*)text == 0x0A) {
            text += 1;
            cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
            lineY += fontOf(screen)->cellHeight;
            continue;
        }
        u32 texX;
        u32 texY;
        u32 glyphWidth;
        void* texture;
        text = OSGetFontTexture(text, &texture, &texX, &texY, &glyphWidth);
        screenLoadFontSheet(screen, texture);
        if (cursor + glyphWidth >= lineWidth - x) {
            cursor = (lineWidth - osFontMeasureLine(text)) >> 1;
            lineY += fontOf(screen)->cellHeight;
        }
        screenDrawFontGlyph(screen, x + cursor, y + lineY, texX, texY);
        cursor += glyphWidth;
    }
    return cursor;
}

void screenDrawMessageTexture(cDiscErrorScreen*, int which, int shade) {
    textureLoadDummyInSlot(0);
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(1);
    tevStageSetInputsForMode(0, 0);
    GXLoadTexObj(&gDiscErrorTexObjs[which], GX_TEXMAP0);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_8_8);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_8_8);
    s16 topLeft[2];
    s16 bottomRight[2];
    sUV16 uvOrigin;
    sUV16 uvSize;
    sU8Color colour;
    uvOrigin.u = 0;
    uvOrigin.v = 0;
    uvSize.u = 1;
    uvSize.v = 1;
    colour.r = 255;
    colour.g = 255;
    colour.b = 255;
    colour.a = 255;
    screenGetCorners(topLeft, bottomRight);
    setTevColorIn(15, 12, 15, 15);
    setTevAlphaIn(7, 7, 7, 5);
    draw2dTexturedBoxS16(topLeft, bottomRight, (u16)(gDrawLayerCount - 1), &uvOrigin, &uvSize, &colour);
    screenGetCorners(topLeft, bottomRight);
    bottomRight[1] = shade + 0x80;
    topLeft[1] = shade;
    setTevColorIn(15, 8, 12, 15);
    setTevAlphaIn(7, 7, 7, 5);
    draw2dTexturedBoxS16(topLeft, bottomRight, (u16)(gDrawLayerCount - 1), &uvOrigin, &uvSize, &colour);
    textureClearBoundSlots();
    spriteResetDrawState();
}

void screenDrawDriveStatusPicture(cDiscErrorScreen* screen, s32 status) {
    int shade = ((u32)gScreenSizeCopy[1] - 0x80) >> 1;
    switch (status) {
    case -1:
        screenDrawMessageTexture(screen, 3, shade);
        break;
    case 4:
    case 6:
        screenDrawMessageTexture(screen, 1, shade);
        break;
    case 5:
        screenDrawMessageTexture(screen, 0, shade);
        break;
    case 11:
        screenDrawMessageTexture(screen, 2, shade);
        break;
    }
}

void screenRenderMessageTextures(cDiscErrorScreen* screen) {
    int top;
    GXTexObj* texObj;
    u32 j;
    u32 first;
    u32 i;
    cViewer* view;
    u32 bufferSize;
    int message;
    DVDSetAutoFatalMessaging(0);
    sVec2 size;
    size.x = gScreenSize[0];
    size.y = gScreenSize[1];
    view = new cViewer(&size, &kVec2Zero);
    for (i = 0; i < 3; i++) {
        profilerStartFrame(1.0f);
        frameBegin();
        viewMakeCurrent(view);
        viewSetClearColour(view, kColourByteBlack);
        viewClearCurrent(view);
        frameDrawFinish();
        frameEnd();
        VISetBlack(1);
    }
    bufferSize = GXGetTexBufferSize(0x280, 0x80, 0, 0, 0);
    for (first = 0; first < 4; first += 2) {
        profilerStartFrame(1.0f);
        frameBegin();
        viewMakeCurrent(view);
        viewSetClearColour(view, kColourByteBlack);
        for (u32 part = 0; part < 2; part++) {
            textureLoadDummyInSlot(0);
            tevSetUpSingleStage();
            drawStateSetDepthUpdate(0);
            drawStateSetDepthTest(0);
            drawStateSetBlendMode(1);
            tevStageSetInputsForMode(0, 0);
            draw2dBeginState();
            const sLanguageText* text = screen->getLanguageText();
            message = first + part;
            top = part * 0x80;
            const char* line;
            switch (message) {
            case 0:
            default:
                line = text->mMessages[3];
                break;
            case 1:
                line = text->mMessages[2];
                break;
            case 2:
                line = text->mMessages[5];
                break;
            case 3:
                line = text->mMessages[1];
                break;
            }
            if (text->mFontEncoding == 0) {
                screenDrawCentredTextOneByte(screen, 0, top, line);
            } else {
                screenDrawCentredText(screen, 0, top, line);
            }
            draw2dEndState();
            textureClearBoundSlots();
            spriteResetDrawState();
            gxSetTexMatrixOffsetPair(&kVec2Zero.x, &kVec2Zero.x, 1.0f);
            gxResetToDefaultDrawState();
            heapAlignTop(0x20, gCurrentMemoryFrame, 4);
            void* buffer = heapAlloc(bufferSize, gCurrentMemoryFrame, 4);
            texObj = &gDiscErrorTexObjs[message];
            GXInitTexObj(texObj, buffer, 0x280, 0x80, GX_TF_I4, GX_CLAMP, GX_CLAMP, 0);
            DCStoreRange(texObj, 0x20);
            GXSetCopyFilter(0, 0, 0, 0);
            GXSetTexCopySrc(0, (u16)top, 0x280, 0x80);
            GXSetTexCopyDst(0x280, 0x80, GX_CTF_R4, 0);
            GXCopyTex(buffer, 0);
        }
        GXRenderModeObj* mode = gRenderMode;
        GXSetCopyFilter(mode->aa, mode->sample_pattern, 1, mode->vfilter);
        viewClearCurrent(view);
        frameDrawFinish();
        frameEnd();
    }
    GXPixModeSync();
    GXInvalidateTexAll();
    gxWaitForDrawDone();
    for (j = 0; j < 3; j++) {
        profilerStartFrame(1.0f);
        frameBegin();
        viewMakeCurrent(view);
        viewSetClearColour(view, kColourByteBlack);
        viewClearCurrent(view);
        frameDrawFinish();
        frameEnd();
    }
    VISetBlack(0);
    delete view;
}

// empty
void screenFontLoaded(cDiscErrorScreen*) {}

void screenInitFont(cDiscErrorScreen* screen) {
    u32 size;
    if ((u16)OSGetFontEncode() == 1) {
        size = 0x120F00;
        OSReport("init sjis font\n");
    } else {
        size = 0x20120;
        OSReport("init ascii font\n");
    }
    void* buffer = arenaPushBlock(0x12345678, size + 0x40, 10);
    screen->mpFontData = (void*)(((u32)buffer + 31) & ~31);
    OSInitFont((OSFontHeader*)screen->mpFontData);
    screenFontLoaded(screen);
    discIconInitTexObj(screen);
    screenRenderMessageTextures(screen);
    arenaPopBlock(0x12345678, 10);
}

int discErrorScreenStartUp() {
    return 0;
}

}

const char* gBuildNameString;                       // the build name and number (main sets them)
const char* gBuildNumberString;
