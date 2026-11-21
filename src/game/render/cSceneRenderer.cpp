// The scene renderer: the local players' views (at most two, side by side or stacked) and the full-screen view,
// one frame of drawing, the level load into the world, the string-timing debug view and the texture name list.
#include "game/cSceneRenderer.h"
#include "game/cFrontendPageStack.h"
#include "game/net/cControllerWatcher.h"
#include "game/scene_renderer_calls.h"
#include "game/cSprite.h"
#include "game/cViewer.h"
#include "game/cFrustum.h"
#include "game/cRenderParams.h"
#include "game/cWorldFreeListSizeLoader.h"
#include "game/cWorld.h"
#include "game/cFxString8.h"
#include "game/cFontTable.h"
#include "game/kuju_ps.h"
#include "game/cProfileCounterManager.h"
#include "game/cCheatCodeReader.h"
#include "game/net/cGame.h"
#include "game/cWorldRenderer.h"
#include "game/net/cSaveData.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/cPlayerControllers.h"
#include "game/cCamera.h"
#include "game/net/cMoviePlayer.h"
#include "game/net/cFreelistLog.h"
#include "game/net/cLoadProgressScope.h"
#include "game/net/cLoadingScreen.h"
#include "game/net/cMissionData.h"
#include "game/net/cVideoPlayer.h"
#include "game/cRenderTarget.h"
#include "game/cScreenCopyTarget.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cScreenImage.h"
#include "game/net/sFont.h"
#include "game/sStatRow.h"
#include "game/net/gcnConsoleReset.h"
#include "game/version.h"
#include "game/cBatchArrayPool.h"
#include "game/cBloomEffect.h"
#include "game/cFont.h"
#include "game/cHUD.h"
#include "game/cPlayerSettings.h"
#include "game/cPoolListRegistry.h"
#include "game/cShoreGrids.h"
#include "game/cTextureCache.h"
#include "game/cTextureCacheARAM.h"
#include "game/drawState.h"
#include "game/gcnARAMResourceManager.h"
#include "game/homeButton.h"
#include "game/sStringTable.h"
#include "game/video.h"
#include "game/engineConstants.h"
#include "game/cGameFile.h"
#include "game/cTextureRenderTarget.h"

extern const sVec2 kVec2Zero;
extern f32 gScreenSize[];
extern f32 gScreenSizeCopy[];
extern f32 gHudOffset[2];
extern sStatRow gFrameStatRows[11];
extern u8 gLevelHasWorld;
extern u8 gLimitWorldTiles;
extern s8 gAlphaTestMode;
extern u8 gAlphaCompareReference;
extern u8 gWideScreen;
extern u8 gHomeMenuUp;
extern u32 gFrameCounter;                        // frame counter
extern u32 gDrawnPlayerIndex;                        // index of the local player being drawn
extern u32 kColourByteBlack;                        // clear colour
extern u32 gPauseAramArenaBase;                        // video mode
extern cLevelSettingsView* gLevelSettings;
extern cRenderParams* gRenderParams;             // the render parameters in force (an override of the level's)
extern cPlayerControllers* gPlayerControllers;
extern cFreelistLog* gActiveLog;
extern cMoviePlayer* gMoviePlayer;
extern u8 gFrameCopyEnabled;
extern cPlayerInput* gPlayerViews[4];
#if BUILD_VERSION == BW2_JP
extern s32 kTextMultiByteGlyphSpacing;          // cFont: the pen step of a multi-byte glyph
extern s32 gBitmapFontLineGapExtra;             // cFont: added to a bitmap font's line height
#endif

// Whether the entry is drawn only when option bit 1 is set, per string table.
static const u8 kNeedsOption[2] = {1, 0};
// Font of the text of each string table (gFontTable index).
static const int kFontIds[2] = {1, 2};

u8 gDrawingEnabled = 1;                            // drawing enabled
s32 gViewSplitMode = 1;                           // split mode of the views

cWorld* gWorld;
u32 gNumLocalViews;                               // number of local views (at most 2)
s32 gCurrentViewIndex;                               // current view, 0-based
cViewer* gLocalViews[2];                  // the views of the local players (2 players)
cViewer* gFullScreenView;                     // the full-screen view
int gProbeStringIndex[2];                            // index of the string being shown, per table
f32 gProbeTableSeconds[2];                            // seconds since the table started
f32 gProbeNextStringSeconds[2];                            // seconds at which the next string starts
u8 gProbeTableLoaded[2];                             // the table is loaded
u32 gPauseAramArenaBase;
u8 gFrameSaveWanted;                                // draw the hud once more after leaving the front end
cSceneRenderer gSceneRenderer;
cRenderTarget* gBumpRenderTarget;
cScreenCopyTarget* gScreenCopyTarget;
u8 gMissionComplete;                                // the mission has ended
u8 gMissionWon[4];                                   // per player: won it

cFrustum gFrusta[2];                 // one per local view (2 players)
static sStringTable gStrings[2];                // one string table per local view (2 players)

static inline cViewer* getView(u32 index) {
    return index < gNumLocalViews ? gLocalViews[index] : 0;
}

static inline sWorldFreeListSizes* freelistSizes(cLevelSettingsView* level) {
    return level->mpFreelistSettings;
}

cRenderParams* cSceneRenderer::getRenderParams() {
    return gLevelSettings->mpCurrentRenderParams;
}

void cSceneRenderer::setScreenEffect(u8 strength, bool mode) {
    if (strength < 0x10) {
        strength = 0;
    }
    bool wasOn = getRenderParams()->mEffectStrength != 0;
    getRenderParams()->mEffectStrength = strength;
    getRenderParams()->mEffectMode = mode;
    if (wasOn && strength == 0) {
        videoRequestFrameMode(3);
    }
}

void cSceneRenderer::setViews(u32 count, int split) {
    gCurrentViewIndex = 0;
    gNumLocalViews = count > 2 ? 2 : count;       // 2 players: at most two local views
    gViewSplitMode = split;
    cRenderParams* params = 0;
    if (gLevelSettings) {
        params = gLevelSettings->mpCurrentRenderParams;
    }
    sVec2 size;
    sVec2 origin = kVec2Zero;
    if (!gFullScreenView) {
        origin.x = kVec2Zero.x;
        origin.y = kVec2Zero.y;
        size.x = gScreenSize[0];
        size.y = gScreenSize[1];
        gFullScreenView = new cViewer(&size, &origin);
        if (params) {
            renderParamsApplyToView(params, gFullScreenView);
        } else {
            viewSetDefaultRenderParams(gFullScreenView);
        }
    }
    if (gLocalViews[1]) {
        delete gLocalViews[1];
        gLocalViews[1] = 0;
    }
    if (gLocalViews[0]) {
        delete gLocalViews[0];
        gLocalViews[0] = 0;
    }
    f32 shareX = 1.0f;
    f32 shareY = shareX;
    if (split == 1) {
        shareX = 0.5f;
    } else if (split == 2) {
        shareY = 0.5f;
    }
    if (gNumLocalViews == 2) {
        size.x = shareX * gScreenSize[0];
        size.y = shareY * gScreenSize[1];
    } else {
        size.x = gScreenSize[0];
        size.y = gScreenSize[1];
    }
    cViewer* first = new cViewer(&size, &origin);
    cViewer* second = 0;
    first->mSlot = 0;
    first->mScaleX = gScreenSize[0] / size.x;
    first->mScaleY = gScreenSize[1] / size.y;
    if (params) {
        renderParamsApplyToView(params, first);
    } else {
        viewSetDefaultRenderParams(first);
    }
    if (gNumLocalViews == 2) {
        if (split == 1) {
            origin.x += shareX * gScreenSize[0];
            size.x = shareX * gScreenSize[0];
        } else if (split == 2) {
            origin.y += shareY * gScreenSize[1];
            size.y = shareY * gScreenSize[1];
        }
        second = new cViewer(&size, &origin);
        second->mSlot = 1;
        second->mScaleX = gScreenSize[0] / size.x;
        second->mScaleY = gScreenSize[1] / size.y;
        if (params) {
            renderParamsApplyToView(params, second);
        } else {
            viewSetDefaultRenderParams(second);
        }
    }
    clipModeSetEnabled(gNumLocalViews == 1);
    gLocalViews[0] = first;
    gLocalViews[1] = second;
}

void destroyViews() {
    for (u32 i = 0; i < 2; i++) {
        if (gLocalViews[i]) {
            delete gLocalViews[i];
            gLocalViews[i] = 0;
        }
    }
    if (gFullScreenView) {
        delete gFullScreenView;
        gFullScreenView = 0;
    }
    freeStrings();
}

void clearScreen() {
    cViewer* view = gFullScreenView;
    profilerStartFrame(1.0f);
    frameBegin();
    viewMakeCurrent(view);
    viewSetClearColour(view, &kColourByteBlack);
    draw2dBegin(2, 1);
    viewSetClearColour(view, &kColourByteBlack);
    viewClearCurrent(view);
    frameDrawFinish();
    frameEnd();
#if BUILD_VERSION >= BW2_EU
    resetUpdate(gResetHandler);   // EU: polls the reset/power buttons while the screen is cleared
#endif
}

void clearScreens() {
    for (u32 i = 0; i < 2; i++) {
        clearScreen();
    }
}

void cSceneRenderer::drawWorld() {
    gxResetToDefaultDrawState();
    renderApplySunAmbient();
    if (gBumpRenderTarget) {
        targetPassBegin(gBumpRenderTarget);
        targetPassDraw(gBumpRenderTarget);
        targetPassEnd(gBumpRenderTarget);
    }
    saveCurrentView();
    if (gGame.mbFrontend) {
        gFrontendPageStack.renderScene();
    } else {
        gxResetToDefaultDrawState();
        if (hudGetByPlayerIndex(0)) {
            hudRenderMapToTarget(hudGetByPlayerIndex(0));
        }
    }
    restoreSavedView();
    gxResetToDefaultDrawState();
    renderApplySunAmbient();
    if (gScreenCopyTarget) {
        if (renderTargetBeginCopyView(gWorldInstance->mReflectionLodBias) == 1) {
            gxResetToDefaultDrawState();
            renderApplySunAmbient();
            gCurrentViewIndex = gCurrentView->mId - 1;
            sceneRenderView(gGame.mpWorldRenderer, 0);
            renderTargetEndRestoreView();
            gxResetToDefaultDrawState();
            renderApplySunAmbient();
        }
    } else {
        sceneRenderView(gGame.mpWorldRenderer, 1);
    }
}

void cSceneRenderer::drawHud(int arg) {
    cViewer* view = gNumLocalViews ? gLocalViews[0] : 0;
    viewMakeCurrent(view);
    gCurrentViewIndex = view->mId - 1;
    frameCopySlotForWholeView(gGame.mpWorldRenderer, arg, 0, 6, -1, 3, 0, 0);
    viewClearCurrent(view);
    gCurrentViewIndex = 0;
}

void cSceneRenderer::drawSplash(sTexture* image, int layer) {
    sSprite sprite;
    spriteConstruct(&sprite);
    spriteInitFromTexture(&sprite, image);
    spriteSetLayerWrap(&sprite, 0, 5);
    spriteSetBlend(&sprite, layer);
    cViewer* view = gFullScreenView;
    frameBegin();
    viewMakeCurrent(view);
    f32 pos[2] = {0.0f, 0.0f};
    pos[0] = videoScreenXToLayoutX(0.0f);
    f32 size[2];
    size[0] = videoScreenXToLayoutX((f32)image->getWidth());
    size[1] = (f32)image->getHeight();
    u16 uvOrigin[2] = {0, 0};
    u16 uvSize[2] = {image->mWidth, image->mHeight};
    spriteBindWithTevColour3(&sprite);
    u8 colour[4] = {gProbeColour[0], gProbeColour[1], gProbeColour[2], gProbeColour[3]};
    draw2dTexturedBox((const sVec2*)pos, (const sVec2*)size, gDrawLayerCount - 1, uvOrigin, uvSize, (const sU8Color*)colour);
    viewClearCurrent(view);
    spriteDestruct(&sprite, -1);
}

void cSceneRenderer::renderView(cViewer* view) {
    viewMakeCurrent(view);
    gCurrentViewIndex = view->mId - 1;
    if (gGame.anyViewNotReady()) {
        viewZoomTakeMin(view, viewZoomFromFov(view, 1.134464f));
    }
    if (gRenderParams) {
        renderParamsApplyToView(gRenderParams, view);
    }
    viewSetClearColour(view, &getRenderParams()->mSkyColor);
    drawWorld();
    gCurrentViewIndex = view->mId - 1;
    gxResetToDefaultDrawState();
    renderApplySunAmbient();
    sceneRenderPasses(gGame.mpWorldRenderer);
    if (!gGame.mbFrontend) {
        gxResetToDefaultDrawState();
        bloomDraw(view);
        renderParamsUpdateScreenEffect(getRenderParams());
        sceneRunObjectsByDistanceIfFlagged(gGame.mpWorldRenderer);
        gxResetToDefaultDrawState();
    }
    viewClearCurrent(view);
    gCurrentViewIndex = 0;
}

static inline void drawBar(const s16* from, const s16* to) {
    u8 black[4];
    black[0] = 0;
    black[1] = 0;
    black[2] = 0;
    black[3] = 0xFF;
    draw2dFillRect(from, to, gDrawLayerCount - 1, black);
}

void cSceneRenderer::drawViewBorders(cViewer* view, int enable) {
    viewMakeCurrent(view);
    drawStateSetBlendMode(1);
    if (gAlphaTestMode != 1 || gAlphaCompareReference != 0) {
        gxSetAlphaCompareMode(1, 0);
    }
    if (enable && gWideScreen && gCurrentView && (gSaveData.mStatus & 0x160)) {
        s16 topLeft[2];
        s16 bottomRight[2];
        screenGetCorners(topLeft, bottomRight);
        s16 from[2];
        s16 to[2];
        from[0] = topLeft[0];
        from[1] = topLeft[1];
        to[0] = (s16)(0.125f * gScreenSizeCopy[0]);
        to[1] = bottomRight[1];
        drawBar(from, to);
        from[0] = (s16)(0.875f * gScreenSizeCopy[0]);
        to[0] = bottomRight[0];
        drawBar(from, to);
    }
    viewClearCurrent(view);
}

static inline void setHudOffset(sVec2 offset) {
    gHudOffset[0] = offset.x;
    gHudOffset[1] = offset.y;
}

// sCameraView and cViewer are the same view object
static inline cViewer* viewerOf(cCamera* camera) {
    return reinterpret_cast<cViewer*>(camera->mpView);
}

void cSceneRenderer::updateHudViews() {
    cViewer* view;
    sVec2 scale;
    sVec2 offset;
    for (u32 i = 0; i < gNumLocalViews; i++) {
        gDrawnPlayerIndex = i;
        if (gLocalCameras[i]) {
            view = viewerOf(gLocalCameras[i]);
            if (view) {
                scale.x = view->mWidth / gScreenSizeCopy[0];
                scale.y = view->mHeight / gScreenSizeCopy[1];
                s16 corner[2];
                s16 extent[2];
                viewGetClipRectCorners(view, corner, extent);
                offset.x = (f32)corner[0];
                offset.y = (f32)corner[1];
                sVec2 zero = {0.0f, 0.0f};
                cSprite::setViewTransform(&scale, &zero);
                setHudOffset(offset);
                viewMakeCurrent(view);
                sceneDrawPlayerOverlay(gGame.mpWorldRenderer, i);
                viewClearCurrent(view);
            }
        }
    }
    scale.x = 1.0f;
    scale.y = 1.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    cSprite::setViewTransform(&scale, &offset);
}

// Per-frame statistics rows: every 16 frames each row's maximum and average are taken over its samples.
static inline void updateFrameStats() {
    u32 row;
    u32 frame = gFrameCounter;
    for (row = 0; row < 11; row++) {
        sStatRow& r = gFrameStatRows[row];
        r.mSlot = frame & 0xF;
        if (r.mSlot == 0) {
            u32 max;
            u32 sample;
            u32 k;
            u32 sum = 0;
            for (k = 0; k < 16; k++) {
                sample = r.mSamples[k];
                max = r.mMax;
                r.mMax = max > sample ? max : sample;
                sum += sample;
            }
            r.mAverage = sum >> 4;
        }
        r.mSamples[r.mSlot] = 0;
    }
}

void cSceneRenderer::renderFrame() {
    cViewer* overlay;
    bool draw;
    if (gRenderParams) {
        renderParamsApplyToViews(gRenderParams);
    }
    frameBegin();
    if (gDrawingEnabled) {
        cullListsFillFromPools();
        u32 count = gNumLocalViews;
        for (u32 i = 0; i < count; i++) {
            gDrawnPlayerIndex = i;
            cViewer* view = getView(i);
            if (view) {
                renderView(view);
            }
        }
        cullListsClose();
    }
    int saved = tevExchangeColourScale(0);
    draw2dBegin(2, 1);
    quadtreeDrawDebug();
    updateHudViews();
    drawViewBorders(gFullScreenView, 0);
    tevExchangeColourScale(saved);
    cProfileCounterManager::get().update();
    if (gGame.mbFrontend) {
        gFrontendPageStack.draw();
        if (gFrameSaveWanted) {
            gFrameSaveWanted = 0;
            sTexture* image = frameCopyFindSlotByKey(gGame.mpWorldRenderer, -1);
            if (image) {
                frameCopyReleaseSlot(gGame.mpWorldRenderer, image, -1);
            }
            drawHud(-1);
        }
        if ((gSaveData.mStatus & 0x160) && !gVideoPlayer.mMode) {
            sTexture* image = frameCopyFindSlotByKey(gGame.mpWorldRenderer, -1);
            if (image) {
                drawSplash(image, 0x1D);
            }
        }
    }
    overlay = gFullScreenView;
    if (gHomeMenuUp) {
        draw = false;
        if (!gLevelSettings->mpHud[0] || !hudIsAnyMenuOpen()) {
            draw = true;
        }
        if (draw) {
            viewMakeCurrent(overlay);
        }
        homeButtonDraw(draw);
        if (draw) {
            viewClearCurrent(overlay);
        }
    } else {
        viewMakeCurrent(overlay);
        homeButtonDrawIcon();
        viewClearCurrent(overlay);
        cControllerWatcher::get().update();
    }
    cViewer* uiView = gFullScreenView;
    viewMakeCurrent(uiView);
    cCheatCodeReaderBase::sInstance->drawOverlay();
    gxResetToDefaultDrawState();
    viewClearCurrent(uiView);
    frameDrawFinish();
    updateFrameStats();
    frameEnd();
    worldReleaseCellsOutsideRequests(gWorld);
}

void cSceneRenderer::drawStringDebugFrame() {
    gMoviePlayer->draw();
    drawStringDebug(gMoviePlayer->mPaused);
    draw2dBegin(2, 1);
    quadtreeDrawDebug();
}

void cSceneRenderer::drawStringDebug(u8) {
    sFont* font;
    sFont* debugFont;
    f32 margin;
    u32 lines = 2;
    for (u32 i = 0; i < 2; i++) {
        if (kNeedsOption[i] && !(gSaveData.mOptions.mFlags & 2)) {
            continue;
        }
        if (!gProbeTableLoaded[i]) {
            return;
        }
        font = gFontTable.getFont(kFontIds[i]);
        f32 lineHeight = 16.0f;
        if (font) {
            s16 height = (s16)((f32)font->mHeight * font->mScale);
            lineHeight = height;
        }
        sVec2 zero;
        sVec2 topLeft;
        sVec2 bottomRight;
        zero.x = 0.0f;
        zero.y = 0.0f;
        margin = 48.0f;
        topLeft.x = margin;
        topLeft.y = 416.0f - lines * lineHeight;
        bottomRight.x = 640.0f - margin;
        bottomRight.y = 480.0f;
        sTextEntry entry = *stringTableGetEntry(&gStrings[i], gProbeStringIndex[i]);
        f32 secondsPerFrame = gMoviePlayer->mSecondsPerFrame;
        gProbeTableSeconds[i] = (f32)gMoviePlayer->mFrame * secondsPerFrame;
        if (gProbeTableSeconds[i] >= gProbeNextStringSeconds[i]) {
            f32 seconds = 0.0f;
            do {
                if ((u32)++gProbeStringIndex[i] >= gStrings[i].mCount) {
                    gProbeStringIndex[i]--;
                    break;
                }
                entry = *stringTableGetEntry(&gStrings[i], gProbeStringIndex[i]);
                seconds = textEntryGetShownSeconds(&entry, gGame.mLanguage);
            } while (seconds < 0.0f);
            gProbeNextStringSeconds[i] += seconds;
        }
        if (entry.mpText && font) {
            u32 height = textMeasureWideHeight(font, &topLeft, &bottomRight, entry.mpText);
            u32 step = (u32)lineHeight;
            if ((height + (step >> 1)) / step > 2) {
                topLeft.y -= lineHeight;
            }
        }
        if (cCheatCodeReader::sInstance->mField4C) {
            debugFont = gFontTable.getFont(4);
            if (debugFont) {
                f32 pos[2] = {25.0f, 0.0f};
                pos[1] = 70.0f * (f32)i + 50.0f;
                textDrawNarrowFormatted(debugFont, pos, gProbeColour, "String ID - %d", gProbeStringIndex[i]);
                pos[1] += 15.0f;
                textDrawNarrowFormatted(debugFont, pos, gProbeColour, "Total Time - %.1f  ", gProbeTableSeconds[i]);
                pos[1] += 15.0f;
                f32 shown = textEntryGetShownSeconds(&entry, gGame.mLanguage);
                textDrawNarrowFormatted(debugFont, pos, gProbeColour, "String Time - %.1f", shown);
                pos[1] += 15.0f;
                textDrawNarrowFormatted(debugFont, pos, gProbeColour, "Next Strings Time - %.1f", gProbeNextStringSeconds[i]);
            }
        }
#if BUILD_VERSION == BW2_JP
        // JP: the movie's own font, centred at a fixed point: captions at the top, subtitles at the bottom
        if (i == 1) {
            zero.x = 320.0f;
            zero.y = 82.0f;
        } else {
            zero.x = 320.0f;
            zero.y = 382.0f;
        }
        s32 glyphSpacing = kTextMultiByteGlyphSpacing;
        s32 lineGap = gBitmapFontLineGapExtra;
        kTextMultiByteGlyphSpacing = 1;
        gBitmapFontLineGapExtra = 1;
        sFont* movieFont = cFontTable::getMovieFont();
        if (movieFont && gProbeStringIndex[i] >= 0) {
            textDrawWide(movieFont, entry.mpText, &zero, (sU8Color*)gProbeColour, 1, gDrawLayerCount, 0);
        }
        kTextMultiByteGlyphSpacing = glyphSpacing;
        gBitmapFontLineGapExtra = lineGap;
#else
        if (font && gProbeStringIndex[i] >= 0) {
            textDrawInBox(font, entry.mpText, &topLeft, &bottomRight, &zero, gProbeColour, gDrawLayerCount, 1);
        }
#endif
    }
}

void loadStrings(const char* name, int slot) {
    gProbeTableSeconds[slot] = 0.0f;
    gProbeStringIndex[slot] = 0;
    gProbeTableLoaded[slot] = 0;
    gProbeTableLoaded[slot] = stringTableLoad(&gStrings[slot], "data/strings", name, 0x55378008 + slot);
    if (gProbeTableLoaded[slot]) {
        sTextEntry entry = *stringTableGetEntry(&gStrings[slot], gProbeStringIndex[slot]);
        gProbeNextStringSeconds[slot] = textEntryGetShownSeconds(&entry, gGame.mLanguage);
    }
}

void freeStrings() {
    for (int i = 1; i >= 0; i--) {
        if (gProbeTableLoaded[i]) {
            stringTableFree(&gStrings[i]);
            gProbeTableLoaded[i] = 0;
        }
    }
}

// split screen: more than one player and not online; the views sit side by side on a wide screen, else stacked
void cSceneRenderer::setLocalPlayers(int multi) {
    s32 count = gGame.mNumPlayers;
    if (count > 1 && multi) {
        if (gSaveData.mOptions.mBits.wide == 1) {
            setViews(multi ? count : 1, 1);
        } else {
            setViews(multi ? count : 1, 2);
        }
    } else {
        setViews(multi ? count : 1, 0);
    }
}

// gives the player its screen object
static inline void setPlayerView(cPlayerControllerView* player, cPlayerInput* view) {
    player->mpScreen = view;
    player->mControlFlags = 1;
}

void cSceneRenderer::setupLevel(cLevelSettingsView* level) {
    gDrawingEnabled = 1;
    if (gWorld) {
        delete gWorld;
        gWorld = 0;
    }
    gGame.mNumPlayers = level->mNumPlayers;
    if (gGame.mIsNetworkGame) {
        setLocalPlayers(0);
    } else {
        setLocalPlayers(1);
    }
    if (gGame.mIsNetworkGame) {
        controllersCreate(gPlayerControllers, 1, gDrawnPlayerIndex);
    } else {
        controllersCreate(gPlayerControllers, gGame.mNumPlayers, 0);
    }
    for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
        if (gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i]) {
            setPlayerView(gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i], gPlayerViews[i]);
        }
    }
    if (gGame.mbMenuLevel) {
        freelistSizes(level)->numParticleCells = 1;
        freelistSizes(level)->mObjectBytes = 0xB040;
        freelistSizes(level)->numBezierDecals = 1;
        freelistSizes(level)->numDecals = 1;
        gLevelHasWorld = 0;
    } else {
        // pool sizes of the world: split screen (more than one local player, offline) doubles them; online play keeps
        // the single-player sizes (2 players: 400 / 96 / 24 against 800 / 192 / 48)
        u32 objects = 400;
        u32 troops = 96;
        u32 groups = 24;
        if (level->mNumPlayers > 1 && !gGame.mIsNetworkGame) {
            objects = 800;
            troops = 192;
            groups = 48;
        }
        freelistSizes(level)->numParticleCells = troops;
        freelistSizes(level)->numParticleGrids = groups;
        freelistSizes(level)->mObjectBytes = objects * 0x11A0;
        gLevelHasWorld = 1;
        gLimitWorldTiles = 0;
    }
    gWorld = new cWorld(level->mpFreelistSettings);
    gWorld->setTerrainBytes(level->mMaxTerrainMemory << 10);
    gActiveLog->setFreelistFullHandlers(1);
    f32 medium = level->mQuadtreeRadiusMedium;
    f32 small = level->mQuadtreeRadiusSmall;
    gWorld->setQuadtreeRadii(small, medium);
    freeStrings();
}

void cSceneRenderer::createRenderTargets() {
    createRenderTargetHeap(gLevelSettings->mRenderToTextureMemory << 10, gLevelSettings->mRenderToTextureUseMem1 != 0);
    u32 size = getRenderParams()->mBumpTextureSize;
    gBumpRenderTarget = new cRenderTarget(size, size);
    gScreenCopyTarget = new cScreenCopyTarget();
}

void cSceneRenderer::destroyRenderTargets() {
    if (gBumpRenderTarget) {
        delete gBumpRenderTarget;
        gBumpRenderTarget = 0;
    }
    if (gScreenCopyTarget) {
        delete gScreenCopyTarget;
        gScreenCopyTarget = 0;
    }
    deleteRenderTargets();
    destroyRenderTargetHeap();
}

// the level settings' mip bias
static inline f32 mipBiasOf(const cLevelSettingsView* settings) {
    return settings->mMipBias;
}

void cSceneRenderer::loadLevel(cLevelSettingsView* level, const cFxString8& name, cLoadingScreen* screen, int steps) {
    const char* path = "Data/CompoundFiles";
    cLoadProgressScope progress;
    int file = openGameFile(path, name.chars(), 1);
    if (file >= 0) {
        progress.begin(screen, steps, getGameFileSize(file));
        closeGameFile(file);
    }
    f32 mipBias = mipBiasOf(gLevelSettings);
    gWorld->load(path, name.chars(), "", "", "", 0, 0, mipBias);
}

void destroyWorld() {
    if (gWorld) {
        delete gWorld;
        gWorld = 0;
    }
}

bool isSphereVisible(const sVector4* sphere, int checkSize, f32 radius) {
    sVector4 probe;
    psCopyVec4(&probe, sphere);
    probe.w = radius;
    u32 count = gNumLocalViews;
    for (u32 i = 0; i < count; i++) {
        if (frustumClassifySphere(&getView(i)->mFrustum, &probe)) {
            if (checkSize) {
                return isSphereBigEnough(sphere, i, radius);
            }
            return true;
        }
    }
    return false;
}

bool isSphereBigEnough(const sVector4* sphere, u32 viewIndex, f32 radius) {
    sVector4 probe;
    psCopyVec4(&probe, sphere);
    probe.w = radius;
    f32 box[4];
    viewGetSphereScreenRect(getView(viewIndex), &probe, box);
    return box[2] - box[0] > 1.0f;
}

bool isSphereInFrustum(int always, const sVector4* sphere, int checkSize, f32 radius) {
    sVector4 probe;
    psCopyVec4(&probe, sphere);
    probe.w = radius;
    u32 count = gNumLocalViews;
    for (u32 i = 0; i < count; i++) {
        int inside;
        if (!always && radius <= 0.0f) {
            inside = 0;
        } else {
            inside = frustumClassifySphere(&gFrusta[i], &probe);
        }
        if (inside) {
            if (always && checkSize) {
                return isSphereBigEnough(sphere, i, radius);
            }
            return true;
        }
    }
    return false;
}

void cSceneRenderer::setRenderEnabled(bool enabled) {
    gDrawingEnabled = enabled;
}

void cSceneRenderer::pauseRendering() {
    renderParamsSetEnabled(gRenderParams, 0);
    gFrameCopyEnabled = 0;
    u32 mode = gPauseAramArenaBase;
    setRenderEnabled(gGame.controllerLost());
    textureCacheAramSetArena(mode, 0x145000);
}

void cSceneRenderer::resumeRendering() {
    aramWaitForTransfers();
    setRenderEnabled(1);
    textureCacheAramReleaseArena();
    renderParamsSetEnabled(gRenderParams, 1);
    gFrameCopyEnabled = 1;
}

void cSceneRenderer::initGraphics() {
    textureCacheTableCreate(0x80);
    textureCacheAramInit(0x1A9000, 0x40);
}

void cSceneRenderer::shutdownGraphics() {
    textureCacheAramReleaseArena();
    textureCacheAramShutDown();
    textureCacheTableDestroy();
}

void cSceneRenderer::registerTextures() {
    textureCacheTableRegisterName("MAP_C1_GAUNTLET", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_OnPatrol", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_POA", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_SOSMASH", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WarThaw", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WBR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1M1", 'TCAM');
    textureCacheTableRegisterName("MAP_C1M3", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BLACKGOLD", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_EXODUS", 'TCAM');
    textureCacheTableRegisterName("MAP_C2M1", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_CS", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_HFP", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_XDAY", 'TCAM');
    textureCacheTableRegisterName("MAP_C3M2", 'TCAM');
    textureCacheTableRegisterName("MAP_C3M3", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_BOTRS", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_RTX", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_SOFVS", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_US", 'TCAM');
    textureCacheTableRegisterName("MAP_S2", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_GLET_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_GLET_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_GLET_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_GLET_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_OP_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_OP_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_OP_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_OP_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_POA_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_POA_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_POA_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_POA_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_SAM_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_SAM_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_SAM_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_SAM_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_TT_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_TT_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_TT_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_TT_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WBR_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WBR_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WBR_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WBR_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WT_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WT_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WT_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_WT_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_B_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_B_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_B_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C1_B_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BG_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BG_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BG_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BG_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BH_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BH_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BH_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_BH_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_EX_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_EX_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_EX_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_EX_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_GS_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_GS_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_GS_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C2_GS_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_CS_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_CS_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_CS_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_CS_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_DB_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_DB_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_DB_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_DB_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_HFP_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_HFP_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_HFP_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_HFP_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_PTP_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_PTP_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_PTP_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_PTP_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_XDAY_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_XDAY_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_XDAY_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C3_XDAY_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_BOTRS_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_BOTRS_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_BOTRS_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_BOTRS_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_RTX_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_RTX_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_RTX_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_RTX_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_SOFVS_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_SOFVS_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_SOFVS_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_SOFVS_TR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_US_BL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_US_BR", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_US_TL", 'TCAM');
    textureCacheTableRegisterName("MAP_C4_US_TR", 'TCAM');
    textureCacheTableRegisterName("DirectionArrow", 'TCAM');
    textureCacheTableRegisterName("LOG_BOX", 'TCAM');
    textureCacheTableRegisterName("MAP_ARROWS", 'TCAM');
    textureCacheTableRegisterName("MAP_BOARDER_01", 'TCAM');
    textureCacheTableRegisterName("MAP_GAMEPAD_01", 'TCAM');
    textureCacheTableRegisterName("MAP_L_R", 'TCAM');
    textureCacheTableRegisterName("MAP_VIEWER_01", 'TCAM');
    textureCacheTableRegisterName("OBJECT_BAR", 'TCAM');
    textureCacheTableRegisterName("RADAR_BUBBLE", 'TCAM');
    textureCacheTableRegisterName("HUD_CONTROLS", 'TCAM');
    textureCacheTableRegisterName("D_PAD_BG", 'TCAM');
    textureCacheTableRegisterName("Loading", 'TCAM');
    textureCacheTableRegisterName("Loading_bar", 'TCAM');
    textureCacheTableRegisterName("Load_Backdrop", 'TCAM');
}

void cSceneRenderer::shutdownTextures() {
    textureCachesUpdateStale(5);
}
