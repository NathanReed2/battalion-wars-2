// The movie player object: plays ".thp" movies from "data/video" through the THPPlayer
// functions, picks the 25 fps file when both output flags are clear, fits the picture to the screen and puts the GX state
// back after every frame it draws.
#include "game/net/cMoviePlayer.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/net/libc.h"
#include "game/net/os_types.h"
#include "game/camera_fade_calls.h"
#include "game/gamefile_calls.h"
#include "game/sDrawFlags.h"
#include "game/sU8Color.h"
#include "game/sGraphicsState.h"
#include "game/sprite_calls.h"
#include "THPPlayer/THPPlayer.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "revolution/VI.h"
#include "game/engine_core_calls.h"
#include "game/texture_layer_calls.h"
#include "game/vec_ops.h"
#include "game/video.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/cAnimatedModel.h"
#include "game/sSprite.h"
#include "game/textureLayer.h"
#include "game/cGameFile.h"

// Data of other units.
extern u8 gVideoIs60Hz;                         // output mode flags
extern u8 gEuRgb60Mode;
extern u8 gLockedCacheEnabled;                         // the locked cache is on
extern sU8Color kColourByteBlack;                   // the clear colour
extern u32 gRetracesPerFrame;                        // retraces per game frame
extern f32 gCopyFilterScale;                        // time scale
extern GXRenderModeObj* gRenderMode;               // the output's render mode
extern const u8 GXNtsc480Int[];                 // a GXRenderModeObj (not declared by GXFrameBuf.h)
static const int kVfilterOffset = 0x32;   // GXRenderModeObj::vfilter
static const int kVtxAttrFmtCount = 26 + 1;     // GX_VA_MAX_ATTR + 1 (GX_MAX_VTXATTRFMTLIST_SZ), as GXGetVtxAttrFmtv fills it

static const u32 kBufferKey = 'VDRB';          // key of the movie's work memory in the scoped allocator

static f32 sVolume = 1.0f;
static u32 sSavedRetraces = 1;                  // gRetracesPerFrame while a movie plays
static f32 sSavedTimeScale = 1.4f;              // gCopyFilterScale while a movie plays

cMoviePlayer* gMoviePlayer;
// a second in ticks
static const s64 sSuspendTimeout = (s64)(1000 * (OS_TIMER_CLOCK / 1000));

cMoviePlayer::cMoviePlayer() : mSuspended(0), mPaused(0) {
    memset(this, 0, sizeof(*this));
}

void* cMoviePlayer::operator new(u32 size) {
    return heapAlloc(size, 0, 10);
}

void cMoviePlayer::operator delete(void* block) {
    heapReleaseNoop(block, sizeof(cMoviePlayer), 0, 10);
}

void cMoviePlayer::setVolume(f32 volume) {
    sVolume = clampByOd(volume, 0.0f, 1.0f);
}

f32 cMoviePlayer::getVolume() {
    return sVolume;
}

void cMoviePlayer::create() {
    gMoviePlayer = new cMoviePlayer;
}

void cMoviePlayer::destroy() {
    gMoviePlayer->stop();
    delete gMoviePlayer;
}

int cMoviePlayer::open() {
    mMode = 1;
    return 1;
}

int cMoviePlayer::isOpen() {
    return mMode != 0;
}

void cMoviePlayer::close() {
    mMode = 0;
}

// Builds "<folder>/<name>.thp" in `path`, or "<folder>/<name>_25fps.thp" when the output is 50 Hz and that file exists;
// returns the frame rate.
u32 cMoviePlayer::buildPath(char* path, u32 size, const char* folder, const char* name) {
    u32 frameRate = 30;
    u32 length = strlen(folder);
    memcpy(path, folder, length);
    if (path[length - 1] != '/') {
        path[length] = '/';
        length++;
    }
    u32 nameLength = strlen(name);
    memcpy(path + length, name, nameLength + 1);
    length += nameLength;
    static u32 extensionLength = strlen(".thp");
    if (!gVideoIs60Hz && !gEuRgb60Mode) {
        char suffix[] = "_25fps.thp";
        u32 suffixLength = strlen(suffix);
        memcpy(path + length, suffix, suffixLength + 1);
        if (gameFileExists("", path)) {
            frameRate = 25;
            length += suffixLength - extensionLength;
        }
    }
    memcpy(path + length, ".thp", extensionLength + 1);
    return frameRate;
}

// Starts the movie `folder`/`name`; 0 when THPPlayer cannot open or prepare it.
int cMoviePlayer::play(const char* folder, const char* name, s8 audioTrack, u8 letterbox) {
    char path[256];
    mFrame = -1;
    mTotalFrames = -1;
    if (audioTrack == -1) {
        audioTrack = 0;
    }
    mLetterbox = letterbox;
    u32 frameRate = buildPath(path, sizeof(path), folder, name);
    mSecondsPerFrame = 1.0f / (f32)frameRate;
    if (!THPPlayerInit(1)) {
        return 0;
    }
    if (!THPPlayerOpen(path, 0)) {
        THPPlayerQuit();
        return 0;
    }
    u32 size = THPPlayerCalcNeedMemory();
    mBuffer = arenaPushBlock(kBufferKey, size + 0x20, 10);
    if (!THPPlayerSetBuffer((u8*)(((u32)mBuffer + 0x1F) & ~0x1F))) {
        THPPlayerClose();
        arenaPopBlock(kBufferKey, 10);
        mBuffer = 0;
        THPPlayerQuit();
        return 0;
    }
    int ready = 0;
    if (THPPlayerPrepare(0, 0, audioTrack) && THPPlayerPlay()) {
        ready = 1;
    }
    if (!ready) {
        THPPlayerClose();
        arenaPopBlock(kBufferKey, 10);
        mBuffer = 0;
        THPPlayerQuit();
        return 0;
    }
    fitToScreen(letterbox, frameRate);
    mMode = 2;
    mPlaying = 1;
    mTotalFrames = THPPlayerGetTotalFrame();
    THPPlayerSetVolume((int)(getVolume() * 127.0f), 0);
    VIEnableDimming(0);
    return 1;
}

// Takes the screen's rectangle (the x ends through videoLayoutXToScreenX) as the picture's; on a 4:3 screen the picture is then
// narrowed in height (letterbox) or widened.
void cMoviePlayer::fitToScreen(u8 letterbox, u32 frameRate) {
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    topLeft[0] = (s16)videoLayoutXToScreenX((f32)topLeft[0]);
    bottomRight[0] = (s16)videoLayoutXToScreenX((f32)bottomRight[0]);
    mX = topLeft[0];
    mY = topLeft[1];
    mWidth = bottomRight[0] - topLeft[0];
    mHeight = bottomRight[1] - topLeft[1];
    if (gWideScreen != 1 && gWideScreen == 0) {
        if (letterbox) {
            s16 inset = (s16)(0.25f * (0.5f * (f32)mHeight));
            mY += inset;
            mHeight -= inset * 2;
        } else {
            s16 inset = (s16)(0.25f * (0.5f * (f32)mWidth));
            mX -= inset;
            mWidth += inset * 2;
        }
    }
    sSavedRetraces = gRetracesPerFrame;
    if (frameRate == 25) {
        videoSetRetracesPerFrame(2);
    } else {
        videoSetRetracesPerFrame(1);
    }
    sSavedTimeScale = gCopyFilterScale;
    gCopyFilterScale = 1.0f;
    videoSetVerticalFilter(GXNtsc480Int + kVfilterOffset);
}

void cMoviePlayer::restoreVideo() {
    videoSetRetracesPerFrame(sSavedRetraces);
    gCopyFilterScale = sSavedTimeScale;
    videoSetVerticalFilter(0);
}

// Stops the movie and gives its memory back; 0 when none was playing.
int cMoviePlayer::stopMovie() {
    if (!mPlaying) {
        return 0;
    }
    THPPlayerDrawDone();
    if (gDiscErrorScreen) {
        gDiscErrorScreen->mpStatusCallback = 0;
    }
    THPPlayerStop();
    THPPlayerClose();
    restoreVideo();
    mMode = 1;
    VIEnableDimming(1);
    arenaPopBlock(kBufferKey, 10);
    mBuffer = 0;
    THPPlayerQuit();
    if (!gLockedCacheEnabled) {
        LCEnable();
        gLockedCacheEnabled = 1;
    }
    mPlaying = 0;
    mFrame = -1;
    mTotalFrames = -1;
    LCQueueWait(0);
    return 1;
}

void cMoviePlayer::stop() {
    stopMovie();
}

int cMoviePlayer::isStopped() {
    return mMode == 0 || mMode == 1;
}

void cMoviePlayer::update() {
    if (mMode == 2) {
        if (THPPlayerGetState() == 3) {
            mMode = 1;
        }
        if (isStopped()) {
            stop();
        }
    }
}

static inline void setBlendMode(u16 type, u16 source, u16 destination, u16 logicOp) {
    u16 packed = type | (source << 2) | (destination << 5) | (logicOp << 8);
    if (gGraphicsState.mBlendMode != packed) {
        gGraphicsState.mBlendMode = packed;
        GXSetBlendMode((GXBlendMode)type, (GXBlendFactor)source, (GXBlendFactor)destination, (GXLogicOp)logicOp);
    }
}

static inline void setNumChans(u8 count) {
    if (gGraphicsState.mNumChans != count) {
        gGraphicsState.mNumChans = count;
        GXSetNumChans(count);
    }
}

static inline void setNumTevStages(u8 count) {
    if (gGraphicsState.mNumTevStages != count) {
        gGraphicsState.mNumTevStages = count;
        GXSetNumTevStages(count);
    }
}

static inline void setNumTexGens(u8 count) {
    if (gGraphicsState.mNumTexGens != count) {
        gGraphicsState.mNumTexGens = count;
        GXSetNumTexGens(count);
    }
}

static inline void setTevSwapTable(sGraphicsState* gx, int table, int red, int green, int blue, int alpha) {
    sSwapTableCache& entry = gx->mSwapTable[table];
    if (entry.mForce || entry.mChannel[0] != red || entry.mChannel[1] != green || entry.mChannel[2] != blue ||
        entry.mChannel[3] != alpha) {
        entry.mChannel[0] = red;
        entry.mChannel[1] = green;
        entry.mChannel[2] = blue;
        entry.mChannel[3] = alpha;
        GXSetTevSwapModeTable((GXTevSwapSel)table, (GXTevColorChan)red, (GXTevColorChan)green, (GXTevColorChan)blue, (GXTevColorChan)alpha);
        entry.mForce = 0;
    }
}

static inline void setTevSwapMode(int stage, int ras, int tex) {
    sSwapModeCache& mode = gGraphicsState.mSwapMode[stage];
    if (mode.mRas != ras || mode.mTex != tex) {
        mode.mRas = ras;
        mode.mTex = tex;
        GXSetTevSwapMode((GXTevStageID)stage, (GXTevSwapSel)ras, (GXTevSwapSel)tex);
    }
}

static inline u32 drawCurrentFrame(GXRenderModeObj* mode, u32 x, u32 y, u32 width, u32 height) {
    return THPPlayerDrawCurrentFrame(mode, x, y, width, height);
}

// Draws the movie's current frame, then puts every GX state the frame touched back to what the engine expects.
void cMoviePlayer::draw() {
    sGraphicsState* gx;
    if (mMode != 2) {
        return;
    }
    if (mFrame >= 0 && !mPaused) {
        THPPlayerDrawDone();
    }
    if (mSuspended) {
        if ((s64)OSGetTick() - mSuspendTime >= sSuspendTimeout) {
            resume();
        }
    }
    int frame;
    draw2dBeginState();
    GXVtxAttrFmtList formats[kVtxAttrFmtCount];
    GXGetVtxAttrFmtv(GX_VTXFMT7, formats);
    bool depthUpdate;
    u8 depthFunction;
    bool depthEnable;
    u16 blend;
    u16 blendType;
    u16 blendSource;
    u16 blendDestination;
    u16 blendLogicOp;
    blend = gGraphicsState.mBlendMode;
    blendType = blend & 3;
    blendSource = (blend >> 2) & 7;
    blendDestination = (blend >> 5) & 7;
    blendLogicOp = (blend >> 8) & 0xF;
    depthUpdate = gDrawFlags.mFlag7;
    depthFunction = gDrawFlags.mFunction;
    depthEnable = gDrawFlags.mFlag6;
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    draw2dFillRect(topLeft, bottomRight, 1, (const u8*)&kColourByteBlack);
    frame = drawCurrentFrame(gRenderMode, mX, mY, mWidth, mHeight);
    GXSetVtxAttrFmtv(GX_VTXFMT7, formats);
    gGraphicsState.mBlendMode = 0xFFFF;
    setBlendMode(blendType, blendSource, blendDestination, blendLogicOp);
    gxSetDepthTest(depthEnable, depthFunction, depthUpdate);
    GXSetAlphaUpdate(1);
    // Each block below is an inline "invalidate, then set" of the engine's GX shadow state.
    gx = (sGraphicsState*)(void*)&gGraphicsState;
    for (int i = 0; i < 4; i++) {
        gx->mSwapTable[i].mForce = 1;
    }
    gx->mNumChans = 0xFF;
    gx->mTevColor[1].mColor = 0x12345678;
    gx->mTevColor[1].mMarker0C = 0x12345678;
    gx->mTevColor[1].mMarker08 = 0x12345678;
    for (u32 i = 0; i < 4; i++) {
        gx->mStage[(int)i].mTevOrder = -1;
        gx->mStage[(int)i].mTevColorIn = -1;
        gx->mStage[(int)i].mTevAlphaIn = -1;
        gx->mStage[(int)i].mTevColorOp = 0xFFFF;
        gx->mStage[(int)i].mTevAlphaOp = 0xFFFF;
        gx->mSwapMode[(int)i].mRas = 4;
        gx->mSwapMode[(int)i].mTex = 4;
    }
    gx->mNumTevStages = 0xFF;
    setNumTevStages(1);
    gGraphicsState.mNumChans = 0xFF;
    setNumChans(1);
    gGraphicsState.mNumTexGens = 0xFF;
    setNumTexGens(1);
    gGraphicsState.mTexCoordGen[0] = -1;
    gGraphicsState.mTexCoordGen[1] = -1;
    gxClearVtxDescCached();
    setTevSwapTable(&gGraphicsState, 0, 0, 1, 2, 3);
    setTevSwapTable(gx, 1, 0, 0, 0, 3);
    setTevSwapTable(gx, 2, 1, 1, 1, 3);
    setTevSwapTable(gx, 3, 2, 2, 2, 3);
    for (u32 stage = 0; stage < 16; stage++) {
        sSwapModeCache& mode = gGraphicsState.mSwapMode[(int)stage];
        mode.mRas = 4;
        mode.mTex = 4;
        setTevSwapMode(stage, 0, 0);
    }
    gGraphicsState.mTevKColor[0] = 0x12345678;
    gGraphicsState.mTevKColor[1] = 0x12345678;
    gGraphicsState.mTevKColor[2] = 0x12345678;
    gGraphicsState.mTevKColor[3] = 0x12345678;
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_8_8);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_8_8);
    tevSetUpSingleStage();
    mFrame = frame;
    draw2dEndState();
    textureClearBoundSlots();
    spriteResetDrawState();
    tevStageSetInputsForMode(0, 0);
}

void cMoviePlayer::pause() {
    if (!mPaused || mSuspended) {
        mPaused = 1;
        mSuspended = 0;
        THPPlayerPause();
        VIEnableDimming(1);
    }
}

void cMoviePlayer::resume() {
    if (mPaused) {
        mPaused = 0;
        THPPlayerPlay();
        VIEnableDimming(0);
    }
    mSuspended = 0;
}

void cMoviePlayer::suspend() {
    if (mMode != 2 || mPaused || mSuspended) {
        return;
    }
    pause();
    mSuspended = 1;
    mSuspendTime = OSGetTick();
}

void cMoviePlayer::restartSuspendTimer() {
    if (mMode == 2) {
        mSuspendTime = OSGetTick();
    }
}
