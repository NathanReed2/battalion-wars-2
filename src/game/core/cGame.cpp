// cGame: the game application object. It builds the engine objects, runs the load / play state machine and
// sets up the network session and its receive buffers. Also the battle-chatter filter and the debug skip command.
#define CGROWPOOLLIST_INLINE_USE
#pragma sym on
// the two filters first
#include "game/net/cArmyVoiceFilter.h"
#include "game/net/cArmyTextureFilter.h"
#include "game/net/cGame.h"
#include "game/cWorldRenderer.h"
#include "game/cFrontendPageStack.h"
#include "game/cBootSequence.h"
#include "game/net/cCoopMarkers.h"
#include "game/net/game_calls.h"
#include "game/cDestroyableObject.h"
#include "game/cCameraFade.h"
#include "game/cStringTemp.h"
#include "game/cTroopVoiceMessageQueuePool.h"
#include "game/net/game_globals.h"
#include "game/cCameraManager.h"
#include "game/net/cSaveData.h"
#include "game/net/cGameLoop.h"
#include "game/net/cPlayerControllerView.h"
#include "game/cSceneRenderer.h"
#include "game/cViewer.h"
#include "game/net/cControllerSlots.h"
#include "game/net/cControllerWatcher.h"
#include "game/net/cModuleLoader.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/cMoviePlayer.h"
#include "game/net/cPageManager.h"
#include "game/net/cEntityPostLoadVisitor.h"
#include "game/net/cEntityLevelStartVisitor.h"
#include "game/net/cPlayerInput.h"
#include "game/cCamera.h"
#include "game/net/cPlayerControllers.h"
#include "game/cCheatCodeReader.h"
#include "game/cWorld.h"
#include "game/net/cPathWorld.h"
#include "game/cPathWorldInl.h"
#include "game/net/cOrderLinkManager.h"
#include "game/cGrowPoolLists.h"
#include "game/cUpdateHandle.h"
#include "game/cWorldObjectPoolEntry.h"
#include "game/sPageEntry.h"
#include "game/cGrowPoolList.h"
#include "game/cLevelLoader.h"
#include "game/net/cFreelistLog.h"
#include "game/cProfileCounterManager.h"
#include "game/cResourceManager.h"
#include "game/net/cLoadingScreen.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObjectTable.h"
#include "game/net/cMissionData.h"
#include "game/net/cNandQueue.h"
#include "game/net/mp_wrappers.h"
#include "game/net/netheap.h"
#include "game/cFxStringBuf.h"
#include "game/cSizeClassPool.h"
#include "game/cMemTag.h"
#include "game/sScriptManagerHolder.h"
#include "game/cReflectionManager.h"
#include "game/cClassDescriptor.h"
#include "game/cEntity.h"
#include "game/cFontTable.h"
#include "game/cFxString.h"
#include "game/cFilePath.h"
#include "revolution/OS.h"
#include "game/cBatchArrayPool.h"
#include "game/cHUD.h"
#include "game/cHardwarePad.h"
#include "game/cLog.h"
#include "game/cPickup.h"
#include "game/cPoolListRegistry.h"
#include "game/cRenderParams.h"
#include "game/cViewControls.h"
#include "game/drawState.h"
#include "game/gcnARAMResourceManager.h"
#include "game/homeButton.h"
#include "game/soundEngine.h"
#include "game/textureLayer.h"
#include "game/video.h"
#include "game/wiimoteSpeaker.h"

extern cArmyTextureFilter* gTextureSkipFilter;

extern "C" int sprintf(char*, const char*, ...);
extern "C" int strcmp(const char*, const char*);
extern "C" char* strcpy(char*, const char*);
extern "C" char* strcat(char*, const char*);

static void bootStage0();
static void bootStage1();
static void bootStage2();
static void bootStage3();
static void bootStage4();

static const sBootTask kBootTasks[5] = {
    {bootStage0, 150, true},
    {bootStage1, 10, false},
    {bootStage2, 150, true},
    {bootStage3, 700, true},
    {bootStage4, 40, false},
};

#if BUILD_VERSION == BW2_EU
static const char* const kLoadingPaths[1] = {"data/Loading"};                           // EU: no end marker
#else
static const char* const kLoadingPaths[2] = {"data/Loading", 0};
#endif
#if BUILD_VERSION == BW2_EU
const char* kLanguageNames[6] = {"UK", "French", "German", "Spanish", "Italian", "Japanese"};        // EU: UK English
#else
const char* kLanguageNames[6] = {"English", "French", "German", "Spanish", "Italian", "Japanese"};
#endif

cGame gGame;
cPlayerInput* gPlayerViews[4];                  // 2 players: the code uses views 0 and 1 only
cArmyVoiceFilter gCommsFilter;
void* gCheatScanView;
cMissionData* gMissionData;
f32 gActivity;
u32 gDrawnPlayerIndex;                               // is empty: gSkipCommand (8 bytes) is 8-aligned
cArmyTextureFilter gSkipCommand;
cPlayerControllers* gPlayerControllers;

void cArmyVoiceFilter::set(int slot, int army) {
    char armyLetters[7] = {'W', 'X', 'T', 'S', 'U', 'M', 'A'};
    char variantLetters[7] = {0, 0, 0, 0, 'L', 0, 0};
    if (army == -1) {
        mArmyCode[slot] = 0;
        mVariantCode[slot] = 0;
    } else {
        mArmyCode[slot] = armyLetters[army];
        mVariantCode[slot] = variantLetters[army];
        mActive = 1;
    }
}

bool cArmyVoiceFilter::hasCode(s8 code) const {
    for (int i = 0; i < 4; i++) {
        if (code == mArmyCode[i] || code == mVariantCode[i]) {
            return true;
        }
    }
    return false;
}

bool cArmyVoiceFilter::accepts(const sCommsMessage* message) {
    const char* cues[23] = {
        "CALL",   "ATTACK", "SEEARM", "SEEAIR",     "OBSEEN",  "TAKING",  "FLGWON", "FLGLST",
        "COVER",  "CTSOLD", "BANTER", "WAIT",       "GUARD",   "SENT",    "HELIPAD", "HARD",
        "SEEGUNSHIP", "BAZOOKA", "SEEFLAME", "FLANK", "CANTCARRY", "DISAPP", "SEEBOMBER",
    };
    if (message->mTag == 0x4356) {
        if (!mActive) {
            return false;
        }
        if (!hasCode(message->mArmyCode)) {
            char name[32];
            u32 i = 0;
            while (message->mCue[i] != 0 && message->mCue[i] != '_' && i < 31) {
                name[i] = message->mCue[i] & ~0x20;
                i++;
            }
            name[i] = 0;
            for (u32 k = 0; k < 23; k++) {
                if (strcmp(name, cues[k]) == 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

// the player's view slot; both slots collapse to 0 in a network game
static inline cPlayerControllerView* playerSlot(u32 i) {
    return gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : i];
}

void cGame::init() {
#if BUILD_VERSION >= BW2_EU
    resetStartHelperThread(gResetHandler);          // EU: the reset/power watcher starts first
#endif
    fileMountOsVolume();
    cReflectionManager::get().orderClasses();
    drawStateSetDebugMode(0);
    gSceneRenderer.setViews(1, 0);
    clearScreens();
    mpNetGlue = new (gGameTag, 1) cNetPlatform;
    void* heap = heapAlloc(0x80000, 0, 4);
    mpSession = new (gGameTag, 1) cNetGame(mpNetGlue, heap, 0x80000);
    reservedA();
    gDllLoader.load(1);
    mpBootSequence = new (gGameTag, 1) cBootSequence(kBootTasks, 5);
    resetStartGlobalHelperThread();
    mpBootSequence->run();
    mpLevelLoader = new (gGameTag, 1) cLevelLoader;
    {
#if BUILD_VERSION == BW2_JP
        cStringTemp language(kLanguageNames[5]);    // JP: the Japanese level files
#else
        cStringTemp language(kLanguageNames[0]);
#endif
        mpLevelLoader->select(reinterpret_cast<const cFxString*>(&language));
    }
    mpMissionInfo = 0;
    void* pool = operator new(0xC0, gGameTag, 0);
    if (pool) {
        pool = __ct__12cPageManagerFv(pool);
    }
    mpPageManager = (cPageManager*)pool;
    void* lists = operator new(0x10, gGameTag, 0);
    if (lists) {
        __ct__18cPlayerControllersFv(lists);
    }
    controllersConfigure(gPlayerControllers, 1);
    new (gGameTag, 0) cCheatCodeReader;     // sets cCheatCodeReaderBase::sInstance
    explosionCreateGlobalState();
    mpGameLoop = new (gGameTag, 0) cGameLoop;
    mpWorldRenderer = new (gGameTag, 0) cWorldRenderer;
    cCheatCodeReaderBase::sInstance->initialise();
    poolsInit();
    gReflectedTag.mValue = gResourceTag.mValue;
    heapPushSlot(1);
    reservedB();
    heapPopSlot(1);
    gReflectedTag.mValue = gGameTag.mValue;
    gCopyFilterScale = 1.0f;
    if (gHomeButtonBlockCount) {
        gHomeButtonBlockCount--;
    }
    textureGroupDeleteAll();
}

static void bootStage0() {
    gControllerTable.create();
    controlsPoolCreate();
    for (int i = 0; i < 4; i++) {
        gPlayerViews[i] = 0;
    }
    for (int i = 0; i < 4; i++) {
        void* object = freelistTake(gPadControlPool, 0);
        if (object) {
            object = viewSetup(object, gControllerTable.mpController[i], gGame.mControlsMode);
        }
        gPlayerViews[i] = (cPlayerInput*)object;
    }
    gCheatScanView = 0;
    videoInitModeOptions(0);
}

static void bootStage1() {
    gSaveData.prepare();
}

static void bootStage4() {
    soundInitStreamPlayer();
    wiimote_pad_open_connection();
}

static void bootStage2() {
    gDllLoader.load(0);
}

static void bootStage3() {
    homeButtonCreate();
    homeButtonLoadIconTexture();
    gHomeMenuWanted = 0;
    gHomeButtonBlockCount++;
    s64 now = OSGetTime();
    gHomeIconTimerEnd = now;
}

void cGame::shutdown() {
    if (mpWorldRenderer) {
        delete mpWorldRenderer;
        mpWorldRenderer = 0;
    }
    if (mpGameLoop) {
        delete mpGameLoop;
        mpGameLoop = 0;
    }
    if (mpPathWorld) {
        delete mpPathWorld;
        mpPathWorld = 0;
    }
    if (mpOrderLinkManager) {
        delete mpOrderLinkManager;
        mpOrderLinkManager = 0;
    }
    delete gPlayerControllers;
    delete cCheatCodeReaderBase::sInstance;
    for (u32 i = 0; i < gNumLocalViews; i++) {
        if (gPlayerViews[i]) {
            viewDestruct(gPlayerViews[i], 1);
            gPlayerViews[i] = 0;
        }
    }
    if (gCheatScanView) {
        viewDestruct(gCheatScanView, 1);
        gCheatScanView = 0;
    }
    controlsPoolDestroy();
    destroyViews();
}

cGame::cGame() {
    mpPathWorld = 0;
    mpGameLoop = 0;
    mpWorldRenderer = 0;
    mpOrderLinkManager = 0;
    mpSession = 0;
    mpNetGlue = 0;
    mState = 0;
    mNextState = -1;
    mStateFrames = 0;
    mControlsMode = 0;
    mMissionId = 0;
    mNextMissionId = 0;
    mLanguage = -1;
    mNumPlayers = -1;
    mbExitRequested = 0;
    mbRestartRequested = 0;
    mpBootSequence = 0;
    mFadeFrames = 0;
    mpMissionInfo = 0;
    mpPrevMissionInfo = 0;
    mIsNetworkGame = 0;
    mVictoryArmy = -1;
#if BUILD_VERSION >= BW2_EU
    mbAttractMode = 0;
#endif
    mVictoryDanceArmy = -1;
    mDefeatLamentArmy = -1;
}

bool cGame::update() {
    if (mpSession) {
        mpSession->update();
    }
    wpadDisconnectChannels1To3();
    bool running = true;
    s32 next = mNextState;
    if (next != -1) {
        mState = next;
        mNextState = -1;
        mStateFrames = 0;
    }
    if (mFadeFrames) {
        gControllerTable.resetStates();
        if (gPlayerViews[0]) {
            controlsStopRumble(gPlayerViews[0], 0xFF);
        }
        if (gPlayerViews[1]) {
            controlsStopRumble(gPlayerViews[1], 0xFF);
        }
        mFadeFrames--;
    }
    switch (mState) {
    case 0:
        beginLoadMenu();
        break;
    case 8:
        mNextState = 1;
        break;
    case 9:
        mNextState = 1;
        break;
    case 1:
        loadMission();
        break;
    case 2:
        gPatchDetailBias = (mNumPlayers == 2) ? 0.0f : 0.0f;
        playFrame();
        break;
    case 3:
        unloadMission();
        if (gVideoPlayer.mMode) {
            mNextState = 5;
            driverSetNextMode(mpGameLoop, 9);
        } else {
            mNextState = 1;
        }
        break;
    case 4:
        running = false;
        break;
    case 5:
        waitForMission();
        break;
    case 7:
        idleFrame();
        break;
    }
    mStateFrames++;
    return running;
}

void cGame::beginLoadMenu() {
    beginLoad(0);
    mNextState = 8;
}

// the id read back from the member before the call: its store forwarded is the clrlwi
void cGame::beginLoad(u16 missionId) {
    mNextMissionId = missionId;
    mNextState = 3;
    u16 id = mNextMissionId;
    void* mission = levelsGetMissions(mpLevelLoader);
    mpMissionInfo = circularListGetAt(mission, id, 0);
    driverSetNextMode(mpGameLoop, 8);
}

void cGame::setLanguage(int language) {
    if (language > -1) {
        gDiscErrorScreen->mLanguage = language;
        mLanguage = language;
        {
            cStringTemp name(kLanguageNames[language]);
            mpLevelLoader->select(reinterpret_cast<const cFxString*>(&name));
        }
        mpLevelLoader->startSound(mpMissionInfo);
    }
}

void getArmyResourceNames(char* buttonName, char* levelName) {
    static const char* sButtonPrefix = "ObjButton_";
    static const char* sButtonAI = "AI";
    static const char* sButtonIL = "IL";
    static const char* sButtonSE = "SE";
    static const char* sButtonT = "T";
    static const char* sButtonWF = "WF";
    static const char* sLevelPrefix = "buttonLevel_";
    static const char* sLevelAI = "AI_n";
    static const char* sLevelIL = "IL_n";
    static const char* sLevelSE = "So_n";
    static const char* sLevelT = "T_n";
    static const char* sLevelWF = "WF_n";
    strcpy(buttonName, sButtonPrefix);
    strcpy(levelName, sLevelPrefix);
    u32 army = gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mMap - 1;
    if (army < 6) {
        strcat(buttonName, sButtonSE);
        strcat(levelName, sLevelSE);
    } else if (army < 9) {
        strcat(buttonName, sButtonWF);
        strcat(levelName, sLevelWF);
    } else if (army < 13) {
        strcat(buttonName, sButtonAI);
        strcat(levelName, sLevelAI);
    } else if (army < 16) {
        strcat(buttonName, sButtonIL);
        strcat(levelName, sLevelIL);
    } else {
        strcat(buttonName, sButtonT);
        strcat(levelName, sLevelT);
    }
}

// copies of strings, returned by value (the callers' handles). extern "C": cCheatCodeReader calls copyMissionName
// under that name.
#pragma sym off
extern "C" {
inline cFxString8 copyLevelAmbiencePath(const cLevelSettingsView* settings) {
    return settings->mLevelAmbiencePath;
}

inline cFxString8 copyLevelAmbienceFile(const cLevelSettingsView* settings) {
    return settings->mLevelAmbienceFile;
}

inline cFxString fxStringCopyByValue(const cFxString& string);

inline cFxString copyMissionName(const cLevelDescription* mission) {
    return fxStringCopyByValue(mission->mName);
}

// a copy of the string, returned by value
inline cFxString fxStringCopyByValue(const cFxString& string) {
    return string;
}
}
#pragma sym on

// The three lists loadMission sorts are grow pool lists of cPoolListRegistry (cGrowPoolLists.h). They hold, by the
// callers' `new (list) T`: sPageEntry (cUnit), cUpdateHandle (cPageManager), cWorldObjectPoolEntry (cWorldObject).
// also declared as cObjectPoolList in game/net/cObjectPoolList.h (cPageManager, scriptBindings)
extern cUnitPoolList gUnitPoolList;
extern cUpdateHandlePoolList gUpdateHandlePoolList;
extern cWorldObjectPoolList gWorldObjectPoolList;

// The sort key of an element: virtual slot 3.
inline u32 sortKey(sPageEntry* element) {
    return element->getSortKey();
}

inline u32 sortKey(cUpdateHandle* element) {
    return element->getSortKey();
}

inline u32 sortKey(cWorldObjectPoolEntry* element) {
    return element->getSortKey();
}

// A bucket's items as the base class (emits cPoolItem::getSortKey).
inline u32 sortKey(cPoolItem* element) {
    return element->getSortKey();
}

// Sorts a list's elements by their sort key: removes every element, buckets it by key,
// then adds the buckets back from the highest key down.
struct sBucketSort {
    sPoolNode* mBucket[256];
    u32 mMax;
    u32 mMin;
    u32 mRange;
    int mReady;

    sBucketSort() : mReady(0) {}
};

// Copies the characters of a string handle as narrow characters.
inline u32 stringLength(const sRefHandle& string) {
    return string.mpRep ? (((u32*)string.mpRep->mpChars)[-1] >> 1) - 1 : 0;
}

inline u32 stringLength(const cFxString& string) {
    return string.mpRep ? (((u32*)string.mpRep->mpChars)[-1] >> 1) - 1 : 0;
}

inline const u16* stringChars(const cFxString& string) {
    const cFxString* self = &string;
    return string.mpRep ? self->mpRep->mpChars : fxEmptyString16();
}

inline const u16* stringChars(const sRefHandle& string) {
    return string.mpRep ? string.mpRep->mpChars : fxEmptyString16();
}

inline const char* stringRaw(const cFxString8& string) {
    return string.mpRep ? (const char*)string.mpRep->mpChars : fxEmptyString8();
}

inline const char* stringRaw(const sRefHandle& string) {
    return string.mpRep ? (const char*)string.mpRep->mpChars : "";
}

// the number of resources the loader's six lists hold
static inline int resourceCount(cLevelLoader* resources) {
    return resources->mList0.getUsed() + resources->mList1.getUsed() + resources->mList2.getUsed() +
           resources->mList3.getUsed() + resources->mList4.getUsed() + resources->mList5.getUsed();
}

// The three sorts are written out per list.
inline void sortUnitList(cUnitPoolList& list);
inline void sortUpdateHandleList(cUpdateHandlePoolList& list);
inline void sortWorldObjectList(cWorldObjectPoolList& list);

// copies a string's characters as narrow characters, at most 256 (the terminator included)
static inline void copyNarrow(char* out, const cFxString& string) {
    u32 i;
    int done = 0;
    for (i = 0; i <= stringLength(string) && i < 256 && !done; i++) {
        char c = (u8)stringChars(string)[i];
        *out = c;
        if (c == 0) {
            done = 1;
        }
        out++;
    }
}

static inline void stepScreen(cLoadingScreen* screen) {
    screen->step();
}

static const char* kLogoNames[2] = {"BWii_logo_load2", 0};

void cGame::loadMission() {
    cProfileCounterManager::get().resetAll();
    if (gPlayerViews[0]) {
        controlsStopRumble(gPlayerViews[0], 0xFF);
    }
    if (gPlayerViews[1]) {
        controlsStopRumble(gPlayerViews[1], 0xFF);
    }
    gControllerTable.resetStates();
    mMissionId = mNextMissionId;
    setupNetBuffers();
#if BUILD_VERSION >= BW2_JP
    if (mIsNetworkGame) {
        mpSession->mpLobby->mQuitRequested = 0;     // JP: a quit asked for in the last mission is dropped
    }
#endif
    mVictoryArmy = -1;
    mVictoryDanceArmy = -1;
    mDefeatLamentArmy = -1;
    gTextureSkipFilter = &gSkipCommand;
    u16 missionId = mMissionId & 0xFFFF;
    void* missions = levelsGetMissions(mpLevelLoader);
    cLevelDescription* info = circularListGetAt(missions, missionId, 0);
    mbMenuLevel = info->mKind == 0;
    bool frontEnd = false;
    if (mbMenuLevel || info->mKind == 1) {
        frontEnd = true;
    }
    mbFrontend = frontEnd;
    if (!mbFrontend) {
        cControllerWatcher& watcher = cControllerWatcher::get();
        watcher.mIdle = 0;
    }
    tevExchangeColourScale(0);
    spriteReportAll();
    heapPushSlot(1);
    homeButtonLoadIconTexture();
    gHomeMenuWanted = 0;
    gHomeButtonBlockCount++;
    gHomeIconTimerEnd = OSGetTime();
    worldRendererStartMission(mpWorldRenderer);
    sTexture* splash = 0;
    int hasSplash = (gSaveData.mStatus & 0x1160) != 0;
    if (!mbFrontend && hasSplash) {
        splash = frameCopyFindSlotByKey(mpWorldRenderer, -1);
    }
    levelLoaderCreateGameDataAndResources(mpLevelLoader);
    gMissionData = mpLevelLoader->mpSound;
    gSaveData.mOptions.resetLanguage();
    setLanguage(gSaveData.mOptions.mLanguage);
    aramInit(0x83F100, 0x01000000, 0x100, 0x100, 1);
    if (mbMenuLevel && gSaveData.mStatus != 0x400) {
        batchArrayPoolSetCapacity(0, 0x1F4);
    } else {
        batchArrayPoolSetCapacity(0, batchArrayPoolGetDefaultCapacity(0));
    }
    patchSystemInit();
    gSceneRenderer.initGraphics();
    gSceneRenderer.registerTextures();
    u32 arenaSize;
    u32 arenaBase = batchArenaBegin(&arenaSize);
    textureCacheAramSetArena(arenaBase, arenaSize);
#if BUILD_VERSION == BW2_JP
    gFontTable.loadForMission(mpMissionInfo, mbFrontend);  // JP: each mission has its own font files
#else
    gFontTable.load();
#endif
    u8 colour[4];
#if BUILD_VERSION == BW2_JP
    colour[0] = 0xFE;                               // JP: a yellow loading bar
    colour[1] = 0xD4;
    colour[2] = 0x00;
#else
    colour[0] = 0xDF;
    colour[1] = 0xEC;
    colour[2] = 0xE0;
#endif
    colour[3] = 0xFF;
    f32 barSize[2];
    f32 barPos[2];
#if BUILD_VERSION == BW2_JP
    // JP: the bar sits under the Japanese loading text
    if (hasSplash && splash) {
        barPos[0] = 173.0f;
        barSize[0] = 317.0f;
        barPos[1] = 364.0f;
        barSize[1] = 388.0f;
    } else {
        barPos[0] = 403.0f;
        barSize[0] = 527.0f;
        barPos[1] = 412.0f;
        barSize[1] = 436.0f;
    }
#else
    if (hasSplash && splash) {
        barPos[0] = 173.0f;
        barSize[0] = 295.0f;
        barPos[1] = 364.0f;
        barSize[1] = 374.0f;
    } else {
        barPos[0] = 457.0f;
        barSize[0] = 559.0f;
        barPos[1] = 424.0f;
        barSize[1] = 434.0f;
    }
#endif
    cLoadingScreen screen(barPos, barSize, colour);
    textureGroupLoad(kLoadingPaths[0], "Backdrop", 0, 1);
    if (hasSplash && splash) {
        buildLoadingScreen(splash, &screen);
    } else {
        f32 logoPos[2] = {400.0f, 380.0f};
        f32 logoSize[2] = {200.0f, 64.0f};
        screen.mBackground.init(kLogoNames[0], logoPos, logoSize, 0);
        screen.mFlatBar = 0;
        screen.mDepth = gDrawLayerCount - 13;
    }
    if (videoGetWideScreen()) {
        gWideScreen = 1;
    }
    if (mbFrontend) {
        gFrontendPageStack.init();
        gNandQueue.init();
    }
    if (mbFrontend) {
        driverSetFrameRate((f32)gTargetFps);
        videoSetNoRetraceWait(1);
    } else {
        driverSetFrameRate(0.5f * (f32)gTargetFps);
        videoSetNoRetraceWait(1);
    }
    int total = resourceCount(mpLevelLoader);
    total += 0xFA;
    total += screen.mTotal;
    screen.mTotal = total + 8;
    screen.begin();
    gReflectedTag.mValue = gResourceTag.mValue;
    mpLevelLoader->loadLevelFile(mpMissionInfo, &screen);
    gEffectPool.reset();
    gHUDPool.reset();
    gHUDComponentPool.reset();
    stepScreen(&screen);
    driverStart(mpGameLoop);
    stepScreen(&screen);
    unitResetArmyTables();
    pickupResetTables();
    destroyableResetIndexTable();
    unitGroupItemCreateHeap(&gUnitGroupManager);
    cLevelSettingsView* level = gLevelSettings;
    driverCreatePhysicsScene(mpGameLoop, level->mHeapKb0 << 10);
    gSceneRenderer.setupLevel(level);
    stepScreen(&screen);
    gScriptManager.mManager.startUp();
    stepScreen(&screen);
    actionHeapInit(level->mHeapKb1 << 10);
    cCheatCodeReader::sInstance->loadSpecialDayCheatFileIfRequested();
    if (mIsNetworkGame) {
        int slot = mpSession->getLocalPlayer();
        s32 army = level->getPlayerArmy(slot);
        gCommsFilter.set(slot, army);
        gSkipCommand.mArmy = army;
        soundSetSampleFilter(&gCommsFilter);
    } else {
        s32 army = level->getPlayerArmy(0);
        gCommsFilter.set(0, army);
        gSkipCommand.mArmy = army;
        if (gViewSplitMode) {
            gCommsFilter.set(1, level->getPlayerArmy(1));
        }
        soundSetSampleFilter(&gCommsFilter);
    }
    mpLevelLoader->loadPhase2(mpMissionInfo, &screen);
    cResourceManager::get()->clear();
    cTroopVoiceMessageQueuePool::create();
    if (!mIsNetworkGame) {
        // at most 2 views (2 players)
        soundSetViewListenerCount(mNumPlayers < 2 ? mNumPlayers : 2);
    } else {
        soundSetViewListenerCount(1);
    }
    gReflectedTag.mValue = gLevelTag.mValue;
    cLevelSettingsView* loaded = gLevelSettings;
    gSceneRenderer.loadLevel(loaded, levelGetMissionName(mpMissionInfo), &screen, 0x32);
    if (!mbMenuLevel) {
        gWorldInstance->mbMissionRunning = 1;
    }
    soundCreateSampleLoader(0x280000);
    heapPushSlot(2);
    mpPathWorld = new (gLevelTag, 1) cPathWorld;
    void* extra = operator new(0x90, gLevelTag, 0);
    if (extra) {
        extra = __ct__17cOrderLinkManagerFv(extra);
    }
    mpOrderLinkManager = (cOrderLinkManager*)extra;
    if (!mbFrontend) {
        pathWorldResetSearchState(mpPathWorld);
    }
    stepScreen(&screen);
    mpLevelLoader->loadPhase3(mpMissionInfo, &screen);
    cEntityPostLoadVisitor enableVisitor;
    cReflectionManager& manager = cReflectionManager::get();
    manager.mFlag = 1;
    cReflectionManager::get().visitObjects(&enableVisitor);
    gSceneRenderer.createRenderTargets();
    if (!mbMenuLevel) {
        applyGlobalParams(gPhysicsGlobalParamSet);
    }
    cEntityLevelStartVisitor startVisitor;
    cReflectionManager::get().visitObjects(&startVisitor);
    stepScreen(&screen);
    sortUnitList(gUnitPoolList);
    sortUpdateHandleList(gUpdateHandlePoolList);
    sortWorldObjectList(gWorldObjectPoolList);
    gScriptManager.mManager.readyLevelStart();
    stepScreen(&screen);
    controllersInitWidgetSprites(gPlayerControllers);
    controllersResetForMission(gPlayerControllers);
    hudOnLevelStart();
    if (mIsNetworkGame) {
        if (mMissionId >= 0x20) {
            mpSession->setGlueCallbackArg(5000);
        } else {
            mpSession->endSwapped();
            mpSession->setGlueCallbackArg(0);
        }
        mpSession->mpLobby->onMissionEnd();
        while (mpSession->mpLobby->isGameEnd()) {
            mpSession->update();
        }
    }
    if (mMissionId >= 0x20 && !mIsNetworkGame) {
        cNetLobby* netInfo = mpSession->mpLobby;
        netInfo->handleGameOver();
        netInfo->mpListener->requestExit();
        return;
    }
    driverSetNextMode(mpGameLoop, 0);
    for (int i = 0; i < 4; i++) {
        if (hudGetByPlayerIndex(i)) {
            hudSetComponentsRenderEnabled(hudGetByPlayerIndex(i), 0, -1);
        }
    }
    volatile u32 now;   // the fade-in loop's counter snapshot
    if (!mbFrontend) {
        u32 value = kColourByteBlack.packed;
        gCameraFade.fadeIn(reinterpret_cast<const sU8Color*>(&value), 1.0f);   // the clear colour as bytes
    } else {
        gCameraFade.clear();
    }
    streamPlayerStartMission();
    if (gStreamPlayer && gLevelSettings) {
        cFxString8 first = copyLevelAmbiencePath(gLevelSettings);
        cFxString8 second = copyLevelAmbienceFile(gLevelSettings);
        const char* secondChars = stringRaw(second);
        const char* firstChars = stringRaw(first);
        soundPlayStereoStreamA(gStreamPlayer, firstChars, secondChars, 0, 0);
    }
    char levelName[256];
    char resMapName[256];
    {
        cFxString missionName = copyMissionName(mpMissionInfo);
        copyNarrow(levelName, missionName);
    }
    sprintf(resMapName, "ResMap_%s%s.txt", levelName, getResMapSuffix());
    gActivity = 0.0f;
    gWorldInstance->mbMissionRunning = 0;
    gMissionActive = 1;
    if (mbFrontend) {
        controlsSetMode(gPlayerViews[0], 2);
        controlsSetMode(gPlayerViews[1], 2);
        gControllerTable.setIdleTimeout(-1.0f);
        if (mbMenuLevel) {
            mNextState = 7;
        } else {
            mNextState = 2;
        }
        mFadeFrames = 0x1E;
    } else {
        controlsSetMode(gPlayerViews[0], 0);
        controlsSetMode(gPlayerViews[1], 0);
        for (u32 i = 0; i < gNumLocalViews; i++) {
            if (playerSlot(i)) {
                playerSlot(i)->mFreezeFlags |= 1;
            }
        }
        gControllerTable.setIdleTimeout(-1.0f);
        mNextState = 2;
    }
    gStreamDuckLevel = 0.0f;
    mFade = 1.0f;
    gActiveLog->setFreelistFullHandlers(1);
    cCheatCodeReaderBase::sInstance->resetCheatState();
    screen.mFilled = 1;
    controlsClearOutputs(gPlayerViews[0]);
    controlsClearOutputs(gPlayerViews[1]);
    gPlayerViews[0]->mpBindings->refillAgain(0);
    gPlayerViews[1]->mpBindings->refillAgain(0);
    if ((gSaveData.mStatus & 0x160) && screen.mPromptA.mpTexture) {
        controlsSetMode(gPlayerViews[0], 0);
        screen.mPromptAReady = 1;
        screen.mPromptBReady = 0;
        while (!screen.promptsVisible()) {
            resetUpdate(gResetHandler);
        }
        f32 view;
        do {
            controlsRefresh(gPlayerViews[0]);
            view = gPlayerViews[0]->mControl81Output;
            resetUpdate(gResetHandler);
        } while (view < 0.5f);
        do {
            controlsRefresh(gPlayerViews[0]);
            view = gPlayerViews[0]->mControl81Output;
            resetUpdate(gResetHandler);
        } while (view > 0.0f);
        u32 start = gFrameCounter;
        screen.mPromptAReady = 0;
        u32 elapsed;
        do {
            now = gFrameCounter;
            elapsed = now - start;
            screen.mFadeOut = (f32)elapsed / 31.0f;
            controlsRefresh(gPlayerViews[0]);
            resetUpdate(gResetHandler);
        } while (elapsed < 31 || cControllerWatcher::get().mPaused != 0);
        controlsClearOutputs(gPlayerViews[0]);
        controlsClearOutputs(gPlayerViews[1]);
    }
    screen.end();
    clearScreen();
#if BUILD_VERSION >= BW2_EU
    clearScreen();                                  // EU: all three frame buffers
    clearScreen();
#endif
    if (hasSplash && splash) {
        frameCopyReleaseSlot(mpWorldRenderer, splash, -1);
    }
    textureCacheAramReleaseArena();
    batchArenaEnd();
    sLevelMode* mode = gLevelSettings->mpSkuSpecificData;
    if (mode && mode->mFadeInWorld) {
        if (gPlayerViews[0] && gPlayerViews[0]->mpBindings) {
            gPlayerViews[0]->mpBindings->patchRows();
        }
        if (gPlayerViews[1] && gPlayerViews[1]->mpBindings) {
            gPlayerViews[1]->mpBindings->patchRows();
        }
    }
    tevExchangeColourScale(gRenderParams->meGlobalLightingMode);
    arenaPushBlock(0x12345678, 0x8000, 10);
    arenaPopBlock(0x12345678, 10);
    mpOrderLinkManager->reset();
    if (gHomeButtonBlockCount) {
        gHomeButtonBlockCount--;
    }
}

inline void sortUnitList(cUnitPoolList& list) {
    sBucketSort sort;
    sPageEntry* it = (sPageEntry*)list.mRing.mpBegin;
    sPageEntry* end = (sPageEntry*)list.mRing.mpEnd;
    if (!list.isEmpty()) {
        sPageEntry* object;
        u32 max = 0;
        u32 min = -1;
        do {
            object = it;
            it = (sPageEntry*)(sPoolRing::nodeOf(object)->mpNext + 1);
            object->updateSortKey();
            u32 key = sortKey(object);
            if (key < min) {
                min = key;
            }
            if (key > max) {
                max = key;
            }
        } while (it != end);
        for (int i = 0; i < 256; i++) {
            sort.mBucket[i] = 0;
        }
        u32 range = max - min + 0xFF;
        it = (sPageEntry*)list.mRing.mpBegin;
        sort.mMax = max;
        sort.mMin = min;
        range = (range >> 8) & 0xFFFFFE;
        sort.mRange = range;
        sort.mReady = 1;
        do {
            sPageEntry* next = (sPageEntry*)(sPoolRing::nodeOf(it)->mpNext + 1);
            sPageEntry* object = it;
            it = next;
            list.remove(object);
            u32 key = sortKey(object);
            u32 index = (key - sort.mMin) / sort.mRange;
            index = index < 0xFF ? index : 0xFF;
            index = index & -(index != 0);
            sPoolNode* below = 0;
            sPoolNode* above = 0;
            sPoolNode* scan = sort.mBucket[index];
            while (scan) {
                cPoolItem* other = (cPoolItem*)(scan + 1);
                if (sortKey(other) > key) {
                    above = scan;
                }
                if (sortKey(other) <= key) {
                    below = scan;
                    scan = 0;
                } else {
                    scan = scan->mpNext;
                }
            }
            sPoolNode* link = sPoolRing::nodeOf(object);
            if (below) {
                below->mpPrev = link;
                link->mpNext = below;
            } else {
                link->mpNext = 0;
            }
            if (above) {
                above->mpNext = link;
                link->mpPrev = above;
            } else {
                link->mpPrev = 0;
                sort.mBucket[index] = link;
            }
        } while (it != end);
        for (int i = 255; i >= 0; i--) {
            sPoolNode* link = sort.mBucket[(u32)i];
            while (link) {
                sPageEntry* object = (sPageEntry*)(link + 1);
                link = link->mpNext;
                list.push(object);
            }
        }
    }
}

void gameKeepPoolVisit(cPoolVisitor* visitor) {
    visitor->visitItem(0);
}

// sortUnitList with the insert loop's below / above / item declared at the top
inline void sortUpdateHandleList(cUpdateHandlePoolList& list) {
    sBucketSort sort;
    sPoolNode* below;
    sPoolNode* above;
    cUpdateHandle* item;
    cUpdateHandle* it = (cUpdateHandle*)list.mRing.mpBegin;
    cUpdateHandle* end = (cUpdateHandle*)list.mRing.mpEnd;
    if (!list.isEmpty()) {
        cUpdateHandle* object;
        u32 max = 0;
        u32 min = -1;
        do {
            object = it;
            it = (cUpdateHandle*)(sPoolRing::nodeOf(object)->mpNext + 1);
            object->updateSortKey();
            u32 key = sortKey(object);
            if (key < min) {
                min = key;
            }
            if (key > max) {
                max = key;
            }
        } while (it != end);
        for (int i = 0; i < 256; i++) {
            sort.mBucket[i] = 0;
        }
        u32 range = max - min + 0xFF;
        it = (cUpdateHandle*)list.mRing.mpBegin;
        sort.mMax = max;
        sort.mMin = min;
        range = (range >> 8) & 0xFFFFFE;
        sort.mRange = range;
        sort.mReady = 1;
        do {
            cUpdateHandle* next = (cUpdateHandle*)(sPoolRing::nodeOf(it)->mpNext + 1);
            item = it;
            it = next;
            list.remove(item);
            u32 key = sortKey(item);
            u32 index = (key - sort.mMin) / sort.mRange;
            index = index < 0xFF ? index : 0xFF;
            index = index & -(index != 0);
            below = 0;
            above = 0;
            sPoolNode* scan = sort.mBucket[index];
            while (scan) {
                cPoolItem* other = (cPoolItem*)(scan + 1);
                if (sortKey(other) > key) {
                    above = scan;
                }
                if (sortKey(other) <= key) {
                    below = scan;
                    scan = 0;
                } else {
                    scan = scan->mpNext;
                }
            }
            sPoolNode* link = sPoolRing::nodeOf(item);
            if (below) {
                below->mpPrev = link;
                link->mpNext = below;
            } else {
                link->mpNext = 0;
            }
            if (above) {
                above->mpNext = link;
                link->mpPrev = above;
            } else {
                link->mpPrev = 0;
                sort.mBucket[index] = link;
            }
        } while (it != end);
        for (int i = 255; i >= 0; i--) {
            sPoolNode* link = sort.mBucket[(u32)i];
            while (link) {
                cUpdateHandle* object = (cUpdateHandle*)(link + 1);
                link = link->mpNext;
                list.push(object);
            }
        }
    }
}

inline void sortWorldObjectList(cWorldObjectPoolList& list) {
    sBucketSort sort;
    sPoolNode* below;
    sPoolNode* above;
    cWorldObjectPoolEntry* item;
    cWorldObjectPoolEntry* it = (cWorldObjectPoolEntry*)list.mRing.mpBegin;
    cWorldObjectPoolEntry* end = (cWorldObjectPoolEntry*)list.mRing.mpEnd;
    if (!list.isEmpty()) {
        cWorldObjectPoolEntry* object;
        u32 max = 0;
        u32 min = -1;
        do {
            object = it;
            it = (cWorldObjectPoolEntry*)(sPoolRing::nodeOf(object)->mpNext + 1);
            object->updateSortKey();
            u32 key = sortKey(object);
            if (key < min) {
                min = key;
            }
            if (key > max) {
                max = key;
            }
        } while (it != end);
        for (int i = 0; i < 256; i++) {
            sort.mBucket[i] = 0;
        }
        u32 range = max - min + 0xFF;
        it = (cWorldObjectPoolEntry*)list.mRing.mpBegin;
        sort.mMax = max;
        sort.mMin = min;
        range = (range >> 8) & 0xFFFFFE;
        sort.mRange = range;
        sort.mReady = 1;
        do {
            cWorldObjectPoolEntry* next = (cWorldObjectPoolEntry*)(sPoolRing::nodeOf(it)->mpNext + 1);
            item = it;
            it = next;
            list.remove(item);
            u32 key = sortKey(item);
            u32 index = (key - sort.mMin) / sort.mRange;
            index = index < 0xFF ? index : 0xFF;
            index = index & -(index != 0);
            below = 0;
            above = 0;
            sPoolNode* scan = sort.mBucket[index];
            while (scan) {
                cPoolItem* other = (cPoolItem*)(scan + 1);
                if (sortKey(other) > key) {
                    above = scan;
                }
                if (sortKey(other) <= key) {
                    below = scan;
                    scan = 0;
                } else {
                    scan = scan->mpNext;
                }
            }
            sPoolNode* link = sPoolRing::nodeOf(item);
            if (below) {
                below->mpPrev = link;
                link->mpNext = below;
            } else {
                link->mpNext = 0;
            }
            if (above) {
                above->mpNext = link;
                link->mpPrev = above;
            } else {
                link->mpPrev = 0;
                sort.mBucket[index] = link;
            }
        } while (it != end);
        for (int i = 255; i >= 0; i--) {
            sPoolNode* link = sort.mBucket[(u32)i];
            while (link) {
                cWorldObjectPoolEntry* object = (cWorldObjectPoolEntry*)(link + 1);
                link = link->mpNext;
                list.push(object);
            }
        }
    }
}

static const char* const kPossCommName = "Wii_PossComm";
static const char* const kObjButtonLogo = "ObjButton_logo";
static const char* const kMiniLogoName = "BWii_logo_mini";

void cGame::buildLoadingScreen(sTexture* image, cLoadingScreen* screen) {
    void* sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, image);
    }
    spriteSetLayerWrap((sSprite*)sprite, 0, 5);
    spriteSetBlend((sSprite*)sprite, 0x1D);
    f32 origin[2] = {0.0f, 0.0f};
    f32 size[2] = {(f32)image->getWidth(), (f32)image->getHeight()};
    screen->mLogo.init(image, sprite, origin, size);
    if (gSaveData.mStatus & 0x1000) {
#if BUILD_VERSION == BW2_JP
        f32 pos[2] = {26.0f, 264.0f};               // JP: the text sits lower
#else
        f32 pos[2] = {26.0f, 257.0f};
#endif
        f32 extent[2] = {588.0f, 50.0f};
        screen->mTextPos.x = pos[0];
        screen->mTextPos.y = pos[1];
        screen->mTextSize.x = extent[0];
        screen->mTextSize.y = extent[1];
        screen->mLineStep = 57.0f;
        screen->mFont = 0;
    } else {
        f32 pos[2] = {150.0f, 135.0f};
        f32 extent[2] = {400.0f, 70.0f};
        screen->mTextPos.x = pos[0];
        screen->mTextPos.y = pos[1];
        screen->mTextSize.x = extent[0];
        screen->mTextSize.y = extent[1];
        screen->mLineStep = 70.0f;
        screen->mFont = 3;
        char buttonName[64];
        char levelName[64];
        getArmyResourceNames(buttonName, levelName);
        textureGroupLoad(kLoadingPaths[0], buttonName, 0, 1);
        f32 titlePos[2] = {0.0f, 0.0f};
        f32 titleSize[2] = {56.0f, 56.0f};
        screen->mLineMark.init(levelName, titlePos, titleSize, 0);
        f32 possPos[2] = {540.0f, 404.0f};
        f32 possSize[2] = {50.0f, 50.0f};
        screen->mPromptA.init(kPossCommName, possPos, possSize, 0);
        screen->mPromptAReady = 0;
    }
    textureGroupLoad(kLoadingPaths[0], kObjButtonLogo, 0, 1);
    f32 miniPos[2] = {500.0f, 410.0f};
    f32 miniSize[2] = {120.0f, 37.0f};
    screen->mPromptB.init(kMiniLogoName, miniPos, miniSize, 0);
    screen->mPromptBReady = 1;
    screen->init(gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile].mMap);
}

void cGame::setupNetBuffers() {
    if (mMissionId >= 0x20 || mMissionId < 9) {
        if (!mpNetGlue->isHeapUp()) {
            mpNetGlue->initHeap();
            // one 0x1000-byte buffer from the Network Heap for slot 0
            // 2 players: one slot; otherwise a receive buffer per remote machine
            int slot = 1;
            while (--slot >= 0) {
                mpSetRecvBuffer(slot, netAlloc(0, 0x1000, 1));
            }
        }
    } else if (mpNetGlue->isHeapUp()) {
        mpNetGlue->shutdownHeap();
        int slot = 1;   // 2 players: one slot
        while (--slot >= 0) {
            mpSetRecvBuffer(slot, 0);
        }
    }
}

static void resetTimeScale() {
    profilerStartFrame(1.0f);
}

void cGame::applyViewMode() {
    if (gCameraManager.isMode6()) {
        controlsSetMode(gPlayerViews[0], 3);
    } else {
        controlsSetMode(gPlayerViews[0], mControlsMode);
    }
    for (u32 i = 0; i < gNumLocalViews; i++) {
        if (gPlayerViews[i]) {
            controlsRefresh(gPlayerViews[i]);
        }
    }
}

// 2 players: has two entries
inline cViewer* getLocalView(int index) {
    return gNumLocalViews > index ? gLocalViews[index] : 0;
}

void cGame::updateEngine() {
    gControllerTable.update();
    if (mbFrontend) {
        gNandQueue.update();
    }
    if (mStateFrames > 10 && mFade != 0.0f) {
        gStreamDuckLevel = 1.0f;
        mFade = 0.0f;
    }
#if BUILD_VERSION < BW2_EU
    if (!mbFrontend) {
        cCheatCodeReaderBase::sInstance->scanButtons(gCheatScanView);
    }
#endif
    driverRunFrame(mpGameLoop);
    bool menuMode = gGame.mpGameLoop->mMode == 3;
    if (mbFrontend) {
        f32 scale = gNoPauseTime;
        gFrontendPageStack.update(menuMode || gHomeMenuUp, scale);
    }
    if (getLocalView(0)) {
        soundSetListenerMatrix0(&getLocalView(0)->mAttach);
    }
    if (!mIsNetworkGame && mNumPlayers > 1 && gNumLocalViews > 1) {
        soundSetListenerMatrix1(&getLocalView(1)->mAttach);
    }
    soundUpdateAll(menuMode);
    gSceneRenderer.shutdownTextures();
    homeButtonUpdate();
#if BUILD_VERSION >= BW2_EU
    // EU: no cheat codes (above); the attract movie keeps the pointer
    if (!gHomeMenuUp && !menuMode && ((!mbFrontend && !anyViewNotReady()) ||
                                 (gMoviePlayer && gMoviePlayer->mMode == 2 && !mbAttractMode))) {
#else
    if (!gHomeMenuUp && ((!mbFrontend && !anyViewNotReady()) || (gMoviePlayer && gMoviePlayer->mMode == 2)) && !menuMode) {
#endif
        if (gPlayerViews[0] && padIsDpdEnabled(gPlayerViews[0]->mpHandle)) {
            padDisableDpd(gPlayerViews[0]->mpHandle);
        }
        if (gPlayerViews[1] && padIsDpdEnabled(gPlayerViews[1]->mpHandle)) {
            padDisableDpd(gPlayerViews[1]->mpHandle);
        }
    } else {
        if (gPlayerViews[0] && !padIsDpdEnabled(gPlayerViews[0]->mpHandle)) {
            padEnableDpd(gPlayerViews[0]->mpHandle);
        }
        if (gPlayerViews[1] && !padIsDpdEnabled(gPlayerViews[1]->mpHandle)) {
            padEnableDpd(gPlayerViews[1]->mpHandle);
        }
    }
    if (gRenderParams) {
        renderParamsUpdateViewDistance((cRenderParams*)gRenderParams);
    }
}

void cGame::reservedC() {
}

void cGame::playFrame() {
    resetTimeScale();
    if (!mbFrontend) {
        applyViewMode();
    }
    updateEngine();
    reservedC();
    gSceneRenderer.renderFrame();
}

void cGame::idleFrame() {
    resetTimeScale();
    if (!cCheatCodeReaderBase::sInstance->isGameRunning()) {
        controlsRefresh(gPlayerViews[0]);
    }
    updateEngine();
    gSceneRenderer.drawViewBorders(gFullScreenView, 1);
}

void cGame::unloadMission() {
    mpPrevMissionInfo = mpMissionInfo;
    if (mpSession) {
        mpSession->mpMessages->reset();
        if (mMissionId >= 0x20) {
            mpSession->setGlueCallbackArg(0);
            mpSession->beginSwapped();
        }
    }
    if (gPlayerViews[0]) {
        controlsStopRumble(gPlayerViews[0], 0xFF);
    }
    if (gPlayerViews[1]) {
        controlsStopRumble(gPlayerViews[1], 0xFF);
    }
    gControllerTable.resetStates();
    gControllerTable.resetIdleTime();
    gControllerTable.setIdleTimeout(-1.0f);
    gxWaitForDrawDone();
    if (gWorldInstance && !gWorldInstance->mSuspended) {
        gSceneRenderer.resumeRendering();
    }
    waitForFileThread();
    gSceneRenderer.destroyRenderTargets();
    radarListDelete();
    unitGroupItemDestroyHeap(&gUnitGroupManager);
    poolsDeleteAll();
    actionHeapShutdown();
    gScriptManager.mManager.shutDown();
    delete gLevelSettings;
    if (mpPageManager) {
        shutdown__12cPageManagerFv(mpPageManager);
        delete mpPageManager;
    }
    gFontTable.unload();
    if (mbFrontend) {
        gFrontendPageStack.shutdown();
        gNandQueue.shutdown();
    }
    controllersDestroy(gPlayerControllers);
    driverEnd(mpGameLoop);
    driverDestroyPhysicsSceneAndEffects(mpGameLoop);
    destroyWorld();
    cPhysicsGlobalParamSet::destroyInstance();
    streamPlayerEndMission();
    soundResetAll(1);
    bool menuMode = gGame.mpGameLoop->mMode == 3;
    soundUpdateAll(menuMode);
    soundUpdateAll(menuMode);
    cancelStreamingRequests();
    aramWaitForTransfers();
    mpLevelLoader->enterMode2();
    cReflectionManager::get().clearInstances();
    gTroopVoiceMessageQueuePool->destroy();
    gSceneRenderer.shutdownGraphics();
    textureGroupDeleteAll();
    aramShutdown();
    mpLevelLoader->reset();
    gMissionActive = 0;
    fxStringFreeTransientReps();
    spriteDeleteAll();
    worldRendererEndMission(mpWorldRenderer);
    hudTableClear();
    gCoopMarkers.reset();
    if (!mbFrontend) {
        cControllerWatcher& watcher = cControllerWatcher::get();
        watcher.mIdle = 1;
    }
}

void cGame::waitForMission() {
    if (!gVideoPlayer.mMode) {
        aramShutdown();
        heapPopSlot(1);
        mNextState = 1;
        return;
    }
    if (!gMoviePlayer->isOpen()) {
        heapPushSlot(1);
        aramInit(0x83F100, 0x1000000, 0x100, 0x100, 1);
        gStreamDuckLevel = 0.0f;
        mFade = 1.0f;
        gVideoPlayer.update(0);
        streamPlayerSetStereoAVolumeDb(gStreamPlayer, 0.0f);
    } else {
        bool result = padGetHeldButtons(gControllerTable.mpController[0]);
        if (result) {
            gVideoPlayer.setMode(0);
        }
        updateEngine();
        gVideoPlayer.update(0);
        frameBegin();
        viewMakeCurrent(gFullScreenView);
        gVideoPlayer.draw();
        viewClearCurrent(gFullScreenView);
        frameDrawFinish();
        frameEnd();
    }
}

void releaseResourceBank() {
    if (gMissionData) {
        delete gMissionData;
        gMissionData = 0;
    }
}

bool cGame::anyViewNotReady() {
    bool allReady = true;
    // 2 players: two entries
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        allReady = false;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        allReady = false;
    }
    return !allReady;
}

void addFade(f32 amount) {
    f32 fade = gActivity + amount;
    gActivity = fade > 1.0f ? 1.0f : fade;
}

void decayFade() {
    gActivity *= 0.97f;
    gActivity = gActivity < 0.0f ? 0.0f : gActivity;
}

void cGame::reservedA() {
}

void cGame::reservedB() {
}

void cGame::setNetworkGame() {
    mIsNetworkGame = 1;
}

void cGame::clearNetworkGame() {
    cNetLobby* info = mpSession ? mpSession->mpLobby : 0;
    if (info) {
        if (info->stateOf(info->mLocal) == LOBBY_LEVEL) {
            return;
        }
    }
    mIsNetworkGame = 0;
}

bool cGame::isLocalPlayerFirst() {
    return mpSession->getLocalPlayer() == 0;
}

bool cGame::controllerLost() {
    bool lost;
    if (hudGetByPlayerIndex(0)) {
        lost = false;
        if (mIsNetworkGame) {
            if (!hudIsListComponentActive(hudGetByPlayerIndex(0))) {
                lost = true;
            }
        }
    } else {
        lost = false;
    }
    return lost;
}

void* cGame::getPlayerView(u32 player) {
    if (mIsNetworkGame) {
        if (player == mpSession->getLocalPlayer()) {
            return gPlayerControllers->mpPlayer[0];
        }
        return 0;
    }
    return playerSlot(player);
}

int cGame::getLocalPlayerCount() {
    if (mIsNetworkGame) {
        return 1;   // 2 players: one local player per machine
    }
    return mNumPlayers;
}

// The scripts' 28 bits of the mission status (the top 4 are kept).
static inline u32 getMissionStatus(const cSaveData& save) {
    return save.mStatus & 0x0FFFFFFF;
}

inline void setMissionStatus(u32 status) {
    gSaveData.mStatus = (gSaveData.mStatus & 0xF0000000) | (status & 0x0FFFFFFF);
}

void cGame::endMission() {
    gFrameCopyEnabled = 1;
    cSaveProfile* player = &gSaveData.mpFile->mProfiles[gSaveData.mCurrentProfile];
    int army = player->mMap;
    if (army < 0x18) {
        player->mMissionsAttempted |= 1 << army;
    }
    gMissionComplete = 1;
    gMissionWon[3] = 0;
    gMissionWon[2] = 0;
    gMissionWon[1] = 0;
    gMissionWon[0] = 0;
    u32 kept = getMissionStatus(gSaveData) & 0x60;
    setMissionStatus(kept | 0x200);
    gGame.beginLoad(0);
    viewSetClearColour(gFullScreenView, &kColourByteBlack);
    controlsClearOutputs(gPlayerViews[0]);
    gPlayerViews[0]->mpBindings->refillAgain(0);
}

void destroyFilePaths(cFilePath* paths) {
    delete[] paths;
}

bool cArmyTextureFilter::rejects(const char* command) {
    if (!strnicmp("skip", command, 4) && !gLevelSettings->mLoadAllArmyDependentHudGraphics) {
        if (mArmy == 0 && strnicmp("skipWF", command, 6)) {
            return true;
        }
        if (mArmy == 1 && strnicmp("skipXY", command, 6)) {
            return true;
        }
        if (mArmy == 2 && strnicmp("skipTT", command, 6)) {
            return true;
        }
        if (mArmy == 3 && strnicmp("skipSE", command, 6)) {
            return true;
        }
        if (mArmy == 4 && strnicmp("skipUW", command, 6)) {
            return true;
        }
        if (mArmy == 6 && strnicmp("skipAI", command, 6)) {
            return true;
        }
    }
    return false;
}

// The checked down-cast of a reflected object (null unless it is a T). A function template defined after the file's last
// function: its instance is made after every function and template member, so the isKindOf copy it names comes last
template <class T>
inline T* reflectCast(cReflect* object);

void cEntityLevelStartVisitor::visit(cReflect* object) {
    cEntity* entity = reflectCast<cEntity>(object);
    if (entity) {
        entity->onLevelStart();
    }
}

void cEntityPostLoadVisitor::visit(cReflect* object) {
    cEntity* entity = reflectCast<cEntity>(object);
    if (entity) {
        entity->onLevelLoaded();
    }
}

template <class T>
inline T* reflectCast(cReflect* object) {
    T* result;
    if (object && object->isKindOf(&T::sClass)) {
        result = (T*)object;
    } else {
        result = 0;
    }
    return result;
}

