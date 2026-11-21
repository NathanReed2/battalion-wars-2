// Start-up screens: the strap and the ESRB warning read from Data/Startup (".btf.gz"), shown while cGame::init's boot
// tasks run (the boot manager cBootSequence, built by cGame).
#include "game/cBootSequence.h"
#include "game/texture_layer_calls.h"
#include "game/cTextureGroup.h"
#include "game/boot_screens_calls.h"
#include "game/cViewer.h"
#include "game/sShort2.h"
#include "game/cFxString8Buf.h"
#include "game/cSceneRenderer.h"
#include "game/net/cPlayerInput.h"
#include "game/net/os_types.h"
#include "game/sSprite.h"
#include "game/net/cScreenImage.h"
#include "game/cHardwarePad.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/homeButton.h"
#include "game/video.h"

// the folder of the start-up files
const char* gStartupDataPath = "Data/Startup";

sScreenColour gWhite(255, 255, 255, 255);
sScreenColour gBlack(0, 0, 0, 255);

// the strap and the warning: the screens' names, colours and timings
static sScreenDescQuad kStrapDesc = {"", "", "", {gWhite, gWhite}, 21.5f, 2.0f, 0};
static sScreenDesc kWarningDesc = {"ESRBWarning.btf.gz", "esrb_warning", {gWhite, gWhite}, 2.0f, 2.0f, 1};

// moves a point into the 4:3 layout the sprites are drawn in; wide screen squeezes x
static void fitLayout(s16* point) {
    f32 x;
    f32 scale;
    point[0] += 16;
    point[1] += 16;
    x = point[0];
    if (gWideScreen) {
        f32 offset = 80.0f;
        scale = 0.75f;
        x = offset + scale * x;
    }
    point[0] = (s16)x;
}

static inline f32 extraWidth(sShort2 size) {
    return (660.0f * (f32)size.x / 608.0f - (f32)size.x) / 2.0f;
}

static inline sShort2 boxSize(const s16* topLeft, const s16* bottomRight) {
    sShort2 size;
    size.x = bottomRight[0] - topLeft[0];
    size.y = bottomRight[1] - topLeft[1];
    return size;
}

// widens a box on a wide screen: 660 / 608 of its width, split over both sides
static void widenBox(s16* topLeft, s16* bottomRight) {
    f32 extra = extraWidth(boxSize(topLeft, bottomRight));
    topLeft[0] -= (u16)extra;
    bottomRight[0] += (u16)extra;
}

void cStartupScreen::assign(const sScreenDesc* desc) {
    mPackName.assign(desc->mPackName);
    mTextureName.assign(desc->mTextureName);
    mColour[0] = desc->mColour[0];
    mColour[1] = desc->mColour[1];
    mFadeTime = desc->mFadeTime;
    mHoldTime = desc->mHoldTime;
    mDrawOver = desc->mDrawOver;
}

void cAnimatedStartupScreen::assignQuad(const sScreenDescQuad* desc) {
    mPackName.assign(desc->mPackName);
    mFirstName.assign(desc->mFirstName);
    mSecondName.assign(desc->mSecondName);
    mColour[0] = desc->mColour[0];
    mColour[1] = desc->mColour[1];
    mFadeTime = desc->mFadeTime;
    mHoldTime = desc->mHoldTime;
    mDrawOver = desc->mDrawOver;
}

void cStartupScreen::load(u32 group) {
    textureSetArenaKey(group);
    mpPack = textureGroupLoad(gStartupDataPath, mPackName.chars(), 1, 1);
    void* texture = textureFindByName(mTextureName.chars());
    void* sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, texture);
    }
    mpSprite = (sSprite*)sprite;
    if (sprite) {
        spriteSetLayerWrap((sSprite*)sprite, 0, 5);
    }
}

void cStartupScreen::draw(sU8Color colour) {
    sTexture* texture = (sTexture*)mpSprite->mLayers[0].mpTexture;
    int width = texture->mWidth;
    int height = texture->mHeight;
    sShort2 corner;
    sShort2 end;
    sShort2 origin;
    sShort2 size;
    corner.x = 0x130 - width / 2;
    corner.y = 0xE4 - height / 2;
    end.x = corner.x + width;
    end.y = corner.y + height;
    origin.x = 0;
    origin.y = 0;
    size.x = width;
    size.y = height;
    widenBox(&corner.x, &end.x);
    f32 topLeft[2] = {-107.0f, 0.0f};
    f32 bottomRight[2] = {747.0f, 480.0f};
    sShort2 from = corner;
    sShort2 to = end;
    fitLayout(&from.x);
    fitLayout(&to.x);
    viewMakeCurrentWithClearColour(&mColour[1]);
    if (mpSprite) {
        spriteBindWithTevColour3(mpSprite);
    }
    draw2dTexturedBoxS16(&from, &to, (u16)(gDrawLayerCount - 1), &origin, &size, mColour);
    draw2dFillRectFloats((const sVec2*)topLeft, (const sVec2*)bottomRight, (u16)gDrawLayerCount, (const u8*)&colour);
    if (mDrawOver) {
        homeButtonDrawIcon();
    }
    viewClearAndFrameEnd();
}

void cAnimatedStartupScreen::draw(sU8Color colour) {
    f32 frameTime = gVideoFrameSeconds;
    mTimer += frameTime;
    if (mTimer < 5.5f) {
        mpSprite = mpFirst;
    } else if (mTimer < 10.5f) {
        mpSprite = mpSecond;
    } else if (mTimer < 15.5f) {
        mpSprite = mpFirst;
    } else {
        mpSprite = mpSecond;
    }
    // the colour goes on as one word
    union { u32 w; sU8Color c; } u;
    u.w = *(u32*)&colour;
    cStartupScreen::draw(u.c);
}

#if BUILD_VERSION >= BW2_EU
#define FADE_ALPHA 128      // EU: the screens fade from half black
#else
#define FADE_ALPHA 255
#endif

void cStartupScreen::show(cBootSequence* boot) {
    int frame;
    bool skipped;
    int hold;
    int fade;
    bool pressed;
    cDiscErrorScreen* flags = gDiscErrorScreen;
    flags->mHoldClock = 0;
    f32 framesPerSecond = 1.0f / gVideoFrameSeconds;
    skipped = false;
    sU8Color colour;
    colour.r = kColourByteBlack[0];
    colour.g = kColourByteBlack[1];
    colour.b = kColourByteBlack[2];
    colour.a = kColourByteBlack[3];
    pressed = false;
    hold = (int)(mHoldTime * framesPerSecond);
    fade = (int)(mFadeTime * framesPerSecond);
    f32 half = 0.5f * framesPerSecond;
    u32 frameMs = (u32)(1000.0f * gVideoFrameSeconds);
    for (frame = 0; frame < fade; frame++) {
#if BUILD_VERSION >= BW2_EU
        boot->setDpdEnabled(0);
#endif
        if (frame > fade - (int)half) {
            f32 fadeMinusFrame = (f32)(fade - frame);
            colour.a = FADE_ALPHA - (u8)((f32)FADE_ALPHA / half * fadeMinusFrame);
        } else if (frame < (int)half) {
            f32 elapsed = (f32)frame;
            colour.a = FADE_ALPHA - (u8)((f32)FADE_ALPHA / half * elapsed);
        } else {
            colour.a = 0;
            if (!skipped && hold == 0) {
                skipped = true;
            }
        }
        sU8Color shown = colour;
        draw(shown);
        if (!skipped && hold != 0 && hold < frame) {
            skipped = true;
            gSkipStrapOnRestart = 1;
        }
        if (!skipped && colour.a == 0) {
            int remaining = hold - frame;
            if (remaining > 0) {
                f32 frameTime = gVideoFrameSeconds;
                f32 ms = (f32)(remaining * 1000);
                frame += boot->runTask((u32)(ms * frameTime)) / frameMs;
            }
        }
#if BUILD_VERSION < BW2_EU   // EU: no tasks while the screen fades
        else {
            frame += boot->runTask(frameMs >> 1) / frameMs;
        }
#endif
        if (flags->mHoldClock) {
            frame = 0;
            skipped = false;
            flags->mHoldClock = 0;
        }
        if (!pressed && skipped) {
            pressed = (padGetHeldButtons(gControllerTable.mpController[0]) & 0xFFFF7FFF) != 0;
            if (pressed) {
                frame = (int)((f32)fade - half);
            }
        }
        resetUpdate(gResetHandler);
    }
#if BUILD_VERSION >= BW2_EU
    boot->setDpdEnabled(1);
#endif
}

void cStartupScreen::unload() {
    if (mpSprite) {
        spriteDestruct(mpSprite, 1);
        mpSprite = 0;
    }
}

void cStartupScreen::clear() {
    mPackName.assign(cFxStringEmpty<cFxString8>::sValue);
    mTextureName.assign(cFxStringEmpty<cFxString8>::sValue);
}

void cStartupScreen::releasePack() {
    if (mpPack) {
        delete (cTextureGroup*)mpPack;
        mpPack = 0;
    }
}

void cAnimatedStartupScreen::load(u32 group) {
    textureSetArenaKey(group);
    mpPack = textureGroupLoad(gStartupDataPath, mPackName.chars(), 1, 1);
    void* texture = textureFindByName(mFirstName.chars());
    void* sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, texture);
    }
    mpFirst = (sSprite*)sprite;
    if (sprite) {
        spriteSetLayerWrap((sSprite*)sprite, 0, 5);
    }
    texture = textureFindByName(mSecondName.chars());
    sprite = spriteFreelistTake(0x4C);
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, texture);
    }
    mpSecond = (sSprite*)sprite;
    if (sprite) {
        spriteSetLayerWrap((sSprite*)sprite, 0, 5);
    }
}

void cAnimatedStartupScreen::unload() {
    mpSprite = 0;
    if (mpFirst) {
        spriteDestruct(mpFirst, 1);
        mpFirst = 0;
    }
    if (mpSecond) {
        spriteDestruct(mpSecond, 1);
        mpSecond = 0;
    }
}

void cAnimatedStartupScreen::clear() {
    cStartupScreen::clear();
    mFirstName.assign(cFxStringEmpty<cFxString8>::sValue);
    mSecondName.assign(cFxStringEmpty<cFxString8>::sValue);
}

void cStrapScreen::assignQuad(const sScreenDescQuad* desc) {
    cAnimatedStartupScreen::assignQuad(desc);
    localize();
}

// to =
static inline void setString(cFxString8& to, const cFxString8& from) {
    to.assign(from);
}

// file names "strap" + layout + language + ".btf.gz" (pack), "strapA..." and "strapB..." (the two pictures)
void cStrapScreen::localize() {
    cFxString8 strap("strap");
    cFxString8 a("A");
    cFxString8 b("B");
    cFxString8 size43("_608x456_");
    cFxString8 size169("_16_9_832x456_");
    cFxString8 japanese("jp");
    cFxString8 german("German");
    cFxString8 french("French");
    cFxString8 spanish("Spanish");
    cFxString8 europe("_EU");
    cFxString8 spanishSuffix(europe);   // copy of "_EU" (case 4 appends it)
    cFxString8 italian("Italian");
    cFxString8 dutch("Dutch");
    cFxString8 english("English");
    cFxString8 extension(".btf.gz");
    int ratio = SCGetAspectRatio();
    if (ratio != 1) {
        setString(mPackName, fxString8Concat(strap, size43));
        setString(mFirstName, fxString8Concat(fxString8Concat(strap, a), size43));
        setString(mSecondName, fxString8Concat(fxString8Concat(strap, b), size43));
        videoSetWideScreen(0);
        gWideScreen = 0;
    } else {
        setString(mPackName, fxString8Concat(strap, size169));
        setString(mFirstName, fxString8Concat(fxString8Concat(strap, a), size169));
        setString(mSecondName, fxString8Concat(fxString8Concat(strap, b), size169));
        videoSetWideScreen(1);
        gWideScreen = 1;
    }
    switch (SCGetLanguage()) {
    case 0:
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, japanese), extension));
        setString(mFirstName, fxString8Concat(mFirstName, japanese));
        setString(mSecondName, fxString8Concat(mSecondName, japanese));
        break;
    case 2:
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, german), extension));
        setString(mFirstName, fxString8Concat(mFirstName, german));
        setString(mSecondName, fxString8Concat(mSecondName, german));
        break;
    case 3:
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, french), extension));
        setString(mFirstName, fxString8Concat(mFirstName, french));
        setString(mSecondName, fxString8Concat(mSecondName, french));
        break;
    case 4:
        setString(mPackName, fxString8Concat(fxString8Concat(fxString8Concat(mPackName, spanish), spanishSuffix), extension));
        setString(mFirstName, fxString8Concat(fxString8Concat(mFirstName, spanish), spanishSuffix));
        setString(mSecondName, fxString8Concat(fxString8Concat(mSecondName, spanish), spanishSuffix));
        break;
    case 5:
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, italian), extension));
        setString(mFirstName, fxString8Concat(mFirstName, italian));
        setString(mSecondName, fxString8Concat(mSecondName, italian));
        break;
#if BUILD_VERSION >= BW2_EU
    case 6:     // EU: a Dutch strap, also the default
    default:
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, dutch), extension));
        setString(mFirstName, fxString8Concat(mFirstName, dutch));
        setString(mSecondName, fxString8Concat(mSecondName, dutch));
        break;
    case 1:
#else
    case 1:
    case 6:     // Dutch: the jump table sends it to the default as well
    default:
#endif
        setString(mPackName, fxString8Concat(fxString8Concat(mPackName, english), extension));
        setString(mFirstName, fxString8Concat(mFirstName, english));
        setString(mSecondName, fxString8Concat(mSecondName, english));
        break;
    }
}

inline cStrapScreen::cStrapScreen() {}

inline cStrapScreen::~cStrapScreen() {}

cBootSequence::cBootSequence(const sBootTask* tasks, int count) {
    mpTask = tasks;
    mTasksLeft = count;
    mGroup = 0x01020304;
    mStrap[0].assignQuad(&kStrapDesc);
    mWarning[0].assign(&kWarningDesc);
    mScreens[0] = &mStrap[0];
#if BUILD_VERSION < BW2_EU
    mScreens[1] = &mWarning[0];
#endif
}

void resetStartGlobalHelperThread() {
#if BUILD_VERSION < BW2_EU   // EU: the reset helper thread is not started
    resetStartHelperThread(gResetHandler);
#endif
}

void cBootSequence::run() {
    reserved();
    begin();
    u32 resetCode = OSGetResetCode();
    int skipStrap = 0;     // the strap is the first screen
    if (resetCode & 0xC0000000) {       // restarted, with the code 2 of OSRestart(gSkipStrapOnRestart ? 2 : 0): the strap was seen
        if (resetCode & 2) {
            skipStrap = 1;
        }
    }
    if (skipStrap) {
        gSkipStrapOnRestart = 1;
    }
#if BUILD_VERSION >= BW2_EU
    for (int i = 0; i < BOOT_SCREENS; i++) {    // EU: the strap is shown after a restart too
#else
    for (int i = skipStrap != 0; i < BOOT_SCREENS; i++) {
#endif
        mScreens[i]->load(mGroup++);
        mScreens[i]->show(this);
        holdColour(kColourByteBlack, 0.5f);
    }
    finishTasks();
    unloadScreens();
    end();
}

void cBootSequence::begin() {
    clearScreens();
    videoSetRetracesPerFrame(1);
    mSavedTimeScale = gCopyFilterScale;
    gCopyFilterScale = 1.0f;
#if BUILD_VERSION < BW2_EU   // EU: show switches the pointers (setDpdEnabled)
    if (gPlayerViews[0] && padIsDpdEnabled(gPlayerViews[0]->mpHandle)) {
        padDisableDpd(gPlayerViews[0]->mpHandle);
    }
    if (gPlayerViews[1] && padIsDpdEnabled(gPlayerViews[1]->mpHandle)) {
        padDisableDpd(gPlayerViews[1]->mpHandle);
    }
#endif
}

void viewMakeCurrentWithClearColour(void* colour) {
    frameBegin();
    viewMakeCurrent(gFullScreenView);
    viewSetClearColour(gFullScreenView, colour);
}

void viewClearAndFrameEnd() {
    viewClearCurrent(gFullScreenView);
    frameDrawFinish();
    frameEnd();
}

#if BUILD_VERSION >= BW2_EU
// EU
void cBootSequence::setDpdEnabled(int enabled) {
    for (int i = 0; i < 2; i++) {
        if (gControllerTable.mpController[i]) {
            if (!enabled) {
                if (padIsDpdEnabled(gControllerTable.mpController[i])) {
                    padDisableDpd(gControllerTable.mpController[i]);
                }
            } else if (!padIsDpdEnabled(gControllerTable.mpController[i])) {
                padEnableDpd(gControllerTable.mpController[i]);
            }
        }
    }
}
#endif

void cBootSequence::holdColour(u8* colour, f32 seconds) {
    int i = 0;
    f32 topLeft[2] = {-107.0f, 0.0f};
    f32 bottomRight[2] = {747.0f, 480.0f};
    int frames = (int)(seconds / gVideoFrameSeconds);
    for (; i < frames; i++) {
        viewMakeCurrentWithClearColour(colour);
        draw2dFillRectFloats((const sVec2*)topLeft, (const sVec2*)bottomRight, (u16)gDrawLayerCount, colour);
        homeButtonDrawIcon();
        viewClearAndFrameEnd();
        resetUpdate(gResetHandler);
    }
}

void cBootSequence::reserved() {
}

void cBootSequence::unloadScreens() {
    for (int i = BOOT_SCREENS - 1; i >= 0; i--) {
        mScreens[i]->unload();
    }
    clearScreens();
    for (int i = BOOT_SCREENS - 1; i >= 0; i--) {
        mScreens[i]->releasePack();
    }
    for (int i = 0; i < BOOT_SCREENS; i++) {
        mScreens[i]->clear();
    }
}

void cBootSequence::end() {
#if BUILD_VERSION < BW2_EU
    if (gPlayerViews[0] && !padIsDpdEnabled(gPlayerViews[0]->mpHandle)) {
        padEnableDpd(gPlayerViews[0]->mpHandle);
    }
    if (gPlayerViews[1] && !padIsDpdEnabled(gPlayerViews[1]->mpHandle)) {
        padEnableDpd(gPlayerViews[1]->mpHandle);
    }
#endif
    gCopyFilterScale = mSavedTimeScale;
    clearScreens();
}

u32 cBootSequence::runTask(u32 timeLeft) {
    if (mTasksLeft == 0 || !mpTask) {
        return 0;
    }
    if (!mpTask->mAlways && timeLeft < mpTask->mMinTime) {
        return 0;
    }
    u32 start = OSGetTick();
    mpTask->mCallback();
    u32 elapsed = (OSGetTick() - start) / (OS_TIMER_CLOCK / 1000);
    mTasksLeft--;
    mpTask++;
    return elapsed;
}

void cBootSequence::finishTasks() {
    while (mTasksLeft != 0) {
        runTask(-1);
    }
}

#include "game/cStartupScreenImpl.h"

