// The video code: the frame buffer ring, the render mode and the video mode switches, the frame overlays.
#include "game/version.h"
#include "game/engine_core_calls.h"
#include "game/fastcast.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/cPolynode.h"
#include "game/cLog.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/sFreelistSlot.h"
#include "game/sLockedCache.h"
#include "game/sNodeTagQuery.h"
#include "revolution/GX.h"
#include "game/sU8Color.h"
#include "game/net/gcnConsoleReset.h"
#include "revolution/OS.h"
#include "game/tree_walks.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/skinning_calls.h"
#include "game/sprite_calls.h"
#include "game/net/libc.h"
#include "game/cCompoundFileLoader.h"
#include "game/cMatrix4x4.h"
#include "game/kuju_ps.h"
#include "game/sGraphicsState.h"
#include "revolution/MTX.h"
#include "game/sMeshVertices.h"
#include "game/sprite_unit_calls.h"
#include "game/cViewer.h"
#include "game/fastSqrt.h"

extern u32 gFrameCounter;                // frame counter
extern s32 gDrawLayerCount;                // number of draw layers
#include "game/net/sVec2.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/msl_math_calls.h"
#include "game/drawState.h"
#include "game/video.h"
#include "game/cShoreGrids.h"
#include "game/net/cBackgroundThread.h"
#include "game/textureLayer.h"
#include "game/cTextureCopy.h"

extern cViewer* gCurrentView;          // the view being drawn
extern volatile u16 gDrawSyncToken;         // the next draw sync token (cTextureCopy)
extern volatile u16 gLastDrawSync;           // the last draw sync token (cTextureCopy)

// the SDK render modes GXFrameBuf.h does not declare
extern GXRenderModeObj GXNtsc480ProgSoft;
extern GXRenderModeObj GXMpal480ProgSoft;
extern GXRenderModeObj GXEurgb60Hz480ProgSoft;

GXRenderModeObj gRenderModePal574 = {4,   640, 480, 574, 40, 0, 640, 574, 1, 0, 0,
                            {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
                            {8, 8, 10, 12, 10, 8, 8}};

struct sVideoStaticBlock {
    u8 mData[0x1318];
    sVideoStaticBlock() {}
};
sVideoStaticBlock gVideoStaticBlock;

struct sFrameMark {
    void* mpFrame;
    void* mpBreak;
};
sFrameMark gFrameMarks[3];
f32 gScreenSize[4];                        // the screen: 640 x 480, then two more floats
f32 gScreenSizeCopy[4];                        // a copy of it
GXRenderModeObj gRenderModeInUse;               // the render mode in use (gRenderMode points here)
GXTexObj gFalloffTexObj;                      // the 16 x 16 falloff
GXTexObj gHalfFrameTexObj;

u32 gGxFifoSize = 0x80000;                 // the GX FIFO's size
u8 sVideoBlackUntilFirstFlip = 1;
f32 gVideoFrameSeconds = 0.016666668f;
u32 gRetracesPerFrame = 2;
s32 sVideoScreenFilterMode = 1;
f32 gCopyFilterScale = 1.0f;                    // the copy filter's scale
u8 kFrameOverlayLevelMax = 0x96;
u8 gFrameCopyEnabled = 1;
u8 gScreenEffectMode = 1;
u8 sNoRetraceWait = 1;

u8 sVideoProgressiveAvailable;
u8 gVersionDisplayOn;
u8 sVideoModeOptionsArg;
u8 sVideoModeChoiceOffered;
u8 sVideoWideScreen;
u32 sRetracesSinceFlip;
u8* sGxFifoBuffer;                           // the GX FIFO (0x40-aligned)
GXFifoObj* sGxFifoObj;
void* sFrameBufferA;                         // the two frame buffers
void* sFrameBufferB;
// volatile: videoPreRetraceCallback and videoAdvancePendingBreakPoint (the VI retrace callbacks) change the frame queue
// below while videoEndFrame and gxWaitForDrawDone wait on it
void* volatile sCopyFrameBuffer;                // the frame buffer the first copy goes to
void* volatile sShownFrameBuffer;                // the one on screen
volatile s32 sBreakQueueHead;
volatile u32 sBreakQueueTail;
volatile s32 sDrawSyncQueueTail;
volatile s32 sDrawSyncQueueHead;
u8 sBreakPointEnabled;
volatile u8 sFrameReadyToFlip;
u8 sBreakAdvanceDeferred;
u8 sFlippedSinceBreakCheck;
u16 sFrameDrawSyncTokens[4];
OSThreadQueue sFrameQueueWaiters;
volatile u8 gVideoIs60Hz;
s32 sVideoFrameModeShown;
s32 sVideoFrameModeDrawn;
s32 sVideoFrameModeRequested;
s32 sVideoStartMode;
u8 sVideoSettingsDirty;
s32 gDrawLayerCount;                           // the number of draw layers (read by the sprite and script units)
u32 sFrameCounter;                            // cleared by
GXRenderModeObj* gRenderMode;
s16 sViewOrigin[2];
s16 sPictureOffset[2];
u32 sStartupNonInterlaced;                           // the render mode's first bit (interlaced) at start-up
u8 gEuRgb60Mode;
u8 gProgressiveScanMode;
u8 kFrameOverlayLevelMin;
u32 sHalfFrameCopyFrame;
const u8* sCopyVerticalFilter;
u8* sFalloffTexels;                           // its texels
void* sHalfFrameTexture;
u32 sOverlayLevel;
u32 gFlatDecalGroup;                                // the group of the next Flat Decal (cFlatDecal, cBezierDecal)

extern "C" {
u16 GXReadDrawSync(void);
}

extern "C" {

int videoIsProgressiveScanSet() {
    u8 mode = SCGetProgressiveMode();
    return mode == 1;
}

// the settings are never changed here
int videoFlushSettingsIfRequested(int, int flush) {
    if (flush) {
        SCFlush();
    }
    return 0;
}

int videoIsEuRgb60Set() {
    u8 mode = SCGetEuRgb60Mode();
    return mode == 1;
}

int videoFlushEuRgb60SettingsIfRequested(int, int flush) {
    if (flush) {
        SCFlush();
    }
    return 0;
}

void videoSetRetracesPerFrame(int value) {
    if (gRetracesPerFrame != value) {
        gRetracesPerFrame = value;
        sVideoSettingsDirty = 1;
    }
}

// empty
void videoStartUpStub() {
}

void videoAdvanceBreakPoint() {
    s32 next = (sBreakQueueHead + 1) % 3;
    if (next == sBreakQueueTail) {
        GXDisableBreakPt();
        sBreakPointEnabled = 0;
    } else {
        GXEnableBreakPt(gFrameMarks[next].mpBreak);
    }
    sBreakQueueHead = next;
    OSWakeupThread(&sFrameQueueWaiters);
    sFrameReadyToFlip = 1;
}

void videoAdvanceBreakPointIfNotOnScreen() {
    if (gFrameMarks[sBreakQueueHead].mpFrame != sShownFrameBuffer) {
        videoAdvanceBreakPoint();
    } else {
        sBreakAdvanceDeferred = 1;
    }
}

void videoPreRetraceCallback() {
    sRetracesSinceFlip++;
    s16 token = sFrameDrawSyncTokens[sDrawSyncQueueHead];
    if (sFrameReadyToFlip) {
        if (gxHasDrawSyncPassed((u16)token)) {
            if (sRetracesSinceFlip >= gRetracesPerFrame) {
                void* frame = sFrameBufferA;
                sRetracesSinceFlip = 0;
                if (sShownFrameBuffer == frame) {
                    frame = sFrameBufferB;
                }
                sShownFrameBuffer = frame;
                VISetNextFrameBuffer(sShownFrameBuffer);
                if (sVideoBlackUntilFirstFlip) {
                    VISetBlack(0);
                    sVideoBlackUntilFirstFlip = 0;
                }
                VIFlush();
                sDrawSyncQueueHead = (sDrawSyncQueueHead + 1) % 3;
                sFrameReadyToFlip = 0;
                sFlippedSinceBreakCheck = 1;
            }
        }
    }
}

void videoAdvancePendingBreakPoint() {
    if (sBreakAdvanceDeferred && sFlippedSinceBreakCheck) {
        videoAdvanceBreakPoint();
        sBreakAdvanceDeferred = 0;
    }
    sFlippedSinceBreakCheck = 0;
}

// the seconds per frame: 60 Hz progressive, else 50 Hz
static inline f32 videoFrameTimeOf(int progressive) {
#if BUILD_VERSION >= BW2_EU
    // EU: EuRGB60 and progressive scan also run at 60 Hz
    bool sixty = progressive || gEuRgb60Mode || gProgressiveScanMode;
    return sixty ? 0.016666668f : 0.02f;
#else
    return progressive ? 0.016666668f : 0.02f;
#endif
}

// starts the video: the frame buffers, the GX FIFO of fifoSize bytes, the draw state, the
// render mode (progressive scan when set and the cable allows it, else EuRGB60 when set and not progressive, else the
// default one), the first copy and the retrace callbacks, the frame time (1/60 progressive, else 1/50) and one frame
int videoInit(int progressive, int fifoSize) {
    gGxFifoSize = fifoSize;
    sPictureOffset[1] = 0;
    sPictureOffset[0] = 0;
    videoSetUpFrameBuffers(progressive);
    videoMakeHalfFrameAndFalloff();
    sGxFifoBuffer = (u8*)(((u32)heapAlloc(gGxFifoSize + 0x80, 0, 10) + 0x3F) & ~0x3F);
    sGxFifoObj = GXInit(sGxFifoBuffer, gGxFifoSize);
    DCInvalidateRange(sGxFifoBuffer, gGxFifoSize);
    gxStateSetDefaults();
    __GXSetIndirectMask(0);
    while (gLastDrawSync != GXReadDrawSync()) {
        GXSetDrawSync(gLastDrawSync);
    }
    bool set = false;
    if (progressive) {
        if (videoIsProgressiveScanSet() && videoIsDtvCableConnected()) {
            videoSetProgressiveScan(1);
            set = true;
        }
    } else if (videoIsProgressiveScanSet() && videoIsDtvCableConnected()) {
        videoSetProgressiveScan(1);
        set = true;
    } else if (videoIsEuRgb60Set()) {
        videoSetEuRgb60(1);
        set = true;
    }
    if (!set) {
        videoSetRenderMode(gRenderMode);
    }
    GXColor black = {0, 0, 0, 0};
    GXSetCopyClear(black, 0xFFFFFF);
    GXCopyDisp(sCopyFrameBuffer, GX_TRUE);
    VISetNextFrameBuffer(sShownFrameBuffer);
    VIFlush();
    GXSetDispCopyGamma(GX_GM_1_0);
    VISetPreRetraceCallback((VIRetraceCallback)videoPreRetraceCallback);
    VISetPostRetraceCallback((VIRetraceCallback)videoAdvancePendingBreakPoint);
    GXSetBreakPtCallback((GXBreakPtCallback)videoAdvanceBreakPointIfNotOnScreen);
    OSInitThreadQueue(&sFrameQueueWaiters);
    sStartupNonInterlaced = gRenderMode->tvInfo & 1;
    VIWaitForRetrace();
    VIWaitForRetrace();
    gVideoFrameSeconds = videoFrameTimeOf(progressive);
    gDrawLayerCount = 0x4000;
    videoSetRetracesPerFrame(2);
    videoSetStartMode(3);
    videoSetRetracesPerFrame(2);
    sVideoSettingsDirty = 0;
    videoStartUpStub();
    frameBegin();
    frameDrawFinish();
    frameEnd();
    return 1;
}

GXRenderModeObj* videoSelectRenderMode(int sdk) {
    if (sdk) {
        if ((u32)VIGetTvFormat() == VI_TVFORMAT_MPAL) {
            return &GXMpal480IntDf;
        }
        return &GXNtsc480IntDf;
    }
    return &gRenderModePal574;
}

// the cache block of zeros the frame buffers are cleared with (the locked cache at 0xE0003FC0)
static inline void clearFrameBuffer(u8* buffer, u32 size) {
    u32* zeros = (u32*)(OS_CACHE_BASE + 0x3FC0);
    // a pointer walk: the block's address is made before the zero (indexed stores make the zero first)
    u32* word = zeros;
    for (int i = 16; i > 0; i--) {
        *word++ = 0;
    }
    DCInvalidateRange(buffer, size);
    // block before end: end takes its saved register first
    u8* block = buffer;
    u8* end = buffer + (size & ~0x3F);
    while (block < end) {
        LCQueueWait(14);
        LCStoreBlocks(block, zeros, 2);
        block += 0x40;
    }
    u32 rest = size & 0x20;
    if (rest) {
        LCQueueWait(14);
        LCStoreBlocks(block, (void*)(OS_CACHE_BASE + 0x3FC0), rest >> 5);
    }
    LCQueueWait(0);
}

// the render mode for progressive (copied to gRenderModeInUse), the frame time, the screen size and the two frame
// buffers (one allocation, cleared through the locked cache)
int videoSetUpFrameBuffers(int progressive) {
    gVideoIs60Hz = progressive;
    gRenderMode = videoSelectRenderMode(progressive);
    gVideoFrameSeconds = videoFrameTimeOf(progressive);
    gScreenSize[0] = 640.0f;
    gScreenSize[1] = 480.0f;
    psCopyVec4HiSplit(gScreenSizeCopy, gScreenSize);
    sFrameCounter = 0;
    gRenderModeInUse = *gRenderMode;
    gRenderMode = &gRenderModeInUse;
    // the bytes of one frame buffer (16-texel aligned rows, two bytes per texel)
    u32 size = ((gRenderMode->fbWidth + 15) & 0xFFF0) * gRenderMode->xfbHeight * 2;
    heapAlignTop(0x40, 0, 4);
    sFrameBufferA = heapAlloc(size * 2, 0, 4);
    sFrameBufferB = (u8*)sFrameBufferA + size;
    clearFrameBuffer((u8*)sFrameBufferA, size);
    clearFrameBuffer((u8*)sFrameBufferB, size);
    sShownFrameBuffer = sFrameBufferA;
    sCopyFrameBuffer = sFrameBufferB;
    return 1;
}

// GXSetPixelFmt through the cache
static inline void setPixelFormat(u8 pixel, u8 z) {
    if (gGraphicsState.mPixelFmt != pixel || gGraphicsState.mZFmt != z) {
        gGraphicsState.mPixelFmt = pixel;
        gGraphicsState.mZFmt = z;
        GXSetPixelFmt((GXPixelFmt)pixel, (GXZFmt16)z);
    }
}

// the viewport, scissor, copy source, destination and filter of the render mode in use; setFormat also
// sets the pixel format (RGB565 Z16 with anti-aliasing, else RGB8 Z24)
void videoApplyRenderMode(int setFormat) {
    GXSetViewport(0.0f, 0.0f, gRenderMode->fbWidth, gRenderMode->efbHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, gRenderMode->fbWidth, gRenderMode->efbHeight);
    GXSetScissorBoxOffset(0, 0);
    u16 lines = GXSetDispCopyYScale(GXGetYScaleFactor(gRenderMode->efbHeight, gRenderMode->xfbHeight));
    GXSetDispCopySrc(0, 0, gRenderMode->fbWidth, gRenderMode->efbHeight);
    GXSetDispCopyDst(gRenderMode->fbWidth, lines);
    GXSetCopyFilter(gRenderMode->aa, gRenderMode->sample_pattern, GX_TRUE, gRenderMode->vfilter);
    if (setFormat) {
        if (gRenderMode->aa) {
            setPixelFormat(2, 0);
        } else {
            setPixelFormat(1, 0);
        }
    }
}

int videoIsRenderModeProgressive(GXRenderModeObj* mode) {
    return (mode->tvInfo & 3) == 2;
}

// switches to the render mode mode (copied to gRenderModeInUse, 660 wide and centred): a progressive one goes black
// for ten retraces first; then VIConfigure and the GX side (videoApplyRenderMode)
int videoSetRenderMode(GXRenderModeObj* mode) {
    gRenderMode = mode;
    gRenderModeInUse = *mode;
    gRenderMode = &gRenderModeInUse;
    gxWaitForDrawDone();
    gRenderMode->viWidth = 660;
    gRenderMode->viXOrigin = (720 - gRenderMode->viWidth) / 2;
    sViewOrigin[0] = gRenderModeInUse.viXOrigin;
    sViewOrigin[1] = gRenderModeInUse.viYOrigin;
    videoMovePicture(sPictureOffset);
    if (videoIsRenderModeProgressive(gRenderMode)) {
        VISetBlack(TRUE);
        VIFlush();
        VIWaitForRetrace();
        for (int i = 0; i < 10; i++) {
            VIWaitForRetrace();
        }
        gProgressiveScanMode = 1;
    } else {
        gProgressiveScanMode = 0;
    }
    VIConfigure(gRenderMode);
    VISetBlack(TRUE);
    VIFlush();
    videoApplyRenderMode(1);
    sVideoBlackUntilFirstFlip = 1;
    VIWaitForRetrace();
    VIWaitForRetrace();
    return 1;
}

void gxSetCurrentThread() {
    GXSetCurrentGXThread();
}

void videoMovePicture(s16* offset) {
    int x;
    int y;
    u32 maxHeight;
    int dy;
    int dx = offset[0];
    sPictureOffset[0] = dx;
    x = sViewOrigin[0];
    x += dx;
    dy = offset[1];
    sPictureOffset[1] = dy;
    y = sViewOrigin[1];
    y += dy;
    int shown = gVideoIs60Hz;
    maxHeight = 0x23E;
    if (shown) {
        maxHeight = 0x1E0;
    }
    if (shown && !videoIsRenderModeProgressive(gRenderMode)) {
        maxHeight += 0x1F;
    }
    GXRenderModeObj* mode = gRenderMode;
    if ((u32)((s16)x + mode->viWidth) >= 0x2D0u) {
        x = (s16)(0x2D0 - mode->viWidth);
    }
    if ((u32)((s16)y + mode->viHeight) >= maxHeight) {
        y = (s16)(maxHeight - mode->viHeight);
    }
    if ((s16)y < -0x1F) {
        y = -0x1F;
    }
    if ((s16)x < 0) {
        x = 0;
    }
    gRenderMode->viXOrigin = x;
    gRenderMode->viYOrigin = y;
    VIConfigure(gRenderMode);
    VIWaitForRetrace();
    VIWaitForRetrace();
}

void gxInvalidateCaches() {
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    textureClearBoundSlots();
    spriteResetDrawState();
}

// empty
void videoShutDownStub() {
}

// the three frame marks are full (the one being drawn is two ahead of the one shown)
static inline bool videoFramesFull() {
    return (s32)(sBreakQueueTail - sBreakQueueHead) == -1 || (s32)(sBreakQueueTail - sBreakQueueHead) == 2;
}

// ends the frame: the copy filter (sCopyVerticalFilter's, else the anti-aliased one, else by's mode, scaled
// by gCopyFilterScale), waits while the three frame marks are full, marks the frame (the FIFO's write point, the draw sync
// token, the frame buffer), copies it, flips the buffers, and waits for the retrace when sNoRetraceWait is clear
void videoEndFrame() {
    if (gFrameCopyEnabled && !gScreenEffectMode) {
        videoCopyFrameToHalfSizeTexture();
    }
    u8 f1, f2, f3, f4, f5, f6, f0;
    if (sCopyVerticalFilter) {
        f0 = sCopyVerticalFilter[0];
        f1 = sCopyVerticalFilter[1];
        f2 = sCopyVerticalFilter[2];
        f3 = sCopyVerticalFilter[3];
        f4 = sCopyVerticalFilter[4];
        f5 = sCopyVerticalFilter[5];
        f6 = sCopyVerticalFilter[6];
    } else if (gRenderMode && gRenderMode->aa) {
        f0 = 4;
        f1 = 8;
        f2 = 12;
        f3 = 16;
        f4 = 12;
        f5 = 8;
        f6 = 4;
    } else {
        switch (videoGetScreenFilterMode()) {
        case 0:
        default:
            f0 = 0;
            f1 = 0;
            f2 = 21;
            f3 = 22;
            f4 = 21;
            f5 = 0;
            f6 = 0;
            break;
        case 1:
            f0 = 8;
            f1 = 8;
            f2 = 10;
            f3 = 12;
            f4 = 10;
            f5 = 8;
            f6 = 8;
            break;
        case 2:
            f0 = 4;
            f1 = 8;
            f2 = 12;
            f3 = 16;
            f4 = 12;
            f5 = 8;
            f6 = 4;
            break;
        }
    }
    gRenderMode->vfilter[0] = (u8)(f0 * gCopyFilterScale);
    gRenderMode->vfilter[1] = (u8)(f1 * gCopyFilterScale);
    gRenderMode->vfilter[2] = (u8)(f2 * gCopyFilterScale);
    gRenderMode->vfilter[3] = (u8)(f3 * gCopyFilterScale);
    gRenderMode->vfilter[4] = (u8)(f4 * gCopyFilterScale);
    gRenderMode->vfilter[5] = (u8)(f5 * gCopyFilterScale);
    gRenderMode->vfilter[6] = (u8)(f6 * gCopyFilterScale);
    GXSetCopyFilter(gRenderMode->aa, gRenderMode->sample_pattern, GX_TRUE, gRenderMode->vfilter);
    bool enabled = OSDisableInterrupts();
    volatile bool full = videoFramesFull();
    if (full) {
        OSSleepThread(&sFrameQueueWaiters);
    }
    OSRestoreInterrupts(enabled);
    GXFlush();
    void* read;
    void* write;
    GXFifoObj fifo;
    GXGetCPUFifo(&fifo);
    GXGetFifoPtrs(&fifo, &read, &write);
    enabled = OSDisableInterrupts();
    gFrameMarks[sBreakQueueTail].mpBreak = write;
    gFrameMarks[sBreakQueueTail].mpFrame = sCopyFrameBuffer;
    sFrameDrawSyncTokens[sDrawSyncQueueTail] = gDrawSyncToken;
    sBreakQueueTail = ((s32)sBreakQueueTail + 1) % 3;
    sDrawSyncQueueTail = (sDrawSyncQueueTail + 1) % 3;
    OSRestoreInterrupts(enabled);
    if (!sBreakPointEnabled) {
        sBreakPointEnabled = 1;
        GXEnableBreakPt(write);
    }
    GXCopyDisp(sCopyFrameBuffer, GX_TRUE);
    GXSetDrawSync(gDrawSyncToken);
    gDrawSyncToken = (gDrawSyncToken + 1) % 0xE000;
    GXFlush();
    void* frame = sFrameBufferA;
    if (sCopyFrameBuffer == frame) {
        frame = sFrameBufferB;
    }
    sCopyFrameBuffer = frame;
    profilerBufferSwap();
    sVideoFrameModeShown = sVideoFrameModeDrawn = sVideoFrameModeRequested;
    if (!sNoRetraceWait) {
        GXDrawDone();
        VIWaitForRetrace();
    }
    gDiscErrorScreen->update();
    sFrameCounter++;
}

void videoRequestFrameMode(int value) {
    if (sVideoFrameModeRequested != value) {
        sVideoFrameModeRequested = value;
        sVideoSettingsDirty = 1;
    }
}

void videoSetStartMode(int value) {
    if (sVideoStartMode != value) {
        sVideoStartMode = value;
        sVideoSettingsDirty = 1;
    }
}

// empty
void videoDrawStateStub() {
}

// the half-size copy of the frame (320 x 240 RGB565, cleared through the locked cache) and the 16 x 16 I8
// falloff: 255.99 * the distance from the middle / 8, 255 from 256 on
void videoMakeHalfFrameAndFalloff() {
    sHalfFrameTexture = heapAlloc(0x25880, 0, 4);
    if (sHalfFrameTexture) {
        u8* texture = (u8*)(((u32)sHalfFrameTexture + 0x3F) & ~0x3F);
        sHalfFrameTexture = texture;
        clearFrameBuffer(texture, 0x25800);
        GXInitTexObj(&gHalfFrameTexObj, sHalfFrameTexture, 320, 240, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    }
    sOverlayLevel = 0;
    u32 size = GXGetTexBufferSize(16, 16, GX_TF_I8, GX_FALSE, 0);
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    sFalloffTexels = (u8*)heapAlloc(size, gCurrentMemoryFrame, 4);
    GXInitTexObj(&gFalloffTexObj, sFalloffTexels, 16, 16, GX_TF_I8, GX_REPEAT, GX_REPEAT, GX_FALSE);
    u32 x;
    u32 y;
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            f32 distance = sqrt(((u8)y - 7.5f) * ((u8)y - 7.5f) +
                                ((u8)x - 7.5f) * ((u8)x - 7.5f));
            f32 intensity = 255.99f * distance / 8.0f;
            if (intensity - 256.0f >= 0.0f) {
                intensity = 255.0f;
            }
            // the texel's address: 4 x 2 tiles of 8 x 4 texels
            *(u8*)((u32)sFalloffTexels + (((u8)x >> 3) + ((u8)y >> 2) * 2) * 32 + ((x & 7) + (y & 3) * 8)) = (u8)intensity;
        }
    }
    DCFlushRange(sFalloffTexels, size);
}

void videoDrawFrameOverlay(u32 level, u8 capture) {
    if (gFrameCopyEnabled) {
        if (capture) {
            videoCopyFrameToHalfSizeTexture();
        }
        u32 frames = sHalfFrameCopyFrame + 1;
        gScreenEffectMode = capture;
        if (frames >= gFrameCounter) {
            level = (level * 255) >> 7;
            if (level < kFrameOverlayLevelMin) {
                level = kFrameOverlayLevelMin;
            }
            if (level > kFrameOverlayLevelMax) {
                level = kFrameOverlayLevelMax;
            }
            if (level) {
                sOverlayLevel = level;
                videoDrawRadialBlurOverlay();
            }
        }
    }
}

// one quad over the screen at the depth of the draw layers, in one colour, with the texture's middle shifted by
// offset (the texture spans the screen size kept in gScreenSizeCopy, half a texel in)
void videoDrawShiftedScreenQuad(f32 offset, u8 r, u8 g, u8 b, u8 a) {
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    f32 width = gScreenSizeCopy[0];
    f32 height = gScreenSizeCopy[1];
    f32 left = topLeft[0];
    f32 top = topLeft[1];
    f32 right = bottomRight[0];
    f32 bottom = bottomRight[1];
    f32 z;
    f32 u0 = 0.5f / width;
    f32 v0 = 0.5f / height;
    f32 u1 = (0.5f + width) / width;
    f32 v1 = (0.5f + height) / height;
    z = gDrawLayerCount * 6.1035156e-05f + -1.0f;
    GXBegin(GX_QUADS, GX_VTXFMT6, 4);
    GXPosition3f32(left, top, z);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(u0 - offset, v0 - offset);
    GXPosition3f32(right, top, z);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(u1 + offset, v0 - offset);
    GXPosition3f32(right, bottom, z);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(u1 + offset, v1 + offset);
    GXPosition3f32(left, bottom, z);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(u0 - offset, v1 + offset);
}

// the GX state cache's setters: each GX call only when its packed arguments changed
static inline void setNumChans(u8 count) {
    if (gGraphicsState.mNumChans != count) {
        gGraphicsState.mNumChans = count;
        GXSetNumChans(count);
    }
}

static inline void setNumTexGens(u8 count) {
    if (gGraphicsState.mNumTexGens != count) {
        gGraphicsState.mNumTexGens = count;
        GXSetNumTexGens(count);
    }
}

static inline void setNumTevStages(u8 count) {
    if (gGraphicsState.mNumTevStages != count) {
        gGraphicsState.mNumTevStages = count;
        GXSetNumTevStages(count);
    }
}

static inline void setNumIndStages(u8 count) {
    if (gGraphicsState.mNumIndStages != count) {
        gGraphicsState.mNumIndStages = count;
        GXSetNumIndStages(count);
    }
}

static inline void setBlendMode(int type, int source, int destination, int logicOp) {
    u16 key = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != key) {
        gGraphicsState.mBlendMode = key;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

static inline void setTevOrder(int stage, int coord, int map, int chan) {
    u32 key = (chan << 17) | (coord << 8) | map;
    if (gGraphicsState.mStage[stage].mTevOrder != key) {
        gGraphicsState.mStage[stage].mTevOrder = key;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)coord, (GXTexMapID)map, (GXChannelID)chan);
    }
}

// GXSetTexCoordGen2 (matrix 2x4, matrix 0x3C, no normalise, post matrix 0x7D) from source
static inline void setTexCoordGen(int id, int source) {
    u32 key = GX_TG_MTX2x4 | (source << 4) | (0x3C << 9) | (0 << 17) | (0x7D << 18);
    if (gGraphicsState.mTexCoordGen[id] != key) {
        gGraphicsState.mTexCoordGen[id] = key;
        GXSetTexCoordGen2((GXTexCoordID)id, GX_TG_MTX2x4, (GXTexGenSrc)source, 0x3C, 0, 0x7D);
    }
}

static inline void setTevColorIn(int stage, int a, int b, int c, int d) {
    u32 key = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevColorIn != key) {
        gGraphicsState.mStage[stage].mTevColorIn = key;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(int stage, int a, int b, int c, int d) {
    u32 key = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevAlphaIn != key) {
        gGraphicsState.mStage[stage].mTevAlphaIn = key;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

static inline void setTevColorOp(int stage, int op, int bias, int scale, int clamp, int out) {
    u16 key = op | (bias << 4) | (scale << 6) | (clamp << 9) | (out << 10);
    if (gGraphicsState.mStage[stage].mTevColorOp != key) {
        gGraphicsState.mStage[stage].mTevColorOp = key;
        GXSetTevColorOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, (GXBool)clamp,
                        (GXTevRegID)out);
    }
}

static inline void setTevAlphaOp(int stage, int op, int bias, int scale, int clamp, int out) {
    u16 key = op | (bias << 4) | (scale << 6) | (clamp << 9) | (out << 10);
    if (gGraphicsState.mStage[stage].mTevAlphaOp != key) {
        gGraphicsState.mStage[stage].mTevAlphaOp = key;
        GXSetTevAlphaOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, (GXBool)clamp,
                        (GXTevRegID)out);
    }
}

// the frame overlay at sOverlayLevel's level: the half-size copy of the last frame over the screen (alpha the
// level), or with gScreenEffectMode the falloff texture, darkened, then the copy through it in four quads shifted by
// level / 12800 and level / 6400 each way (a radial blur)
void videoDrawRadialBlurOverlay() {
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(1);
    tevStageSetInputsForMode(0, 0);
    if (gScreenEffectMode) {
        GXLoadTexObj(&gFalloffTexObj, GX_TEXMAP0);
    } else {
        GXLoadTexObj(&gHalfFrameTexObj, GX_TEXMAP0);
    }
    u8 cull;
    u32 alpha = sOverlayLevel * 2;
    if (alpha > 0xC0) {
        alpha = 0xC0;
    }
    gxSetVtxDescCached(1, 1, 0, 1, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    viewSet2D(gCurrentView, 1);
    cull = gGraphicsState.mCull;
    if (cull != GX_CULL_NONE) {
        gGraphicsState.mCull = GX_CULL_NONE;
        GXSetCullMode(GX_CULL_NONE);
    }
    if (gScreenEffectMode) {
        setBlendMode(GX_BM_BLEND, GX_BL_SRCCLR, GX_BL_ZERO, GX_LO_CLEAR);
        setTevColorIn(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ONE);
        setTevColorOp(0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        videoDrawShiftedScreenQuad(0.0f, alpha, alpha, alpha, alpha);
    } else {
        videoDrawShiftedScreenQuad(0.0f, 0xFF, 0xFF, 0xFF, sOverlayLevel);
    }
    if (gScreenEffectMode) {
        setNumChans(1);
        setNumTexGens(2);
        setNumTevStages(2);
        setNumIndStages(0);
        setTevOrder(0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        setTexCoordGen(0, GX_TG_TEX0);
        setTevColorIn(0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
        setTevColorOp(0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        setTevAlphaIn(0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setTevAlphaOp(0, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        setTevOrder(1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
        setTexCoordGen(1, GX_TG_TEX0);
        setTevColorIn(1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_CPREV, GX_CC_ZERO);
        setTevColorOp(1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        setTevAlphaIn(1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        setTevAlphaOp(1, GX_TEV_ADD, GX_TB_ADDHALF, GX_CS_SCALE_2, GX_TRUE, GX_TEVPREV);
        drawStateSetBlendMode(2);
        GXLoadTexObj(&gHalfFrameTexObj, GX_TEXMAP1);
        GXLoadTexObj(&gFalloffTexObj, GX_TEXMAP0);
        f32 near = (f32)sOverlayLevel / 12800.0f;
        f32 far = (f32)sOverlayLevel / 6400.0f;
        videoDrawShiftedScreenQuad(near, alpha / 3, alpha / 3, alpha / 3, alpha / 3);
        videoDrawShiftedScreenQuad(-near, alpha / 3, alpha / 3, alpha / 3, alpha / 3);
        videoDrawShiftedScreenQuad(far, alpha / 6, alpha / 6, alpha / 6, alpha / 6);
        videoDrawShiftedScreenQuad(-far, alpha / 6, alpha / 6, alpha / 6, alpha / 6);
    }
    if (gGraphicsState.mCull != cull) {
        gGraphicsState.mCull = cull;
        GXSetCullMode((GXCullMode)cull);
    }
    viewSet2D(gCurrentView, 0);
    drawStateSetDepthUpdate(1);
    drawStateSetDepthTest(1);
    spriteResetDrawState();
    textureClearBoundSlots();
}

void videoCopyFrameToHalfSizeTexture() {
    if (sHalfFrameTexture) {
        GXSetCopyFilter(0, 0, 0, 0);
        GXSetTexCopySrc(0, 0, 0x280, 0x1E0);
        GXSetTexCopyDst(0x140, 0xF0, GX_TF_RGB565, 1);
        GXCopyTex(sHalfFrameTexture, 0);
        GXPixModeSync();
        GXRenderModeObj* mode = gRenderMode;
        GXSetCopyFilter(mode->aa, mode->sample_pattern, 1, mode->vfilter);
        GXInvalidateTexAll();
        sHalfFrameCopyFrame = gFrameCounter;
    }
}

void videoCopyFrameRepeated(int count) {
    u32 repeats = count ? count - 1 : 0;
    for (u32 i = 0; i < repeats; i++) {
        videoCopyFrameToHalfSizeTexture();
        videoDrawTextureOverOutput(0xFF);
    }
    videoCopyFrameToHalfSizeTexture();
}

void videoDrawTextureOverOutput(int alpha) {
    textureLoadDummyInSlot(0);
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(1);
    tevStageSetInputsForMode(0, 0);
    GXLoadTexObj(&gHalfFrameTexObj, GX_TEXMAP0);
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    s16 uvMin[2];
    s16 uvMax[2];
    sU8Color colour;
    uvMin[0] = 0;
    uvMin[1] = 0;
    uvMax[0] = 1;
    uvMax[1] = 1;
    colour.r = 0xFF;
    colour.g = 0xFF;
    colour.b = 0xFF;
    colour.a = alpha;
    draw2dTexturedBoxS16(topLeft, bottomRight, gDrawLayerCount - 1, uvMin, uvMax, &colour);
    textureClearBoundSlots();
    spriteResetDrawState();
}

void gxWaitForDrawDone() {
    OSThread* thread;
    u32 waits = 0;
    while (sFrameReadyToFlip || sDrawSyncQueueTail != sDrawSyncQueueHead) {
        thread = gResetHandler->mpMainThread;
        if (GXGetCurrentGXThread() != thread) {
            GXDrawDone();
            VIWaitForRetrace();
            waits++;
            if (waits >= 4) {
                break;
            }
        }
    }
}

void videoSetRegionRenderMode() {
    videoSetRenderMode(videoSelectRenderMode(gVideoIs60Hz));
}

void videoSetScreenFilterMode(int value) {
    if (value != sVideoScreenFilterMode) {
        sVideoScreenFilterMode = value;
    }
}

int videoGetScreenFilterMode() {
    return sVideoScreenFilterMode;
}

void videoSetVerticalFilter(const u8* filter) {
    sCopyVerticalFilter = filter;
}

#if BUILD_VERSION >= BW2_EU
// EU: the HOME Menu saves the filter while it is open
const u8* videoGetVerticalFilter() {
    return sCopyVerticalFilter;
}
#endif

int videoSetEuRgb60(u32 mode) {
    if (gVideoIs60Hz) {
        return 0;
    }
    if (gEuRgb60Mode == mode) {
        videoFlushEuRgb60SettingsIfRequested(mode, 1);
        return gEuRgb60Mode;
    }
    gEuRgb60Mode = mode;
    gxWaitForDrawDone();
    if (gEuRgb60Mode) {
        videoSetRenderMode(&GXEurgb60Hz480IntDf);
    } else {
        videoSetRegionRenderMode();
    }
    videoFlushEuRgb60SettingsIfRequested(gEuRgb60Mode, 1);
    u32 waits = 2;
    if (gEuRgb60Mode) {
        waits = 100;
    }
    for (u32 i = 0; i < waits; i++) {
        VIWaitForRetrace();
    }
#if BUILD_VERSION >= BW2_EU
    gVideoFrameSeconds = videoFrameTimeOf(0);
#else
    if (gEuRgb60Mode) {
        gVideoFrameSeconds = 0.016666668f;
    } else {
        gVideoFrameSeconds = 0.02f;
    }
#endif
    return gEuRgb60Mode;
}

u8 videoSetProgressiveScan(u8 mode) {
    if (gProgressiveScanMode == mode) {
        videoFlushSettingsIfRequested(mode, 1);
        return gProgressiveScanMode;
    }
    gProgressiveScanMode = mode;
    gxWaitForDrawDone();
    if (gProgressiveScanMode) {
        if (gVideoIs60Hz) {
            if ((u32)VIGetTvFormat() == VI_TVFORMAT_MPAL) {
                videoSetRenderMode(&GXMpal480ProgSoft);
            } else {
                videoSetRenderMode(&GXNtsc480ProgSoft);
            }
        } else {
            videoSetRenderMode(&GXEurgb60Hz480ProgSoft);
        }
    } else {
        videoSetRegionRenderMode();
    }
    videoFlushSettingsIfRequested(gProgressiveScanMode, 1);
    u32 waits = 2;
    if (gProgressiveScanMode && (u32)VIGetScanMode() != VI_SCANMODE_PROG) {
        waits = 100;
    }
    for (u32 i = 0; i < waits; i++) {
        VIWaitForRetrace();
    }
    gVideoFrameSeconds = 0.016666668f;
    return gProgressiveScanMode;
}

int videoIsDtvCableConnected() {
    return VIGetDTVStatus() == 1;
}

void videoInitModeOptions(int value) {
    sVideoModeOptionsArg = value;
    sVideoProgressiveAvailable = 0;
    gVersionDisplayOn = 0;
    sVideoModeChoiceOffered = 0;
    if (!gVideoIs60Hz) {
        if (videoIsEuRgb60Set()) {
            sVideoModeChoiceOffered = 1;
        }
    } else if (videoIsProgressiveScanSet() && videoIsDtvCableConnected()) {
        sVideoModeChoiceOffered = 1;
    }
    if (gVideoIs60Hz && videoIsDtvCableConnected()) {
        sVideoProgressiveAvailable = 1;
    }
}

void videoSetWideScreen(int value) {
    sVideoWideScreen = value;
}

int videoGetWideScreen() {
    return sVideoWideScreen;
}

void videoSetNoRetraceWait(int value) {
    sNoRetraceWait = value;
}

}
