// The controller watcher that pauses the game while a Wii Remote is missing or mismatched, the widget slot used by the
// screen class of cGUIPage, and the loader for the game's dynamic modules (zlib, HOME Button Menu).
#include "game/net/cGUIWidgetSlot.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cModuleLoader.h"
#include "game/net/cGame.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/game_globals.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/net/game_calls.h"
#include "game/net/os_time.h"
#include "game/cFontTable.h"
#include "game/cProbeHit.h"
#include "game/gamefile_calls.h"
#include "game/cFont.h"
#include "game/cHUD.h"
#include "game/drawState.h"
#include "game/video.h"
#include "game/wiimoteSpeaker.h"
#include "game/cViewControls.h"

// ---- widget slot ----

cGUIWidgetSlot::cGUIWidgetSlot() {
    mpWidget = 0;
    mpPending = 0;
    mpContext = 0;
}

bool cGUIWidgetSlot::holds(const cGUIWidget* widget) const {
    return mpPending == widget;
}

void cGUIWidgetSlot::assign(void* context, cGUIWidget* widget) {
    mpContext = context;
    mpPending = widget;
}

// the state through a non-const reference
void cGUIWidgetSlot::apply(sGUIState& state) {
    if (mpWidget) {
        mpWidget->mState = state;
        mpWidget->onUpdate(mpContext);
    } else if (mpPending) {
        mpWidget = mpPending;
        mpWidget->onOpen(mpContext);
        mpWidget->mState = state;
        mpWidget->onUpdate(mpContext);
    }
}

int cGUIWidgetSlot::evaluate() {
    if (mpWidget) {
        return mpWidget->handlePointer(mpContext);
    }
    return 0;
}

void cGUIWidgetSlot::notify() {
    if (mpWidget) {
        mpWidget->renderOffscreen(mpContext);
    }
}

// the state through a non-const reference
void cGUIWidgetSlot::update(sGUIState& state) {
    if (mpWidget) {
        mpWidget->mState = state;
        mpWidget->onRender(mpContext);
    }
}

void cGUIWidgetSlot::release() {
    if (mpWidget) {
        mpWidget->onClose(mpContext);
        mpWidget = 0;
    }
    mpPending = 0;
    mpContext = 0;
}

// ---- controller watcher ----

#define SETTLE_FRAMES 30                    // frames a reading has to hold
#define CONTROLLER_PLAYERS 2                // 2 players: the pause marks the first two local players and controllers

cControllerWatcher::cControllerWatcher() : mPaused(0), mIdle(1), mShown(0), mLastProblem(0) {
    mSlots.mMaskA = 1;                      // 1 player: only Wii Remote channel 0 is expected (bit 0)
    mSlots.mMaskB = 1;
    mSlots.mCount = 1;
    mSlots.mValue = 1;
}

#if BUILD_VERSION >= BW2_EU
static u8 sSavedFrameCopyEnabled;   // EU: gFrameCopyEnabled while the watcher has the game paused
#endif

cControllerWatcher& cControllerWatcher::get() {
    static cControllerWatcher sInstance;          // guard
    return sInstance;
}

void cControllerWatcher::update() {
    if (mIdle && !mPaused) {
        return;
    }
#if BUILD_VERSION >= BW2_EU
    gFrameCopyEnabled = 0;   // EU
#endif
    cViewer* context;
    int problem = 0;
    int ready = 0;
    if (mSlots.getReadyMask()) {
        problem = 1;
        ready = 1;
    } else if (mSlots.getMismatchMask(mSlots.mValue)) {
        problem = 1;
    }
    context = gFullScreenView;
    int locked = 0;
    if (problem) {
        if (!mPaused) {
            if (settle(ready)) {
                locked = pause(context, 0);
            }
        }
        mLastProblem = OSGetTime();
    } else if (!problem) {
        if (mCountMismatch) {
            mCountMismatch--;
        }
        if (mCountReady) {
            mCountReady--;
        }
        if (mPaused) {
            static OSTime sHold = (OS_TIMER_CLOCK / 1000) * 1000;       // guard: one second
            if (OSGetTime() >= mLastProblem + sHold || mShown == 0) {
                locked = resume(context, 0);
            }
        }
    }
    if (mPaused) {
        if (problem) {
            ready = settle(ready);
        } else {
            ready = mShown;
        }
        mShown = ready;
        if (!gGame.mIsNetworkGame && context) {
            if (!locked) {
                viewMakeCurrent(context);
                locked = 1;
            }
            if (!(gLevelSettings && gLevelSettings->mpHud[0] && hudIsAnyMenuOpen())) {
                videoDrawTextureOverOutput(0xFF);
            }
        }
        if (ready) {
            if (!locked) {
                viewMakeCurrent(context);
                locked = 1;
            }
            drawMessage(ready);
        }
    }
    if (locked) {
        viewClearCurrent(context);
    }
}

int cControllerWatcher::pause(void* context, int locked) {
    cPlayerControllerView* player;
    mPaused = 1;
#if BUILD_VERSION >= BW2_EU
    sSavedFrameCopyEnabled = gFrameCopyEnabled;
    gFrameCopyEnabled = 0;
#endif
    if (!gGame.mIsNetworkGame) {
        mSavedMode = gGame.mpGameLoop->mOverride;
        if (mSavedMode == -1) {
            mSavedMode = gGame.mpGameLoop->mMode;
        }
        if (mSavedMode != -1) {
#if BUILD_VERSION >= BW2_EU
            driverSetNextMode(gGame.mpGameLoop, 3, 1);
#else
            driverSetNextMode(gGame.mpGameLoop, 3);
#endif
        }
        if (context) {
            if (!locked) {
                viewMakeCurrent((cViewer*)context);   // the members take void* (cControllerWatcher.h)
                locked = 1;
            }
            if (!(gLevelSettings && gLevelSettings->mpHud[0] && hudIsAnyMenuOpen())) {
                gFrameCopyEnabled = 0;
                videoCopyFrameRepeated(4);
            }
        }
    }
#if BUILD_VERSION >= BW2_EU
    gControllerTable.mpController[0]->mHomeButtonOnlyMask |= HOME_ONLY_WATCHER;
    gControllerTable.mpController[1]->mHomeButtonOnlyMask |= HOME_ONLY_WATCHER;
#else
    gControllerTable.mpController[0]->mbHomeButtonOnly = 1;
    gControllerTable.mpController[1]->mbHomeButtonOnly = 1;
#endif
    for (u32 i = 0; i < CONTROLLER_PLAYERS; i++) {
        player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
        if (player) {
            if (player->mFreezeFlags == 0) {
                controlsClearOutputs(player->mpScreen);
            }
            player->mFreezeFlags |= 0x20;
        }
    }
    return locked;
}

int cControllerWatcher::resume(void* context, int locked) {
    mPaused = 0;
#if BUILD_VERSION >= BW2_EU
    gFrameCopyEnabled = sSavedFrameCopyEnabled;
#endif
    if (!gGame.mIsNetworkGame) {
        gFrameCopyEnabled = 1;
        if (mSavedMode == 3) {
            if (!locked) {
                viewMakeCurrent((cViewer*)context);   // the members take void* (cControllerWatcher.h)
                locked = 1;
            }
            if (!(gLevelSettings->mpHud[0] && hudIsAnyMenuOpen())) {
                videoCopyFrameRepeated(4);
            }
            gFrameCopyEnabled = 0;
        }
        if (mSavedMode != -1) {
#if BUILD_VERSION >= BW2_EU
            driverSetNextMode(gGame.mpGameLoop, mSavedMode, 2);
#else
            driverSetNextMode(gGame.mpGameLoop, mSavedMode);
#endif
        }
    }
#if BUILD_VERSION >= BW2_EU
    gControllerTable.mpController[0]->mHomeButtonOnlyMask &= ~HOME_ONLY_WATCHER;
    gControllerTable.mpController[1]->mHomeButtonOnlyMask &= ~HOME_ONLY_WATCHER;
#else
    gControllerTable.mpController[0]->mbHomeButtonOnly = 0;
    gControllerTable.mpController[1]->mbHomeButtonOnly = 0;
#endif
    for (u32 i = 0; i < CONTROLLER_PLAYERS; i++) {
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
        if (player) {
            player->mFreezeFlags &= ~0x20;
        }
    }
    wiimote_speaker_reinitialize();
    return locked;
}

// Keeps the two counters (reading 'ready' counts one up and the other down, 'mismatch' the reverse) and says which one
// has won: 0 undecided, 1 ready, 2 mismatch.
int cControllerWatcher::settle(int ready) {
    int result = 0;
    if (ready) {
        if (mCountReady < SETTLE_FRAMES) {
            mCountReady++;
        } else if (mCountMismatch) {
            mCountMismatch--;
        }
    } else {
        if (mCountMismatch < SETTLE_FRAMES) {
            mCountMismatch++;
        } else if (mCountReady) {
            mCountReady--;
        }
    }
    if (mCountReady + mCountMismatch > SETTLE_FRAMES / 2) {
        if (mCountMismatch > mCountReady) {
            result = 2;
        } else if (mCountMismatch < mCountReady) {
            result = 1;
        } else {
            result = ready ? 1 : 2;
        }
    }
    return result;
}

void cControllerWatcher::drawMessage(u32 kind) {
    if (kind) {
        sTextEntry entry;
        sVec2 boxTopLeft = {-200.0f, 180.0f};
        sVec2 boxBottomRight = {840.0f, 300.0f};
        drawStateSetDepthTest(0);
        drawStateSetBlendMode(1);
        u8 shade[4];
        shade[0] = 0;
        shade[1] = 0;
        shade[2] = 0;
        shade[3] = 196;
        draw2dFillRectFloats(&boxTopLeft, &boxBottomRight, (u16)(gDrawLayerCount - 1), shade);
#if BUILD_VERSION >= BW2_EU
        // EU: 10 units wider for the longer translations
        sVec2 textTopLeft = {45.0f, 205.0f};
        sVec2 textBottomRight = {595.0f, 290.0f};
#else
        sVec2 textTopLeft = {50.0f, 205.0f};
        sVec2 textBottomRight = {590.0f, 290.0f};
#endif
        sVec2 align = {0.0f, 0.0f};
        if (kind == 1) {
            entry = *gMissionData->getTextAux(95);
        } else {
            entry = *gMissionData->getTextAux(96);
        }
#if BUILD_VERSION == BW2_JP
        // JP: no outline
        textDrawInBox(gFontTable.mpFonts[3], entry.mpText, &textTopLeft, &textBottomRight, &align, gProbeColour, gDrawLayerCount, 1);
#else
        textDrawInBoxOutlined((sFont*)gFontTable.mpFonts[3], entry.mpText, &textTopLeft, &textBottomRight, &align, gProbeColour,
                    (const u8*)&kColourByteBlack, gDrawLayerCount, 1);
#endif
    }
}

// ---- module loader ----

struct sModuleSymbol {
    const char* mName;
    void* mpSlot;                           // filled with the module's function
};

extern void* gHBMCreate;                  // HOME Button Menu: HBMCreate .. HBMUpdateSound
extern void* gHBMDelete;
extern void* gHBMInit;
extern void* gHBMCalc;
extern void* gHBMDraw;
extern void* gHBMGetSelectBtnNum;
extern void* gHBMSetAdjustFlag;
extern void* gHBMCreateDvdSound;
extern void* gHBMUpdateSound;

static sModuleSymbol sZlibSymbols[3] = {
    {"inflateInit2_", &gInflateInit2},
    {"inflateEnd", &gInflateEnd},
    {"inflate", &gInflate},
};

static sModuleSymbol sHomeButtonMenuSymbols[9] = {
    {"HBMCreate", &gHBMCreate},
    {"HBMDelete", &gHBMDelete},
    {"HBMInit", &gHBMInit},
    {"HBMCalc", &gHBMCalc},
    {"HBMDraw", &gHBMDraw},
    {"HBMGetSelectBtnNum", &gHBMGetSelectBtnNum},
    {"HBMSetAdjustFlag", &gHBMSetAdjustFlag},
    {"HBMCreateDvdSound", &gHBMCreateDvdSound},
    {"HBMUpdateSound", &gHBMUpdateSound},
};

cModuleLoader::cModuleLoader() {
    mpHomeButtonMenu = 0;
    mpZlib = 0;
}

cModuleLoader::~cModuleLoader() {}

void cModuleLoader::load(int zlibOnly) {
    char folder[256];
    char path[256];
#if BUILD_VERSION == BW2_JP
    const char* configuration = "FinalReleaseJAP";   // JP: the Japanese build's modules
#elif BUILD_VERSION == BW2_EU
    const char* configuration = "FinalReleasePAL";   // EU: the PAL build's modules
#else
    const char* configuration = "FinalRelease";
#endif
    sprintf(folder, "DLL\\%s", configuration);
    if (mpList == 0) {
        sprintf(path, "%s\\BW2.sel", folder);
        rsoLoadListAndMakeJumpCode(this, path, 8);
    }
    if (mpZlib == 0) {
        sprintf(path, "%s\\wiizLib.rso", folder);
        mpZlib = rsoLoadModule(this, path, 0, 2, 4);
        rsoBindSymbolTable(mpZlib, sZlibSymbols, 3, 1);
    }
    if (zlibOnly == 0 && mpHomeButtonMenu == 0) {
        sprintf(path, "%s\\HomeButtonMenu.rso.gz", folder);
        mpHomeButtonMenu = rsoLoadModule(this, path, 0, 4, 4);
        rsoBindSymbolTable(mpHomeButtonMenu, sHomeButtonMenuSymbols, 9, 1);
    }
}

// (static initialiser)
cModuleLoader gDllLoader;
