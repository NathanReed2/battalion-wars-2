// The HOME Button Menu glue: the module's entry points, the menu's screen set-up and update.
#include "game/version.h"
#include "game/cAgeiaBody.h"
#include "game/texture_layer_calls.h"
#include "game/cAgeiaEngine.h"
#include "game/cAgeiaAllocator.h"
#include "game/cAgeiaOutputStream.h"
#include "game/net/cVideoPlayer.h"
#include "game/boot_screens_calls.h"
#include "game/engine_core_calls.h"
#include "game/gamefile_calls.h"
#include "game/cAgeiaScene.h"
#include "game/cAgeiaShape.h"
#include "game/sHeightTilePool.h"
#include "game/sDrawFlags.h"
#include "game/sNewActorDesc.h"
#include "game/physics/cEngineShape.h"
#include "game/cAnimatedModel.h"
#include "game/drawState.h"
#include "game/physicsAllocator.h"
#include "game/cStreamPlayer.h"
#include "game/homeButton.h"
#include "game/video.h"
#include "game/textureLayer.h"
#include "game/cGameFile.h"
#include "game/cHardwarePad.h"

extern "C" {
extern "C" void physicsStepperDrawDebug(void* object);
}
extern "C" char* strcat(char* dst, const char* src);  // net/net_calls.h and script_calls.h declare it; both conflict with this file's includes
#if BUILD_VERSION >= BW2_EU
extern "C" void videoSetVerticalFilter(const u8* filter);
extern "C" const u8* videoGetVerticalFilter();
#endif                           // net/game_calls.h conflicts with net/gcnConsoleReset.h (resetUpdate)
extern s32 gCurrentMemoryFrame;                                // heap of the level being set up (1 or 2)
extern u8 gFrameCopyEnabled;
extern u32 gRetracesPerFrame;                                // retraces per game frame

struct sIconTexture {                                   // what textureFindByName loads
  u8 pad_00[0x24];
  u16 mWidth;
  u16 mHeight;
};

// the shape's pose: identity, then the position zeroed z first
struct sShapePose {
    sShapePose() {
        m[0] = 1.0f;
        m[1] = 0.0f;
        m[2] = 0.0f;
        m[3] = 0.0f;
        m[4] = 1.0f;
        m[5] = 0.0f;
        m[6] = 0.0f;
        m[7] = 0.0f;
        m[8] = 1.0f;
        m[11] = 0.0f;
        m[10] = 0.0f;
        m[9] = 0.0f;
    }

    f32 m[12];
};

struct sShapeDesc {                                     // 0x7C bytes
    sShapeDesc() {
        massSpaceInertia.z = 0.0f;
        massSpaceInertia.y = 0.0f;
        massSpaceInertia.x = 0.0f;
        linearVelocity[2] = 0.0f;
        linearVelocity[1] = 0.0f;
        linearVelocity[0] = 0.0f;
        angularVelocity[2] = 0.0f;
        angularVelocity[1] = 0.0f;
        angularVelocity[0] = 0.0f;
        wakeUpCounter = 0.39999998f;
        mass = 0.0f;
        linearDamping = 0.0f;
        angularDamping = 0.05f;
        maxAngularVelocity = -1.0f;
        flags = 0x100;
        sleepLinearVelocity = -1.0f;
        sleepAngularVelocity = -1.0f;
        CCDMotionThreshold = 0.0f;
        solverIterationCount = 4;
    }

  sShapePose mPose;
  sVector3 massSpaceInertia;                         // the wrapper's inertia
  f32 mass;                              // the wrapper's mass
  f32 linearVelocity[3];
  f32 angularVelocity[3];
  f32 wakeUpCounter;
  f32 linearDamping;
  f32 angularDamping;
  f32 maxAngularVelocity;
  f32 CCDMotionThreshold;
  u32 flags;
  f32 sleepLinearVelocity;
  f32 sleepAngularVelocity;
  u32 solverIterationCount;                              // the wrapper's solver iteration count
};

// ---- the file's data ----

struct sHbmController {                                 // one entry of the controller data HBMCalc takes (stride 0x10)
  u32 mpKpad;
  f32 mX;
  f32 mY;
  u32 mUseDevType;
};

// What HBMCreate takes (the SDK's HBMDataInfo): the files the menu shows and its settings.
struct sHbmData {
  void* mpLayout;                          // "homeBtn*.arc"
  void* mpSpeakerSe;                       // "SpeakerSe.arc"
  void* mpMessages;                        // "home.csv"
  void* mpConfig;                          // "config.txt"
  void* mpMemory;                          // the menu's work memory
  int (*mpSoundCallback)();                // homeButtonSoundCallback
  int mBackFlag;
  int mRegion;                             // the console's language, 0 when it has no layout of its own
  int mCursor;
  int mMessageFlag;
  u32 mConfigSize;
  u32 mMemorySize;
  f32 mFrameDelta;
  f32 mAdjustX;
  f32 mAdjustY;
  int mpAllocator;
};

sHbmData gHbmData;                                  // the data HBMCreate takes
sHbmController gHbmControllers[4];                         // the data HBMCalc takes

s32 gSavedPollsPerFrame = 4;                                   // polls per frame, kept while the menu is up
const char* gHomeIconName = "IconHomeNA";

u8 gHomeMenuUp;                                        // the menu is up
u8 gHomeMenuWanted;                                        // the menu is wanted
int gHomeButtonBlockCount;
OSTime gHomeIconTimerEnd;
int (*sHomeButtonEventCallback)(int);
void* sHomeIconTexture;                                     // the icon texture
void* sHomeIconSprite;                                     // its sprite
sVec2 sHomeIconPosition;                                      // the sprite's position
sVec2 sHomeIconSize;                                      // its size
#if BUILD_VERSION >= BW2_EU
const u8* sSavedVerticalFilter;                           // EU: the copy filter, kept while the menu is up
#endif

// The HOME Button Menu module's entry points, filled by the module loader.
void (*gHBMCreate)(const void*);                      // HBMCreate
void* gHBMDelete;                                     // HBMDelete
void (*gHBMInit)();                                 // HBMInit
int (*gHBMCalc)(const void*);                       // HBMCalc
void (*gHBMDraw)();                                 // HBMDraw
int (*gHBMGetSelectBtnNum)();                                  // HBMGetSelectBtnNum
void (*gHBMSetAdjustFlag)(int);                              // HBMSetAdjustFlag
void (*gHBMCreateDvdSound)(const char*, void*, u32);           // HBMCreateDvdSound
void (*gHBMUpdateSound)();                                 // HBMUpdateSound

extern "C" void callHBMCreate(const void* data) {
    gHBMCreate(data);
}

extern "C" void callHBMInit() {
    gHBMInit();
}

extern "C" int callHBMCalc(const void* data) {
    return gHBMCalc(data);
}

extern "C" void callHBMDraw() {
    gHBMDraw();
}

extern "C" int callHBMGetSelectBtnNum() {
    return gHBMGetSelectBtnNum();
}

extern "C" void callHBMSetAdjustFlag(int adjust) {
    gHBMSetAdjustFlag(adjust);
}

extern "C" void callHBMCreateDvdSound(const char* path, void* buffer, u32 size) {
    gHBMCreateDvdSound(path, buffer, size);
}

extern "C" void callHBMUpdateSound() {
    gHBMUpdateSound();
}

// Orthographic projection of the menu's screen: 832 x 456 wide, 608 x 456 otherwise.
extern "C" void homeButtonSetOrthoProjection(int wide) {
    Mtx44 matrix;
    if (wide) {
        C_MTXOrtho(matrix, 228.0f, -228.0f, -416.0f, 416.0f, 0.0f, 500.0f);
    } else {
        C_MTXOrtho(matrix, 228.0f, -228.0f, -304.0f, 304.0f, 0.0f, 500.0f);
    }
    GXSetProjection(matrix, GX_ORTHOGRAPHIC);
}

extern "C" void homeButtonSetVertexColorState() {
    Mtx matrix;
    PSMTXIdentity(matrix);
    GXLoadPosMtxImm(matrix, 3);
    GXClearVtxDesc();
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_CLR0, GX_POS_XY, GX_S8, 0);
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetZMode(1, GX_LEQUAL, 1);
    GXSetCurrentMtx(3);
}

extern "C" int homeButtonSoundCallback() {
    return 0;
}

extern "C" void homeButtonCreate() {
    homeButtonClearControllers();
    homeButtonLoadFiles();
    callHBMCreate(&gHbmData);
    homeButtonLoadSoundBank();
    callHBMSetAdjustFlag(videoGetWideScreen());
    gHomeMenuUp = 0;
    gHomeMenuWanted = 0;
    gHomeButtonBlockCount = 0;
}

// the directory is a function static: its load rises above the prologue's store (a global's waits for it)
extern sVec2 gHomeIconPos;
extern sVec2 gHomeIconSize;

extern "C" void homeButtonLoadIconTexture() {
    static const char* sDir = "data/Loading";
    textureGroupLoad(sDir, gHomeIconName, 0, gCurrentMemoryFrame);
    homeButtonCreateIconSprite(gHomeIconName, &gHomeIconPos, &gHomeIconSize);
}

sVec2 gHomeIconPos = {580.0f, 50.0f};
sVec2 gHomeIconSize = {56.0f, 56.0f};

// Loads the icon's texture and makes its sprite (position and size in the 640 x 480 screen; narrower on a 16:9 screen).
// position and size are not const: each copied word is loaded after the store before it (const_alias.cpp)
extern "C" void homeButtonCreateIconSprite(const char* name, sVec2* position, sVec2* size) {
    sHomeIconTexture = textureFindByName(name);
    if (sHomeIconTexture) {
        void* sprite = spriteFreelistTake(0x4C);
        if (sprite) {
            sprite = spriteConstructFromTexture(sprite, sHomeIconTexture);
        }
        sHomeIconSprite = sprite;
        if (sHomeIconSprite) {
            spriteSetLayerWrap((sSprite*)sHomeIconSprite, 0, 5);
            sHomeIconPosition = *position;
            sHomeIconSize = *size;
            if (videoGetWideScreen()) {
                sHomeIconSize.x *= 0.75f;
            }
        }
    }
}

extern "C" void homeButtonOnPress() {
    if (!gHomeMenuUp) {
        if (gHomeButtonBlockCount) {
            if (OSGetTime() > gHomeIconTimerEnd + (OS_TIMER_CLOCK / 1000) * 1000) {
                gHomeIconTimerEnd = OSGetTime() + (OS_TIMER_CLOCK / 1000) * 1500;
            }
        } else {
            gHomeMenuWanted = 1;
        }
    }
}

// Per frame: polls the controllers while the menu is up, opens it when asked, and acts on the button it reports.
extern "C" void homeButtonUpdate() {
    if (gHomeMenuUp) {
        for (int i = 0; i < CONTROLLER_SLOTS; i++) {
            controllerPoll(gControllerTable.mpController[i]);
        }
    }
    if (!gHomeMenuUp && gHomeMenuWanted) {
        homeButtonSuspendGame();
        callHBMInit();
        gHomeMenuUp = 1;
        gHomeMenuWanted = 0;
    }
    if (gHomeMenuUp) {
        if (callHBMCalc(gHbmControllers) >= 0) {
            switch (callHBMGetSelectBtnNum()) {
            case 1:
                resetLeaveGame(gResetHandler, 1);
                break;
            case 2:
                resetLeaveGame(gResetHandler, 0);
                break;
            default:
                homeButtonResumeGame();
                gHomeMenuUp = 0;
                break;
            }
        }
        callHBMUpdateSound();
    }
}

// Each sets the GX state and its shadow only when the shadow differs.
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

// The icon's draw state, stage 0: each helper sets one GX setting to the value homeButtonDrawIcon needs (the arguments of the call
// are in the comment) and skips the call when the shadow already holds the packed word.
static inline void setIconTevOrder() {                  // GXSetTevOrder(0, 0, 0, 4): texture 0 on coordinate 0, colour channel 4
    if (gGraphicsState.mStage[0].mTevOrder != 0x80000) {
        gGraphicsState.mStage[0].mTevOrder = 0x80000;
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    }
}

static inline void setIconTexCoordGen() {               // GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D)
    if (gGraphicsState.mTexCoordGen[0] != 0x1F47841) {
        gGraphicsState.mTexCoordGen[0] = 0x1F47841;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    }
}

static inline void setIconTevColorIn() {                // GXSetTevColorIn(0, 15, 15, 15, 8): the texture's colour
    if (gGraphicsState.mStage[0].mTevColorIn != 0x80F0F0F) {
        gGraphicsState.mStage[0].mTevColorIn = 0x80F0F0F;
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    }
}

static inline void setIconTevAlphaIn() {                // GXSetTevAlphaIn(0, 7, 5, 4, 7): the vertex alpha times the texture's alpha
    if (gGraphicsState.mStage[0].mTevAlphaIn != 0x7040507) {
        gGraphicsState.mStage[0].mTevAlphaIn = 0x7040507;
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
    }
}

static inline void setIconTevColorOp() {                // GXSetTevColorOp(0, 0, 0, 0, 1, 0): add, clamped
    if (gGraphicsState.mStage[0].mTevColorOp != 0x200) {
        gGraphicsState.mStage[0].mTevColorOp = 0x200;
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
}

static inline void setIconTevAlphaOp() {                // GXSetTevAlphaOp(0, 0, 0, 0, 1, 0): add, clamped
    if (gGraphicsState.mStage[0].mTevAlphaOp != 0x200) {
        gGraphicsState.mStage[0].mTevAlphaOp = 0x200;
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
}

// Draws the menu (when it is up): the module's screen, then puts the engine's GX state back to what it expects.
extern "C" void homeButtonDraw(int fadeIn) {
    if (!gHomeMenuUp) {
        return;
    }
    if (fadeIn) {
        gFrameCopyEnabled = 0;
        videoCopyFrameRepeated(4);
        videoDrawTextureOverOutput(0xFF);
    }
    homeButtonSetOrthoProjection(videoGetWideScreen());
    homeButtonSetVertexColorState();
    callHBMDraw();
    GXSetAlphaUpdate(1);
    // The cache reset as cMoviePlayer::draw.
    sGraphicsState* gx = (sGraphicsState*)(void*)&gGraphicsState;
    for (int i = 0; i < 4; i++) {
        gx->mSwapTable[i].mForce = 1;
    }
    gx->mNumChans = 0xFF;
    GXSetNumChans(1);
    gx->mTevColor[1].mColor = 0x12345678;
    gx->mTevColor[1].mMarker0C = 0x12345678;
    gx->mTevColor[1].mMarker08 = 0x12345678;
    for (u32 i = 0; i < 4; i++) {
        gx->mStage[(int)i].mTevOrder = -1;
        gx->mStage[(int)i].mTevColorIn = -1;
        gx->mStage[(int)i].mTevAlphaIn = -1;
        gx->mStage[(int)i].mTevColorOp = 0xFFFF;
        gx->mStage[(int)i].mTevAlphaOp = 0xFFFF;
        gGraphicsState.mSwapMode[(int)i].mRas = 4;
        gGraphicsState.mSwapMode[(int)i].mTex = 4;
    }
    gxClearVtxDescCached();
    textureClearBoundSlots();
    spriteResetDrawState();
    gxCacheInvalidate();
}

static inline sVec2 addVec2(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

// the icon: its colour, depth and two corners, then the texture rectangle
extern "C" void homeButtonDrawIcon() {
    if (!gHomeMenuUp && homeButtonCalcIconAlpha() && sHomeIconSprite) {
        spriteBindWithTevColour3((sSprite*)sHomeIconSprite);
        u8 alpha = homeButtonCalcIconAlpha();
        sIconTexture* texture = (sIconTexture*)sHomeIconTexture;
        u8 colour[4];
        colour[0] = 0xFF;
        colour[1] = 0xFF;
        colour[2] = 0xFF;
        colour[3] = alpha;
        s16 depth = gDrawLayerCount - 12;
        sVec2 from = sHomeIconPosition;
        sVec2 to = addVec2(sHomeIconSize, sHomeIconPosition);
        u16 uvOrigin[2];
        u16 uvSize[2];
        uvOrigin[0] = 0;
        uvOrigin[1] = 0;
        uvSize[0] = texture->mWidth;
        uvSize[1] = texture->mHeight;
        setNumTexGens(1);
        setNumTevStages(1);
        setIconTevOrder();
        setIconTexCoordGen();
        setIconTevColorIn();
        setIconTevColorOp();
        setIconTevAlphaIn();
        setIconTevAlphaOp();
        bool depthEnable = gDrawFlags.mFlag6;
        drawStateSetDepthTest(0);
        draw2dTexturedBox(&from, &to, depth, uvOrigin, uvSize, (const sU8Color*)colour);
        drawStateSetDepthTest(depthEnable);
        spriteResetDrawState();
    }
}

extern "C" void homeButtonSetControllerSample(int index, u32 value) {
    gHbmControllers[index].mpKpad = value;
    gHbmControllers[index].mUseDevType = 0;
}

extern "C" void homeButtonSetEventCallback(int (*callback)(int event)) {
    sHomeButtonEventCallback = callback;
}

extern "C" void homeButtonSuspendGame() {
    gSavedPollsPerFrame = gControllerTable.mPollsPerFrame;
    audioSuspend();
#if BUILD_VERSION >= BW2_EU
    gControllerTable.mpController[0]->mHomeButtonOnlyMask |= HOME_ONLY_MENU;
    gControllerTable.mpController[1]->mHomeButtonOnlyMask |= HOME_ONLY_MENU;
#else
    gControllerTable.mpController[0]->mbHomeButtonOnly = 1;
    gControllerTable.mpController[1]->mbHomeButtonOnly = 1;
#endif
    gControllerTable.resetStates();
    gControllerTable.stopPolling();
    gVideoPlayer.setPaused(1);
#if BUILD_VERSION >= BW2_EU
    // EU: the menu is drawn without the game's copy filter
    sSavedVerticalFilter = videoGetVerticalFilter();
    videoSetVerticalFilter(0);
#endif
}

extern "C" void homeButtonResumeGame() {
    gControllerTable.startPolling(gSavedPollsPerFrame);
    audioResume();
#if BUILD_VERSION >= BW2_EU
    gControllerTable.mpController[0]->mHomeButtonOnlyMask &= ~HOME_ONLY_MENU;
    gControllerTable.mpController[1]->mHomeButtonOnlyMask &= ~HOME_ONLY_MENU;
    videoSetVerticalFilter(sSavedVerticalFilter);
#else
    gControllerTable.mpController[0]->mbHomeButtonOnly = 0;
    gControllerTable.mpController[1]->mbHomeButtonOnly = 0;
#endif
}

// Loads the menu's files (layout for the console's language, speaker sounds, messages, config) into the data HBMCreate takes.
extern "C" void homeButtonLoadFiles() {
    char directory[17] = "data/HomeButton2";
    char name[32];
    strcpy(name, "");
    u8 language = SCGetLanguage();
    gHbmData.mRegion = language;
    switch (language) {
    case 0:
        strcat(name, "homeBtn.arc");
        break;
    case 1:
        strcat(name, "homeBtn_ENG.arc");
        break;
    case 2:
        strcat(name, "homeBtn_GER.arc");
        break;
    case 3:
        strcat(name, "homeBtn_FRA.arc");
        break;
    case 4:
        strcat(name, "homeBtn_SPA.arc");
        break;
    case 5:
        strcat(name, "homeBtn_ITA.arc");
        break;
    case 6:
        strcat(name, "homeBtn_NED.arc");
        break;
    default:
        gHbmData.mRegion = 0;
        strcat(name, "homeBtn.arc");
        break;
    }
    gHbmData.mpLayout = gameFileLoadWhole(directory, name, 0);
    strcpy(name, "");
    strcat(name, "SpeakerSe.arc");
    gHbmData.mpSpeakerSe = gameFileLoadWhole(directory, name, 0);
    strcpy(name, "");
    strcat(name, "home.csv");
    gHbmData.mpMessages = gameFileLoadWhole(directory, name, 0);
    strcpy(name, "");
    strcat(name, "config.txt");
    u32 configSize = 0;
    gHbmData.mpConfig = gameFileLoadWhole(directory, name, &configSize);
    gHbmData.mConfigSize = configSize;
    gHbmData.mpSoundCallback = homeButtonSoundCallback;
    gHbmData.mBackFlag = 0;
    gHbmData.mCursor = 0;
    gHbmData.mAdjustX = 1.3684211f;
    gHbmData.mAdjustY = 1.0f;
    gHbmData.mFrameDelta = 60.0f * (gVideoFrameSeconds * gRetracesPerFrame);
    gHbmData.mMemorySize = 0x80000;
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    gHbmData.mpMemory = heapAlloc(0x80000, 0, 4);
    memset(gHbmData.mpMemory, 0, gHbmData.mMemorySize);
    gHbmData.mpAllocator = 0;
}

// Loads the menu's sound bank "data/HomeButton2/HomeButtonSe.brsar" into a new block and gives it to the module.
extern "C" void homeButtonLoadSoundBank() {
    char directory[17] = "data/HomeButton2";
    char path[32];
    strcpy(path, directory);
    strcat(path, "/HomeButtonSe.brsar");
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    void* buffer = heapAlloc(0x80000, 0, 4);
    memset(buffer, 0, 0x80000);
    callHBMCreateDvdSound(path, buffer, 0x80000);
}

extern "C" void homeButtonClearControllers() {
    gHbmControllers[0].mX = 0.0f;
    gHbmControllers[0].mY = 0.0f;
    gHbmControllers[0].mUseDevType = 0;
    gHbmControllers[1].mX = 0.0f;
    gHbmControllers[1].mY = 0.0f;
    gHbmControllers[1].mUseDevType = 0;
    gHbmControllers[2].mX = 0.0f;
    gHbmControllers[2].mY = 0.0f;
    gHbmControllers[2].mUseDevType = 0;
    gHbmControllers[3].mX = 0.0f;
    gHbmControllers[3].mY = 0.0f;
    gHbmControllers[3].mUseDevType = 0;
}

extern "C" void* gameFileLoadWhole(const char* directory, const char* name, u32* sizeOut) {
    int file = openGameFile(directory, name, 1);
    u32 size = getGameFileSize(file);
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    void* buffer = heapAlloc(size, 0, 4);
    readGameFile(file, buffer, size);
    closeGameFile(file);
    if (sizeOut) {
        *sizeOut = size;
    }
    return buffer;
}

// How bright the menu's icon is: fades in over 250 ms, stays, and fades out over the last 250 ms of the timer.
extern "C" u8 homeButtonCalcIconAlpha() {
    OSTime now = OSGetTime();
    if (gHomeButtonBlockCount && now < gHomeIconTimerEnd) {
        f32 remaining = (f32)OSTicksToMilliseconds(gHomeIconTimerEnd - now);
        if (remaining < 250.0f) {
            return (u8)(255.0f * (remaining / 250.0f));
        }
        if (remaining < 1250.0f) {
            return 255;
        }
        return (u8)(255.0f * (1500.0f - remaining) / 250.0f);
    }
    return 0;
}
