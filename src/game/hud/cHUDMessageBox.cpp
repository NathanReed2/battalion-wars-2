// A HUD component with a queue of messages and a sliding text box (cHUDMessageBox), and small helper functions.
#include "game/cHUDMessageBox.h"
#include "game/cHUDSoundBlock.h"
#include "game/cSprite.h"
#include "game/cWorldObject.h"
#include "game/cReflectionManager.h"
#include "game/findObject.h"
#include "game/cLevelSettings.h"
#include "game/cFontTable.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/net/cMissionData.h"
#include "game/cCamera.h"
#include "game/cCheatCodeReader.h"
#include "game/net/libc.h"
#include "game/startup_calls.h"        // hudPlaySoundAtCamera
#include "game/cViewer.h"
#include "game/engine_unit_calls.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/cCameraFade.h"
#include "game/net/cSaveData.h"
#include "game/gameLoop_calls.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerController.h"
#include "game/net/cNetGame.h"
#include "game/msl_math_calls.h"
#include "MSL/math.h"
#include "game/sSpriteBasetype.h"
#include "game/cSceneRenderer.h"
#include "game/engine_core_calls.h"
#include "game/net/sFont.h"
#include "game/cUnit.h"
#include "game/sU8ColorAligned.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cHUD.h"
#include "game/cStreamPlayer.h"
#include "game/sStringTable.h"
#include "game/cFont.h"
#include "game/cLog.h"
#include "game/video.h"
#include "game/hudTargetMarker.h"
#if BUILD_VERSION >= BW2_EU
#include "MSL/internal/wstring.h"
#endif

#pragma explicit_zero_data on

struct sFont;
class cPlayerController;

extern u8 kColourByteBlack[4];              // the clear colour (boot_screens_calls.h)
extern s32 gBitmapFontLineGapExtra;                // cFont: added to a bitmap font's line height
extern s32 kTextMultiByteGlyphSpacing;             // cFont: the gap after a wide glyph
extern u8 gWideScreen;                 // wide screen
extern const f32 kScoreEventBannerWidth;
#if BUILD_VERSION < BW2_JP
extern const sVec2 kSecondNamePlateX;
#endif
extern "C" {
int sprintf(char* buffer, const char* format, ...);
char* strcat(char* dst, const char* src);
}

// seven timings (start, end, third) set by the static initialiser
struct sTimes {
    f32 mStart;
    f32 mEnd;
    f32 mLength;
    sTimes(f32 start, f32 end, f32 length) : mStart(start), mEnd(end), mLength(length) {}
};

static sTimes sTimes0(0.0f, 1.0f, 1.2f);
static sTimes sTimes1(0.25f, 0.75f, 1.2f);
static sTimes sTimes2(0.5f, 0.75f, 1.2f);
static sTimes sTimes3(0.25f, 0.5f, 1.2f);
static sTimes sTimes4(0.7f, 1.2f, 1.2f);
static sTimes sTimes5(0.0f, 1.2f, 1.2f);
static sTimes sTimes6(0.0f, 0.5f, 0.5f);

sTextLine gMessageBoxLines[8];
s32 gMessageBoxLaidOutWidth;                        // the width the text was laid out for
f32 gNetworkScoreShownFirst;
f32 gNetworkScoreShownSecond;

cHUDSelectorMessageBox::cHUDSelectorMessageBox() {
}

cHUDMessageBoxState::cHUDMessageBoxState() {
    mState = 0;
    mNextState = 0;
    mbActive = 0;
    mTimer = 0;
    mSlideSpeed = 150.0f;
    mSlideOffset = 0.0f;
}

// The cameras of the local players are both ready (mFlags bit 2), or absent
static inline bool camerasReady() {
    bool ready = true;
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        ready = false;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        ready = false;
    }
    return ready;
}

// the widgets cleared by a pointer walk; the owner stored before the variables
cHUDMessageBox::cHUDMessageBox(cHUD* owner, cHUDVariables* variables)
    : mTextLeftX(0), mEntryCount(0), mbDrawn(0), mbCompletesMission(0), mbUntimedPosted(0), mLine0(0), mLine1(0), mLine2(0) {
    cSprite** widget = mpWidgets;
    for (int i = 0; i < 7; i++) {
        *widget++ = 0;
    }
    mbEventSoundPending = 0;
    mBannerStartTime = 0.0f;
    mbScoreBoxesRepositioned = 0;
    mBannerFlags = 0;
    mpHUD = owner;
    mpVariables = variables;
    mbMessageActive = 0;
    mbDrawn = 0;
    mbDelayNext = 0;
    mbDelaying = 0;
    mState = 0;
    mNextState = 0;
    mDelay = 0;
    mEntryCount = 0;
    mCooldownFrames = 0;
    mPictureBox.set(400, 120, 320, 80);
    mCloseMargin = 8;
    mOpenMargin = 0x20;
    mFrameColour.r = 0x58;
    mFrameColour.g = 0x5D;
    mFrameColour.b = 0x57;
    mFrameColour.a = 0x40;
    mShadowColour.r = 0x1C;
    mShadowColour.g = 0x1D;
    mShadowColour.b = 0x11;
    mShadowColour.a = 0x20;
    mTextColour.r = mTextColour.g = mTextColour.b = mTextColour.a = 0xD7;
    mRestBox.set(550, 400, 82, 400);
    mClipBox.set(0, 0, 0, 0);
    mFrameLines = 3;
    mpFont = gFontTable.mpFonts[3];
    mLineSpacing = 4;
    mStep = 0x20;
    mOpenStep = 9;
    mFrame = 0;
    hudMessageBoxBindWidgets(this);
    mLine0.mIconAlpha = 0;
    mLine0.mIconAngle = 0.0f;
    mLine0.mIconScale = 0.0f;
    mLine0.mColour.r = gProbeColour[0];
    mLine0.mColour.g = gProbeColour[1];
    mLine0.mColour.b = gProbeColour[2];
    mLine0.mColour.a = gProbeColour[3];
    mbSubtitlesOff = !(gSaveData.mOptions.mFlags & 1);
    hudMessageBoxRestartTiming(this);
    mbRequiresOwnUnit = 0;
    mbNextSameStyle = 0;
    mFramesSinceStart = 0;
    mbVoiceOverPending = 0;
    for (int i = 0; i < 8; i++) {
        gMessageBoxLines[i].mText[0] = 0;
    }
    mLine0.mFrameWidth = -1.0f;
    mLine0.mSide = 0;
    mLine1.mSide = 0;
    mLine2.mSide = 1;
    hudMessageBoxLayoutSideEntry(this);
    mbBoxClosed = 0;
    mPanelFadeTime = 0.0f;
    mbNextInterrupts = 0;
    mbRepositionScoreBoxes = 0;
    mLineCount = 3;
    for (int i = 0; i < 10; i++) {
        mpWidgetsC7[i] = hud()->getWidget(0xC7 + i);
    }
    hudPanelClearScoreEvents(this);
}

// defined after the box's constructor
inline cHUDMessage::~cHUDMessage() {}

cHUDMessageBox::~cHUDMessageBox() {
    if (mpWidgets[0]) {
        delete mpWidgets[0];
        mpWidgets[0] = 0;
    }
    if (mpWidgets[4]) {
        delete mpWidgets[4];
        mpWidgets[4] = 0;
    }
    if (mpWidgets[1]) {
        delete mpWidgets[1];
        mpWidgets[1] = 0;
    }
    if (mpWidgets[5]) {
        delete mpWidgets[5];
        mpWidgets[5] = 0;
    }
    if (mpWidgets[6]) {
        delete mpWidgets[6];
        mpWidgets[6] = 0;
    }
}

void hudMessageBoxBindWidgets(cHUDMessageBox* self) {
    s16 order = (u16)(gDrawLayerCount - 5);
    self->mpWidgets[0] = self->hud()->getWidget(0x9E);
    self->mpWidgets[0]->mOrder = order;
    self->mpWidgets[4] = self->hud()->getWidget(0xA2);
    self->mpWidgets[4]->mOrder = order;
    self->mpWidgets[2] = self->hud()->getWidget(0xA0);
    self->mpWidgets[2]->mOrder = order;
    self->mpWidgets[1] = self->hud()->getWidget(0x9F);
    self->mpWidgets[1]->mOrder = order;
    self->mpWidgets[5] = self->hud()->getWidget(0xA3);
    self->mpWidgets[5]->mOrder = order;
    self->mpWidgets[3] = self->hud()->getWidget(0xA1);
    self->mpWidgets[3]->mOrder = order;
    self->mpWidgets[6] = self->hud()->getWidget(0xA4);
    self->mpWidgets[6]->mOrder = order;
    self->mLine0.mpWidgets = self->mpWidgets;
    self->mLine1.mpWidgets = self->mpWidgets;
    self->mLine2.mpWidgets = self->mpWidgets;
}

void hudMessageBoxStartQueuedMessage(cHUDMessageBox* self) {
    sTextEntry text = *gMissionData->getTextAux(self->mEntries[0].mTextId);
    if (text.mpText) {
        wideStrCopy(self->mText, text.mpText);
    } else {
        self->mText[0] = 0;
    }
    self->mCurrent = self->mEntries[0];
    self->mbEventSoundPending = 1;
    hudMenuForwardMessagePage(self->hud(), self->mCurrent.mTextId, self->mCurrent.mStyle, self->mCurrent.mpEmitter, self->mCurrent.mbInterrupts);
    self->mState = 5;
    self->mbBoxClosed = 0;
    if (!self->mbScoreBoxesRepositioned) {
        self->mPanelFadeTime = 0.0f;
    }
    if (self->mCurrent.mDuration < 0.0f) {
        self->mEndTime = -1.0f;
    } else if (self->mCurrent.mDuration) {
        self->mEndTime = self->mCurrent.mDuration / 10.0f + hudMessageBoxGetTime(self, self->mCurrent.mClock);
    } else {
        self->mVoiceStartTime = hudMessageBoxGetTime(self, self->mCurrent.mClock);
        self->mEndTime = 0.0f;
    }
    hudMessageBoxRestartTiming(self);
    self->mDelay = 0;
    self->mTextLeftX = self->mRestBox.mX0;
    hudMessageBoxLayoutText(self);
    self->mLineIndex = 0;
    self->mNextLineTime = self->mLineSeconds + hudMessageBoxGetTime(self, self->mCurrent.mClock);
    self->mpLine = &gMessageBoxLines[self->mLineIndex];
    if (--self->mEntryCount != 0) {
        for (int i = 0; i < self->mEntryCount; i++) {
            self->mEntries[i] = self->mEntries[i + 1];
        }
    }
    hudMessageBoxStartVoiceOver(self, &text);
}

void cHUDMessageBox::update() {
    if (mCooldownFrames != 0) {
        mCooldownFrames--;
    }
    if (hudIsPauseFrameActive(hud()) && !hudIsMapMenuOpen(hud()) && !camerasReady()) {
        return;
    }
    if (!gCameraFade.mReady) {
        return;
    }
    if (mState == 0) {
        mLine0.mFrameWidth = -1.0f;
    }
    hudMessageBoxUpdateFade(this);
    hudMessageBoxResetSideEntry(this);
    hudMessageBoxLayoutSideEntry(this);
    hudPanelLayoutNamePlates(this);
    hudMessageBoxAdvanceTimers(this);
    mbDrawn = 0;
    switch (mState) {
    case 0:
        mbDelaying = 0;
        break;
    case 1:
        mbDelaying = 1;
        if (--mDelay == 0) {
            mState = mNextState;
        }
        break;
    case 2:
        hudMessageBoxSlideToRestBox(this);
        break;
    case 3:
        hudMessageBoxUpdateShown(this);
        break;
    case 4:
        hudMessageBoxCloseEdges(this);
        break;
    case 5:
        hudMessageBoxStepTextFade(this);
        if (mFramesSinceStart > 3 && mbVoiceOverPending) {
            sTextEntry text = *gMissionData->getTextAux(mCurrent.mTextId);
            hudMessageBoxStartVoiceOver(this, &text);
            mbVoiceOverPending = 0;
        }
        if (mbTimeElapsed) {
            mState = 6;
        }
        break;
    case 6:
        hudMessageBoxCheckFinished(this);
        break;
    case 7:
        hudMessageBoxAdvanceScale(this);
        if (mbTimeElapsed) {
            if (mEntryCount != 0) {
                hudMessageBoxStartQueuedMessage(this);
                mTextLeftX = (s16)gScreenSize[0];
                s16 width = textMeasureWidth(mpFont, mText);
                mTextFade = 0.0f;
                mTextLeftX = (s16)(mTextLeftX - width) / 2;
            } else {
                mbMessageActive = 0;
                mState = 0;
                mbBoxClosed = 1;
                if (!mbScoreBoxesRepositioned) {
                    mPanelFadeTime = 0.0f;
                }
            }
        }
        break;
    }
    mFramesSinceStart++;
}

void hudMessageBoxCheckFinished(cHUDMessageBox* self) {
    bool done = false;
    if (gGame.mpGameLoop->mMode != 4) {
        if (self->mEndTime < 0.0f) {
            done = false;
        } else if (self->mEndTime != 0.0f) {
            f32 length = sTimes4.mEnd - sTimes4.mStart;
            done = hudMessageBoxGetTime(self, self->mCurrent.mClock) > self->mEndTime - length;
        } else if (streamPlayerIsMonoFinished(gStreamPlayer)) {
            double now = hudMessageBoxGetTime(self, self->mCurrent.mClock);
            f32 earliest = 4.0f + self->mVoiceStartTime;
            f32 end = now;
            f32 gap = end - earliest;
            self->mEndTime = gap >= 0.0f ? end : earliest;
            self->mEndTime += sTimes4.mEnd - sTimes4.mStart;
        }
    }
    if (done) {
        self->mState = 7;
        hudMessageBoxRestartTiming(self);
        if (self->mEntryCount != 0 && self->mEntries[0].mStyle == self->mCurrent.mStyle) {
            self->mbNextSameStyle = 1;
        } else {
            self->mbNextSameStyle = 0;
        }
        streamPlayerStopMono(gStreamPlayer);
    }
}

void hudMessageBoxUpdateShown(cHUDMessageBox* self) {
}

void hudMessageBoxSlideToRestBox(cHUDMessageBox* self) {
    self->mBox.mX1 -= self->mStep;
    self->mBox.mX0 += self->mStep;
    if (self->mBox.mX1 < self->mRestBox.mX1) {
        self->mBox.mX1 = self->mRestBox.mX1;
        self->mBox.mX0 = self->mRestBox.mX0;
        self->mState = 3;
        if ((s32)self->mCurrent.mObjectId.mValue != gNoObject[0]) {
            cWorldObject* object = static_cast<cWorldObject*>(findObject(self->mCurrent.mObjectId));
            object->mFlags |= 0x40;
        }
    }
}

// the rest box's left edge read inside an inline: hudMessageBoxCloseEdges loads it again for mTextLeftX
static inline s16 restLeftOf(const cHUDMessageBox* box) { return box->mRestBox.mX0; }

void hudMessageBoxCloseEdges(cHUDMessageBox* self) {
    self->mBox.mX1 += self->mStep;
    self->mBox.mX0 -= self->mStep;
    if (self->mBox.mX1 + self->mCloseMargin >= self->mBox.mX0) {
        if (self->mEntryCount != 0) {
            hudMessageBoxStartQueuedMessage(self);
            self->mBox.mX0 = self->mRestBox.mX1;
            self->mBox.mY0 = self->mRestBox.mY1;
            self->mBox.mX1 = self->mRestBox.mX0;
            self->mBox.mY1 = self->mRestBox.mY0;
            self->mState = 2;
            self->mTextLeftX = restLeftOf(self);
        } else {
            self->mState = 0;
            self->mbBoxClosed = 1;
            if (!self->mbScoreBoxesRepositioned) {
                self->mPanelFadeTime = 0.0f;
            }
        }
        if (self->mbCompletesMission) {
            gMissionComplete = 1;
            gMissionWon[0] = 0;
        }
    }
}

// the sprite's UV corners through a local each
static inline sVec2 topLeftUV(const cSprite* sprite) {
    sVec2 uv;
    uv = sprite->mTopLeftUV;
    return uv;
}

static inline sVec2 bottomRightUV(const cSprite* sprite) {
    sVec2 uv;
    uv = sprite->mBottomRightUV;
    return uv;
}

// in mode 4 (gGame), the frame, the title (text 9) and the picture of the message (widget 0x89 + mCurrent.mPictureId, blinking)
void hudMessageDrawPictureMessage(cHUDMessageBox* self) {
    cSprite* frame = self->hud()->getWidget(0x7B);
    sU8Color shade;
    shade.r = 0x40;
    shade.g = 0x40;
    shade.b = 0x40;
    shade.a = 0xDC;
    drawQuad(shade);
    sVec2 pos;
    self->mPictureBox.mX0 = 360;
    self->mPictureBox.mY0 = 240;
    pos.x = 320.0f;
    pos.y = 290.0f;
    if (self->mCurrent.mPictureId != -1) {
        self->mPictureBox.mY0 = 90;
        pos.y += 100.0f;
    }
    sGUIColour colour;
    colour.packed = *(u32*)gProbeColour;
    frame->setColour(colour.rgba);
    frame->setPos(pos);
    frame->draw(1, 1, 0);
    const sTextEntry* title = gMissionData->getTextAux(9);
    sVec2 titlePos;
    titlePos.x = 20.0f + pos.x;
    titlePos.y = pos.y - 12.0f;
    textDrawWide(gFontTable.mpFonts[3], title->mpText, &titlePos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
    if (self->mCurrent.mPictureId != -1) {
        cSprite* back = self->hud()->getWidget(0x89);
        pos.x = 320.0f;
        pos.y = 230.0f;
        back->setPos(pos);
        back->draw(1, 1, 0);
        int picture = self->mCurrent.mPictureId;
        if (picture != 0) {
            if ((self->mFrame >> 2) & 2) {
                cSprite* sprite;
                if (picture == 0x2A) {
                    sprite = self->hud()->getWidget(0x8D);
                    sVec2 topLeft = topLeftUV(sprite);
                    sVec2 bottomRight = bottomRightUV(sprite);
                    sVec2 box;
                    sVec2 size;
                    box.x = 256.0f;
                    box.y = 128.0f;
                    size.x = bottomRight.x - topLeft.x;
                    size.y = bottomRight.y - topLeft.y;
                    pos.x = 320.0f - box.x / 2.0f + topLeft.x + size.x / 2.0f;
                    pos.y = 230.0f - box.y / 2.0f + topLeft.y + size.y / 2.0f;
                    sprite->setPos(pos);
                    sprite->draw(1, 1, 0);
                    sprite = self->hud()->getWidget(0x93);
                } else {
                    sprite = self->hud()->getWidget(picture + 0x89);
                }
                sVec2 topLeft = topLeftUV(sprite);
                sVec2 bottomRight = bottomRightUV(sprite);
                sVec2 box;
                sVec2 size;
                box.x = 256.0f;
                box.y = 128.0f;
                size.x = bottomRight.x - topLeft.x;
                size.y = bottomRight.y - topLeft.y;
                pos.x = 320.0f - box.x / 2.0f + topLeft.x + size.x / 2.0f;
                pos.y = 230.0f - box.y / 2.0f + topLeft.y + size.y / 2.0f;
                sprite->setPos(pos);
                sprite->draw(1, 1, 0);
            }
            self->mFrame++;
        }
    }
}

void cHUDMessageBox::render() {
    if (hudIsPauseFrameActive(hud()) && !hud()->mpMenu->mbTutorialPause && !camerasReady()) {
        return;
    }
    if (cCheatCodeReader::sInstance->mField3C & 1) {
        return;
    }
    hudMessageDrawNetworkPanels(this);
    if (gGame.mpGameLoop->mMode == 4) {
        hudMessageDrawPictureMessage(this);
    }
    switch (mState) {
    case 1:
        break;
    case 2:
    case 4:
        hudMessageDrawTextMessage(this);
        break;
    case 3:
        break;
    case 5:
    case 6:
    case 7:
        hudMessageDrawTextMessage(this);
        hudMessageDrawStyledText(this);
        break;
    }
}

// The controllers (as in cHUD)
static inline cPlayerController* controllerOf(int index) {
    return reinterpret_cast<cPlayerController*>(gPlayerControllers->mpPlayer[index]);
}

// the frame and the text; once per message the event sound of mCurrent.mKind
void hudMessageDrawTextMessage(cHUDMessageBox* self) {
    if (self->mbSubtitlesOff) {
        hudMessageBoxDrawFrameAndTextId(self, &self->mLine0);
        return;
    }
    if (gGame.mpGameLoop->mMode == 4) {
        return;
    }
    hudMessageBoxDrawFrameAndTextId(self, &self->mLine0);
    if (self->mCurrent.mKind > 0 && self->mState != 5) {
        if (self->mbEventSoundPending) {
            switch (self->mCurrent.mKind) {
            case 1:
            case 3:
                hudPlayEventSound(&controllerOf(gGame.mIsNetworkGame ? 0 : self->hud()->mHUDNumber)->self200(), 0x15);
                break;
            case 2:
            case 4:
                hudPlayEventSound(&controllerOf(gGame.mIsNetworkGame ? 0 : self->hud()->mHUDNumber)->self200(), 0x16);
                break;
            }
            self->mBannerStartTime = hudMessageBoxGetTime(self, 1);
            self->mbEventSoundPending = 0;
        }
        hudPanelDrawScoreBanner(self);
    }
    self->mFrame++;
}

// the hidden panels' fade
void hudMessageDrawNetworkPanels(cHUDMessageBox* self) {
    if (gLevelSettings->mLevelType != 3) {
        return;
    }
    bool ready = true;
    if (gLocalCameras[0] && !(gLocalCameras[0]->mFlags & 4)) {
        ready = false;
    }
    if (gLocalCameras[1] && !(gLocalCameras[1]->mFlags & 4)) {
        ready = false;
    }
    f32 fade;
    if (ready && !self->mbScoreBoxesRepositioned) {
        fade = 0.0f;   // both consoles ready: the panels are hidden
    } else {
        hudSideEntryDrawFrame(&self->mLayoutFlag, &self->mLine1, 0, 3, 0);
        hudSideEntryDrawFrame(&self->mLayoutFlag, &self->mLine2, 0, 3, 0);
        hudMessageDrawNamePlates(self);
        hudMessageDrawNetworkScores(self);
        hudMessageDrawCommanderHeads(self);
        hudMessageDrawNamePlateSides(self);
        hudPanelDrawScoreEvent(self, 0);
        hudPanelDrawScoreEvent(self, 1);
    }
}

// the network panels' offset from mLine1 / mLine2 and the name plate's width (JP: wider plates, 3 px nearer the middle)
#if BUILD_VERSION >= BW2_JP
static const f32 kNetworkPanelInset = 20.0f;
static const f32 kNamePlateWidth = 140.0f;
#else
static const f32 kNetworkPanelInset = 25.0f;
static const f32 kNamePlateWidth = 105.0f;
#endif

// the two players' name plates of a network game (widgets 0x11F, 0x120, 0x121 at mLine1 / mLine2) and the names
void hudMessageDrawNamePlates(cHUDMessageBox* self) {
    sVec2 posA = self->mLine1.mPos;
    sVec2 posB = self->mLine2.mPos;
#if BUILD_VERSION >= BW2_JP
    sU8Color colour;
    sVec2 scale = {1.0f, 1.4f};     // JP: the plates start taller
    sVec2 pos;
#else
    sVec2 pos;
    sU8Color colour;
    sVec2 scale = {1.0f, 1.25f};
#endif
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];

    cSprite* sprite = self->hud()->getWidget(0x11F);
    posA.x += kNetworkPanelInset;
    posA.y -= 18.0f;
    pos.y = posA.y;
    colour.a = self->mLine1.mColour.a;
    sVec2 leftA = sprite->mSize;
    pos.x = posA.x - 0.5f * kNamePlateWidth - 0.5f * leftA.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    sprite = self->hud()->getWidget(0x121);
    sVec2 rightA = sprite->mSize;
    pos.x = posA.x + 0.5f * kNamePlateWidth + 0.5f * rightA.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    pos.x = posA.x;
    sprite = self->hud()->getWidget(0x120);
    sprite->setColour(colour);
    sVec2 middleA = sprite->mSize;
    scale.x = kNamePlateWidth / middleA.x;
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    posB.x -= kNetworkPanelInset;
    posB.y -= 18.0f;
    pos.y = posB.y;
    colour.a = self->mLine1.mColour.a;
    scale.x = 1.0f;
    scale.y = 1.25f;
    sprite = self->hud()->getWidget(0x11F);
    sVec2 leftB = sprite->mSize;
    pos.x = posB.x - 0.5f * kNamePlateWidth - 0.5f * leftB.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    sprite = self->hud()->getWidget(0x121);
    sVec2 rightB = sprite->mSize;
    pos.x = posB.x + 0.5f * kNamePlateWidth + 0.5f * rightB.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    pos.x = posB.x;
    sprite = self->hud()->getWidget(0x120);
    sprite->setColour(colour);
    sVec2 middleB = sprite->mSize;
    scale.x = kNamePlateWidth / middleB.x;
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

#if BUILD_VERSION >= BW2_EU
    // EU: each name as the fonts can draw it: every character's low byte, at most 30, the rest zeroed
    wchar_t name[30];
    const wchar_t* player = gGame.mpSession->getPlayerName(0);
    int length = wcslen(player);
    for (int i = 0; i < 30; i++) {
        name[i] = i < length ? (u8)player[i] : 0;
    }
#else
    const wchar_t* name = gGame.mpSession->getPlayerName(0);
#endif
    u32 width = textMeasureWidth(gFontTable.mpFonts[3], name);
    pos.x = posA.x - 0.5f * width;
    pos.y = posA.y - 13.0f;
    textDrawWide(gFontTable.mpFonts[3], name, &pos, &colour, 0, (u16)(gDrawLayerCount - 5) - 1, 1);
#if BUILD_VERSION >= BW2_EU
    player = gGame.mpSession->getPlayerName(1);
    length = wcslen(player);
    for (int i = 0; i < 30; i++) {
        name[i] = i < length ? (u8)player[i] : 0;
    }
#else
    name = gGame.mpSession->getPlayerName(1);
#endif
    width = textMeasureWidth(gFontTable.mpFonts[3], name);
    pos.x = posB.x - 0.5f * width;
    pos.y = posB.y - 13.0f;
    textDrawWide(gFontTable.mpFonts[3], name, &pos, &colour, 0, (u16)(gDrawLayerCount - 5) - 1, 1);
}

f32 gScorePulseFirst = 1.0f;                 // the pulse of the first score: seconds since it changed, 1 when still
f32 gScorePulseSecond = 1.0f;                 // the same for the second

// the two scores of a network game: a box (widgets 0x122, 0x123, 0x124) and four digits each
void hudMessageDrawNetworkScores(cHUDMessageBox* self) {
    f32 value;
    int thousands;
    int hundreds;
    int tens;
    int units;
    f32 pulse;
    int leading;
    sVec2 posA = self->mLine1.mPos;
    sVec2 posB = self->mLine2.mPos;
    sVec2 pos;
    sVec2 scale = {1.0f, 0.9f};
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];

    cSprite* sprite = self->hud()->getWidget(0x122);
    colour.a = self->mLine1.mColour.a;
    posA.x += kNetworkPanelInset;
    posA.y += 12.0f;
    pos.y = posA.y;
    sVec2 leftA = sprite->mSize;
    pos.x = posA.x - 45.0f - 0.5f * leftA.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    sprite = self->hud()->getWidget(0x124);
    sVec2 rightA = sprite->mSize;
    pos.x = 45.0f + posA.x + 0.5f * rightA.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    pos.x = posA.x;
    sprite = self->hud()->getWidget(0x123);
    sprite->setColour(colour);
    sVec2 middleA = sprite->mSize;
    scale.x = 90.0f / middleA.x;
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    posB.x -= kNetworkPanelInset;
    posB.y += 12.0f;
    pos.y = posB.y;
    scale.x = 1.0f;
    scale.y = 0.9f;
    colour.a = self->mLine1.mColour.a;
    sprite = self->hud()->getWidget(0x122);
    sVec2 leftB = sprite->mSize;
    pos.x = posB.x - 45.0f - 0.5f * leftB.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    sprite = self->hud()->getWidget(0x124);
    sVec2 rightB = sprite->mSize;
    pos.x = 45.0f + posB.x + 0.5f * rightB.x;
    sprite->setColour(colour);
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    pos.x = posB.x;
    sprite = self->hud()->getWidget(0x123);
    sprite->setColour(colour);
    sVec2 middleB = sprite->mSize;
    scale.x = 90.0f / middleB.x;
    sprite->setScale(scale);
    sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sprite->setPos(pos);
    sprite->draw(1, 1, 0);

    // the scores, pulsing for a second after they change (the second keeps the first one's pulse when it does not); no
    // leading zeroes
    pulse = 1.0f;
    value = (u32)gMissionData->mScores[self->mLine2.mArmy].mCur[3];
    thousands = (int)(0.001f * value);
    hundreds = (int)(0.01f * (value - 1000.0f * thousands));
    tens = (int)(0.1f * (value - 1000.0f * thousands - 100.0f * hundreds));
    units = (int)(value - 1000.0f * thousands - 100.0f * hundreds - 10.0f * tens);
    pos.x = posA.x - 27.0f;
    pos.y = posA.y;
    if (1.0f == gScorePulseFirst) {
        if (value != gNetworkScoreShownFirst) {
            gScorePulseFirst = 0.0f;
        }
    } else {
        double wave = cos(3.0f * (6.2831855f * gScorePulseFirst));
        f32 dt = gFrameTime;
        pulse = 0.5f * (f32)wave + 0.5f;
        gScorePulseFirst += dt;
        gScorePulseFirst = minByDifference(gScorePulseFirst, 1.0f);
    }
    gNetworkScoreShownFirst = value;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)(self->mLine1.mColour.a * pulse);
    leading = hudPanelDrawDigit(self, thousands, pos, colour, 1);
    pos.x += 18.0f;
    leading = hudPanelDrawDigit(self, hundreds, pos, colour, leading);
    pos.x += 18.0f;
    leading = hudPanelDrawDigit(self, tens, pos, colour, leading);
    pos.x += 18.0f;
    hudPanelDrawDigit(self, units, pos, colour, leading);

    value = (u32)gMissionData->mScores[self->mLine1.mArmy].mCur[3];
    thousands = (int)(0.001f * value);
    hundreds = (int)(0.01f * (value - 1000.0f * thousands));
    tens = (int)(0.1f * (value - 1000.0f * thousands - 100.0f * hundreds));
    units = (int)(value - 1000.0f * thousands - 100.0f * hundreds - 10.0f * tens);
    pos.x = posB.x - 27.0f;
    pos.y = posB.y;
    if (1.0f == gScorePulseSecond) {
        if (value != gNetworkScoreShownSecond) {
            gScorePulseSecond = 0.0f;
        }
    } else {
        double wave = cos(3.0f * (6.2831855f * gScorePulseSecond));
        f32 dt = gFrameTime;
        pulse = 0.5f * (f32)wave + 0.5f;
        gScorePulseSecond += dt;
        gScorePulseSecond = minByDifference(gScorePulseSecond, 1.0f);
    }
    gNetworkScoreShownSecond = value;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)(self->mLine1.mColour.a * pulse);
    leading = hudPanelDrawDigit(self, thousands, pos, colour, 1);
    pos.x += 18.0f;
    leading = hudPanelDrawDigit(self, hundreds, pos, colour, leading);
    pos.x += 18.0f;
    leading = hudPanelDrawDigit(self, tens, pos, colour, leading);
    pos.x += 18.0f;
    hudPanelDrawDigit(self, units, pos, colour, leading);
}

f32 gScoreDigitScale = 1.0f;                 // the scale of the score digits

// setColour with a word-aligned colour (sU8Color is word-aligned): the by-value argument is copied as one word
static inline void setColour(cSprite* sprite, sU8ColorAligned colour) {
    sprite->mColour = colour;
}

// draws digit (widget 0xC7 + digit) at pos; a zero while leading is set is drawn at half alpha. Returns whether
// the next digit still leads (this one was a leading zero)
int hudPanelDrawDigit(cHUDMessageBox* self, int digit, sVec2 pos, sU8Color colour, int leading) {
    int zero = 1;
    if (digit == 0 && leading) {
        colour.a = (u8)(colour.a / 2.0f);
    } else {
        zero = 0;
    }
    setColour(self->mpWidgetsC7[digit], *(sU8ColorAligned*)&colour);
    self->mpWidgetsC7[digit]->setScale(gScoreDigitScale);
    self->mpWidgetsC7[digit]->setPos(pos);
    self->mpWidgetsC7[digit]->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    self->mpWidgetsC7[digit]->draw(1, 1, 0);
    return zero;
}

f32 gNamePlateLeftSideScale = 1.0f;                 // the scales and angles of the two widgets 0x15 / 0x16 (hudMessageDrawNamePlateSides)
f32 gNamePlateLeftSideAngle = 0.0f;
f32 gNamePlateRightSideScale = 1.0f;
f32 gNamePlateRightSideAngle = 0.0f;
f32 gCommanderHeadLeftScale = 1.0f;                 // the scales of the two CO heads (hudMessageDrawCommanderHeads)
f32 gCommanderHeadRightScale = 1.0f;

// widgets 0x15 and 0x16 beside the two name plates (110 to the left of the first, 110 to the right of the second)
void hudMessageDrawNamePlateSides(cHUDMessageBox* self) {
    cSprite* sprite = self->hud()->getWidget(0x15);
    sVec2 pos = self->mLine1.mPos;
    sVec2 offset = {110.0f, 35.0f};
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = self->mLine1.mColour.a;
    sprite->mOrder = gDrawLayerCount - 5;
    pos.x -= offset.x;
    pos.y += offset.y;
    sprite->setPos(pos);
    sVec2 scale;
    scale.x = gNamePlateLeftSideScale;
    scale.y = gNamePlateLeftSideScale;
    sprite->setScale(scale);
    sprite->setColour(colour);
    sVec2 rotation;
    rotation.x = sin(gNamePlateLeftSideAngle);
    rotation.y = cos(gNamePlateLeftSideAngle);
    sprite->setRotation(rotation);
    sprite->draw(1, 1, 0);

    pos = self->mLine2.mPos;
    pos.x += offset.x;
    pos.y += offset.y;
    sprite = self->hud()->getWidget(0x16);
    sprite->mOrder = gDrawLayerCount - 5;
    sprite->setPos(pos);
    sVec2 scale2;
    scale2.x = gNamePlateRightSideScale;
    scale2.y = gNamePlateRightSideScale;
    sprite->setScale(scale2);
    sprite->setColour(colour);
    sVec2 rotation2;
    rotation2.x = sin(gNamePlateRightSideAngle);
    rotation2.y = cos(gNamePlateRightSideAngle);
    sprite->setRotation(rotation2);
    sprite->draw(1, 1, 0);
}

// the COs' heads at the two name plates, happy for the side ahead and sad for the other (both sad when even);
// the first is mirrored
void hudMessageDrawCommanderHeads(cHUDMessageBox* self) {
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    f32 scoreA = (u32)gMissionData->mScores[self->mLine2.mArmy].mCur[3];
    f32 scoreB = (u32)gMissionData->mScores[self->mLine1.mArmy].mCur[3];
    cSprite* headA;
    cSprite* headB;
    if (scoreA < scoreB) {
        headA = gLevelSettings->getCOHeadSad(self->mLine1.mArmy);
        headB = gLevelSettings->getCOHeadHappy(self->mLine2.mArmy);
    } else if (scoreA > scoreB) {
        headA = gLevelSettings->getCOHeadHappy(self->mLine1.mArmy);
        headB = gLevelSettings->getCOHeadSad(self->mLine2.mArmy);
    } else {
        headA = gLevelSettings->getCOHeadSad(self->mLine1.mArmy);
        headB = gLevelSettings->getCOHeadSad(self->mLine2.mArmy);
    }
    sVec2 pos;
    colour.a = self->mLine1.mColour.a;
    pos = self->mLine1.mHeadPos;
    pos.x -= 9.0f;
    pos.y -= 10.0f;
    if (headA) {
        headA->mFlags |= SPRPROP_XMIRRORED;
        headA->setColour(colour);
        headA->setScale(gCommanderHeadLeftScale);
        headA->mOrder = (u16)(gDrawLayerCount - 5) - 1;
        headA->setPos(pos);
        headA->draw(1, 1, 0);
        headA->mFlags &= ~SPRPROP_XMIRRORED;
    }
    colour.a = self->mLine2.mColour.a;
    pos = self->mLine2.mHeadPos;
    pos.x += 9.0f;
    pos.y -= 10.0f;
    if (headB) {
        headB->mFlags &= ~SPRPROP_XMIRRORED;
        headB->setColour(colour);
        headB->setScale(gCommanderHeadRightScale);
        headB->mOrder = (u16)(gDrawLayerCount - 5) - 1;
        headB->setPos(pos);
        headB->draw(1, 1, 0);
    }
}

// the message text in the colour of its style (hudGetMessageStyleColour), laid out again when the width changed.
// The emitter's frame and texel corners are unused.
void hudMessageDrawStyledText(cHUDMessageBox* self) {
    if (self->mbSubtitlesOff) {
        return;
    }
    volatile struct {
        u32 lo;
        u32 hi;
    } frame;
    frame.lo = 0;
    frame.hi = 0;
    volatile u16 bottom, right, top, left;
    volatile u16* rightOut = &right;
    volatile u16* bottomOut = &bottom;
    volatile u16* leftOut = &left;
    volatile u16* topOut = &top;
    if (self->mCurrent.mpEmitter) {
        const sVec2& bottomRight = self->mCurrent.mpEmitter->mBottomRightUV;
        *rightOut = (u16)bottomRight.x;
        *bottomOut = (u16)bottomRight.y;
        const sVec2& topLeft = self->mCurrent.mpEmitter->mTopLeftUV;
        *leftOut = (u16)topLeft.x;
        *topOut = (u16)topLeft.y;
    }
    sU8Color colour;
    union {
        u32 word;
        sU8Color colour;
    } style;                                    // the style's colour word (hudTargetMarker's mTextColours) read by bytes
    style.word = hudGetMessageStyleColour(self->mCurrent.mStyle);
    colour.r = style.colour.r;
    colour.g = style.colour.g;
    colour.b = style.colour.b;
    colour.a = style.colour.a;
#if BUILD_VERSION >= BW2_JP
    hudDrawTextCentred(&self->mLayoutFlag, &self->mLine0, self->mTextFade, (sFont*)self->mpFont, colour, self->mText);
#else
    if (gMessageBoxLaidOutWidth != (s32)self->mLine0.mWidth) {
        hudMessageBoxLayoutText(self);
    }
    hudDrawTextLinesCentred(&self->mLayoutFlag, &self->mLine0, self->mTextFade, (sFont*)self->mpFont, colour, gMessageBoxLines);
#endif
}

#if BUILD_VERSION >= BW2_JP
// JP: the lines of a text, one more than its line-break codes
u32 textCountLines(const wchar_t* text) {
    u32 count = 0;
    for (; *text != 0; text++) {
        u32 length = textGetEscapeCodeLength(text, 2);
        if (length == 1 || length == 2) {
            count++;
        }
    }
    return count + 1;
}

// JP: draws text centred on entry's text y in a box entry's width wide, its own line breaks only; glyph
// spacing and line gap 1 for the draw; alpha cubed fades it
void hudDrawTextCentred(u8*, sHUDSideFrame* __restrict entry, f32 alpha, sFont* font, sU8Color colour, const wchar_t* text) {
    s32 spacing = kTextMultiByteGlyphSpacing;
    s32 lineGap = gBitmapFontLineGapExtra;
    f32 x = entry->mTextX;
    kTextMultiByteGlyphSpacing = 1;
    gBitmapFontLineGapExtra = 1;
    u32 count = textCountLines(text);
    int height = (s16)(font->mHeight * font->mScale);
    if (font->mIsBitmap) {
        height += gBitmapFontLineGapExtra;
    }
    f32 scale = gCurrentView->mHeight / gScreenSizeCopy[1];
    f32 y = (int)(scale * (entry->mTextY - (u32)((count >> 1) * (height - gBitmapFontLineGapExtra))));
    if (count & 1) {
        y = y - height / 2;
    }
    sU8Color shadow;                // unused: textDrawInBox draws no shadow
    sU8Color textColour;
    textColour = colour;
    shadow.a = (u8)(colour.a * alpha);
    textColour.a = (u8)(alpha * (alpha * (colour.a * alpha)));
    static s32 sTextOffsetX;
    static s32 sTextOffsetY;
    sVec2 pos;
    pos.x = x + sTextOffsetX;
    pos.y = y + sTextOffsetY;
    sVec2 corner = pos;
    corner.x += (s32)entry->mWidth;
    corner.y += count * height;
    sVec2 align;                    // zeroed as words
    *(u32*)&align.x = 0;
    *(u32*)&align.y = 0;
    textDrawInBox(font, text, &pos, &corner, &align, (u8*)&textColour, (u16)(gDrawLayerCount - 5), 0);
    kTextMultiByteGlyphSpacing = spacing;
    gBitmapFontLineGapExtra = lineGap;
}
#else

// draws the laid-out lines of text (to the first empty one) centred on entry's text y, with a shadow
// kColourByteBlack; alpha fades the shadow and, cubed, the text
void hudDrawTextLinesCentred(u8*, sHUDSideFrame* __restrict entry, f32 alpha, sFont* font, sU8Color colour, sTextLine* lines) {
    f32 x = entry->mTextX;
    u32 count = 0;
    for (u32 i = 0; lines[i].mText[0] != 0 && i < 8; i++) {
        count++;
    }
    int height = (s16)(font->mHeight * font->mScale);
    if (font->mIsBitmap) {
        height += gBitmapFontLineGapExtra;
    }
    f32 scale = gCurrentView->mHeight / gScreenSizeCopy[1];
    f32 y = (int)(scale * (entry->mTextY - (u32)((count >> 1) * (height - 5))));
    if (count & 1) {
        y = y - height / 2;
    }
    sU8Color shadow;
    shadow.r = kColourByteBlack[0];
    shadow.g = kColourByteBlack[1];
    shadow.b = kColourByteBlack[2];
    shadow.a = kColourByteBlack[3];
    sU8Color text = colour;
    shadow.a = (u8)(colour.a * alpha);
    text.a = (u8)(alpha * (alpha * (colour.a * alpha)));
    static s32 sTextOffsetX;        // never written
    sVec2 pos;
    pos.x = x + sTextOffsetX;
    pos.y = y;
    for (int i = 0; lines[i].mText[0] != 0; i++) {
        textDrawAligned(font, lines[i].mText, &pos, &text, &shadow, 0, (u16)(gDrawLayerCount - 5));
        pos.y += height - 5;
    }
}
#endif

bool hudMessageBoxIsTextQueued(cHUDMessageBox* self, u32 textId) {
    for (u32 i = 0; i < self->mEntryCount; i++) {
        if (textId == self->mEntries[i].mTextId) {
            return true;
        }
    }
    return false;
}

// posts a message (text, the second text, subject, style, tenths of a second: below 0 none, 0 until the
// voice-over ends): shown at once while the box is idle (state 0; after 30 frames when mbDelayNext asks for a delay), else
// queued unless 20 are queued or the text already is; a sets mbCompletesMission
void hudMessageBoxPostMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter,
                 u8 clock) {
    sTextEntry entry = *gMissionData->getTextAux(text);
    if (!self->mbUntimedPosted && (f32)tenths < 0.0f) {
        self->mbUntimedPosted = 1;
    }
    if (self->mState == 0) {
        hudMessageBoxStartVoiceOver(self, &entry);
        if (entry.mpText) {
            wideStrCopy(self->mText, entry.mpText);
        } else {
            self->mText[0] = 0;
        }
        self->mCurrent.mTextId = text;
        self->mCurrent.mText2Id = text2;
        self->mCurrent.mObjectId = subject;
        self->mCurrent.mStyle = style;
        self->mCurrent.mbTimed = 0;
        self->mCurrent.mDuration = (f32)tenths;
        self->mCurrent.mPictureId = -1;
        self->mCurrent.mpEmitter = (cSprite*)emitter;
        self->mCurrent.mClock = clock;
        self->mCurrent.mKind = 0;
        hudMessageBoxLayoutText(self);
        self->mLineIndex = 0;
        self->mNextLineTime = self->mLineSeconds + hudMessageBoxGetTime(self, clock);
        self->mNextState = 5;
        self->mTextLeftX = (s16)gScreenSize[0];
        self->mTextLeftX = (s16)(self->mTextLeftX - (s16)textMeasureWidth(self->mpFont, self->mText)) / 2;
        self->mTextFade = 0.0f;
        self->mScrollOffset = 0.0f;
        self->mScrollTime = 0.0f;
        self->mCloseScaleX = 4.0f;
        self->mCloseAlpha = 0.1f;
        self->mCloseScaleY = 4.0f;
        if (self->mbDelayNext) {
            self->mState = 1;
            self->mDelay = 30;
            self->mbDelayNext = 0;
        } else {
            self->mState = 5;
            self->mbBoxClosed = 0;
            if (!self->mbScoreBoxesRepositioned) {
                self->mPanelFadeTime = 0.0f;
            }
            if ((f32)tenths < 0.0f) {
                self->mEndTime = -1.0f;
            } else if (tenths != 0) {
                self->mEndTime = (f32)tenths / 10.0f + hudMessageBoxGetTime(self, clock);
            } else {
                self->mVoiceStartTime = hudMessageBoxGetTime(self, clock);
                self->mEndTime = 0.0f;
            }
            hudMessageBoxRestartTiming(self);
            self->mDelay = 0;
        }
    } else if (self->mEntryCount < 20 && !hudMessageBoxIsTextQueued(self, text)) {
        self->mEntries[self->mEntryCount].mTextId = text;
        self->mEntries[self->mEntryCount].mText2Id = text2;
        self->mEntries[self->mEntryCount].mObjectId = subject;
        self->mEntries[self->mEntryCount].mStyle = style;
        self->mEntries[self->mEntryCount].mbTimed = 0;
        self->mEntries[self->mEntryCount].mDuration = (f32)tenths;
        self->mEntries[self->mEntryCount].mPictureId = -1;
        self->mEntries[self->mEntryCount].mpEmitter = (cSprite*)emitter;
        self->mEntries[self->mEntryCount].mClock = clock;
        self->mEntries[self->mEntryCount].mKind = 0;
        self->mEntryCount++;
    }
    if (a) {
        self->mbCompletesMission = 1;
    }
}

// posts a message shown for its text's own time (10 x textEntryGetShownSeconds; 7 s with no time and no
// voice-over), with kind (mKind) and mbNextInterrupts (cleared after): shown at once while the box is idle, else queued
void hudMessageBoxPostTimedMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter,
                 bool clock, int kind) {
    sTextEntry entry = *gMissionData->getTextAux(text);
    f32 duration = (f32)tenths;                 // the given time, replaced by the text's own
    duration = 10.0f * textEntryGetShownSeconds(&entry, gGame.mLanguage);
    cHUDMessage message;
    if (0.0f == duration && (!entry.mpVoiceBank || !*entry.mpVoiceBank)) {
        duration = 70.0f;
    }
    if (!self->mbUntimedPosted && duration < 0.0f) {
        self->mbUntimedPosted = 1;
    }
    message.mTextId = text;
    message.mText2Id = text2;
    message.mObjectId = subject;
    message.mStyle = style;
    message.mbTimed = 1;
    message.mDuration = duration;
    message.mPictureId = -1;
    message.mpEmitter = (cSprite*)emitter;
    message.mClock = clock;
    message.mKind = kind;
    message.mbInterrupts = self->mbNextInterrupts;
    if (self->mState == 0) {
        hudMessageBoxShowMessage(self, &message);
    } else {
        hudMessageBoxQueueMessage(self, &message);
    }
    if (a) {
        self->mbCompletesMission = 1;
    }
    self->mbNextInterrupts = 0;
}

// shows message at once: its text, the HUD's message page, the box's layout, timing and fade
void hudMessageBoxShowMessage(cHUDMessageBox* self, cHUDMessage* message) {
    sTextEntry entry = *gMissionData->getTextAux(message->mTextId);
    self->mbVoiceOverPending = 1;
    if (entry.mpText) {
        wideStrCopy(self->mText, entry.mpText);
    } else {
        self->mText[0] = 0;
    }
    self->mCurrent = *message;
    self->mbEventSoundPending = 1;
    hudMenuForwardMessagePage(self->hud(), message->mTextId, message->mStyle, message->mpEmitter, message->mbInterrupts);
    hudMessageBoxRestartTiming(self);
    hudMessageBoxLayoutText(self);
    self->mLineIndex = 0;
    self->mNextLineTime = self->mLineSeconds + hudMessageBoxGetTime(self, message->mClock);
    self->mNextState = 5;
    self->mTextLeftX = (s16)gScreenSize[0];
    s16 width = textMeasureWidth(self->mpFont, self->mText);
    self->mTextFade = 0.0f;
    self->mTextLeftX = (s16)(self->mTextLeftX - width) / 2;
    self->mScrollOffset = 0.0f;
    self->mScrollTime = 0.0f;
    self->mCloseScaleX = 4.0f;
    self->mCloseAlpha = 0.1f;
    self->mCloseScaleY = 4.0f;
    self->mState = 5;
    self->mbBoxClosed = 0;
    if (!self->mbScoreBoxesRepositioned) {
        self->mPanelFadeTime = 0.0f;
    }
    if (message->mDuration < 0.0f) {
        self->mEndTime = -1.0f;
    } else if (message->mDuration) {
        self->mEndTime = message->mDuration / 10.0f + hudMessageBoxGetTime(self, message->mClock);
    } else {
        self->mVoiceStartTime = hudMessageBoxGetTime(self, message->mClock);
        self->mEndTime = 0.0f;
    }
    hudMessageBoxRestartTiming(self);
    self->mDelay = 0;
    hudMessageBoxUpdateFade(self);
    hudMessageBoxResetSideEntry(self);
    hudMessageBoxLayoutSideEntry(self);
}

// queues message while another shows; one that interrupts (mbInterrupts) with nothing queued replaces the shown
// one (the queue is forgotten first); the last queued one is dropped when it was itself an interrupting one
void hudMessageBoxQueueMessage(cHUDMessageBox* self, cHUDMessage* message) {
    if (self->mCurrent.mbInterrupts && !self->mEntryCount) {
        hudMessageBoxForgetQueued(self);
        hudMessageBoxShowMessage(self, message);
        return;
    }
    if (self->mEntryCount) {
        int last = self->mEntryCount - 1;
        if (self->mEntries[last].mbInterrupts) {
            self->mEntryCount = last;
        }
    }
    if (self->mEntryCount < 20 && !hudMessageBoxIsTextQueued(self, message->mTextId)) {
        self->mEntries[self->mEntryCount] = *message;
        self->mEntryCount++;
    }
}

// posts a pause message (mbTimed set, no emitter) as hudMessageBoxPostMessage does; shown at once it carries picture (mPictureId,
// widget 0x89 + it) and no clock, queued no picture and the clock
void hudMessageBoxPostPauseMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, int picture,
                 u8 clock) {
    sTextEntry entry = *gMissionData->getTextAux(text);
    if (!self->mbUntimedPosted && (f32)tenths < 0.0f) {
        self->mbUntimedPosted = 1;
    }
    if (self->mState == 0) {
        hudMessageBoxStartVoiceOver(self, &entry);
        if (entry.mpText) {
            wideStrCopy(self->mText, entry.mpText);
        } else {
            self->mText[0] = 0;
        }
        self->mCurrent.mTextId = text;
        self->mCurrent.mText2Id = text2;
        self->mCurrent.mObjectId = subject;
        self->mCurrent.mStyle = style;
        self->mCurrent.mbTimed = 1;
        self->mCurrent.mDuration = (f32)tenths;
        self->mCurrent.mPictureId = picture;
        self->mCurrent.mpEmitter = 0;
        self->mCurrent.mClock = 0;
        self->mCurrent.mKind = 0;
        hudMessageBoxLayoutText(self);
        self->mLineIndex = 0;
        self->mNextLineTime = self->mLineSeconds + hudMessageBoxGetTime(self, clock);
        self->mNextState = 5;
        self->mTextLeftX = (s16)gScreenSize[0];
        s16 width = textMeasureWidth(self->mpFont, self->mText);
        self->mTextFade = 0.0f;
        self->mTextLeftX = (s16)(self->mTextLeftX - width) / 2;
        self->mScrollOffset = 0.0f;
        self->mScrollTime = 0.0f;
        self->mCloseScaleX = 4.0f;
        self->mCloseAlpha = 0.1f;
        self->mCloseScaleY = 4.0f;
        self->mState = 5;
        self->mbBoxClosed = 0;
        if (!self->mbScoreBoxesRepositioned) {
            self->mPanelFadeTime = 0.0f;
        }
        if ((f32)tenths < 0.0f) {
            self->mEndTime = -1.0f;
        } else if (tenths != 0) {
            self->mEndTime = (f32)tenths / 10.0f + hudMessageBoxGetTime(self, clock);
        } else {
            self->mVoiceStartTime = hudMessageBoxGetTime(self, clock);
            self->mEndTime = 0.0f;
        }
        hudMessageBoxRestartTiming(self);
        self->mDelay = 0;
    } else if (self->mEntryCount < 20 && !hudMessageBoxIsTextQueued(self, text)) {
        self->mEntries[self->mEntryCount].mTextId = text;
        self->mEntries[self->mEntryCount].mText2Id = text2;
        self->mEntries[self->mEntryCount].mObjectId = subject;
        self->mEntries[self->mEntryCount].mStyle = style;
        self->mEntries[self->mEntryCount].mbTimed = 1;
        self->mEntries[self->mEntryCount].mDuration = (f32)tenths;
        self->mEntries[self->mEntryCount].mPictureId = -1;
        self->mEntries[self->mEntryCount].mpEmitter = 0;
        self->mEntries[self->mEntryCount].mClock = clock;
        self->mEntries[self->mEntryCount].mKind = 0;
        self->mEntryCount++;
    }
    if (a) {
        self->mbCompletesMission = 1;
    }
}

void hudMessageBoxForgetQueued(cHUDMessageBox* self) {
    for (int i = 0; i < self->mEntryCount; i++) {
        if (i < 20) {
            hudMenuForwardMessagePage(self->hud(), self->mEntries[i].mTextId, self->mEntries[i].mStyle, self->mEntries[i].mpEmitter,
                        self->mEntries[i].mbInterrupts);
        }
    }
    if (self->mEntryCount != 0) {
        hudPlaySoundAtCamera(self->hud(), 0x17, 0, 0);
    }
    self->mState = 0;
    self->mbBoxClosed = 1;
    if (!self->mbScoreBoxesRepositioned) {
        self->mPanelFadeTime = 0.0f;
    }
    self->mText[0] = 0;
    self->mCurrent.mText2Id = 0xFFFF;
    self->mCurrent.mObjectId.mValue = gNoObject[0];
    self->mEntryCount = 0;
    self->mbDelayNext = 1;
    self->mFramesSinceStart = 0;
    streamPlayerStopMono(gStreamPlayer);
    self->mbUntimedPosted = 0;
}

void hudMessageBoxStartVoiceOver(cHUDMessageBox*, const sTextEntry* text) {
    if (text->mpVoiceBank && *text->mpVoiceBank) {
        char file[0x100];
        strcpy(file, text->mpVoiceFile);
        strcat(file, ".adp");
        streamPlayerStartMono(gStreamPlayer, text->mpVoiceBank, file, 1);
    }
}

void hudMessageBoxLayoutText(cHUDMessageBox* self) {
    u32 width = (u16)self->mLine0.mWidth;
    gMessageBoxLaidOutWidth = width;
    self->mLineCount = textLayoutWrapLines(self->mText, (sFont*)self->mpFont, width, gMessageBoxLines);
    if (self->mCurrent.mText2Id != 0xFFFF) {
        if (self->mLineSeconds < 1.0f) {
            self->mLineSeconds = 1.0f;
        }
    } else {
        self->mLineSeconds = 2.0f;
    }
}

int textGetEscapeCodeLength(const wchar_t* text, u32 length) {
    if (length >= 5 && text[0] == L'\\' && (text[1] == L'C' || text[1] == L'c')) {
        return 5;
    }
#if BUILD_VERSION >= BW2_EU
    // EU: length 2 asks for a line break: the code "\n" (2) or a newline (1)
    if (length == 2) {
        if (text[0] == '\\' && (text[1] == 'n' || text[1] == 'N')) {
            return 2;
        }
        if (text[0] == '\n') {
            return 1;
        }
    }
#endif
    return 0;
}

// The advance of character c in font (its glyph record's second byte, plus 1)
static inline u8 glyphAdvance(sFont* font, wchar_t c) {
    int glyph = fontGetGlyphIndex(font, c);
    return (*(u32*)(font->mpData->mpGlyphs + ((u16)glyph + font->mpRange->mBase - font->mpRange->mFirst) * 8 + 0x10) >> 8) + 1;
}

// lays text out in lines of at most width pixels in font, broken after the last space, '|' or newline that
// fits (or where the width runs out); colour codes (\Cxxx) are copied whole and the last one starts the next line again.
// Returns the number of lines; the line after the last is empty
#if BUILD_VERSION >= BW2_JP
#pragma opt_dead_assignments off
#endif
int textLayoutWrapLines(wchar_t* text, sFont* font, u32 width, void* table) {
    sTextLine* line;
    wchar_t* src = text;
#if BUILD_VERSION >= BW2_JP
    u32 bytes;
    u32 codeBytes;
#endif
    wchar_t* breakAt;
    wchar_t* breakOut;
    const wchar_t* code = 0;
    u32 codeLength = 0;
    int lineWidth;
    int count = 0;
    int left = 0;
    for (const wchar_t* p = src; *p; p++) {
        left++;
    }
    int breakLeft = 0;
    wchar_t* out;
#if BUILD_VERSION < BW2_JP
    u32 bytes;
    u32 codeBytes;
#endif
    out = ((sTextLine*)table)->mText;
    line = (sTextLine*)table;
    *out = 0;
    while (*src) {
        breakAt = 0;
        breakOut = 0;
        lineWidth = 0;
#if BUILD_VERSION >= BW2_JP
        while (*src) {          // JP: no width limit, a line ends only at a line-break code
#else
        while (*src && lineWidth + glyphAdvance(font, *src) < (int)width) {
#endif
            wchar_t c = *src;
#if BUILD_VERSION >= BW2_EU
            if (c == L' ' || c == '|' || textGetEscapeCodeLength(src, 2)) {
#else
            if (c == L' ' || c == '|' || c == L'\n') {
#endif
                breakAt = src;
                breakLeft = left;
                breakOut = out;
#if BUILD_VERSION >= BW2_EU
                if (textGetEscapeCodeLength(src, 2)) {
#else
                if (c == L'\n') {
#endif
                    break;
                }
            }
            int n = textGetEscapeCodeLength(src, left);
            if (n) {
                code = src;
                codeLength = n;
                bytes = n * 2;
                memcpy(out, src, bytes);
                out = (wchar_t*)((u8*)out + bytes);
                src = (wchar_t*)((u8*)src + bytes);
                left -= n;
            } else {
#if BUILD_VERSION >= BW2_JP
                u8 advance = fontGetBitmapCharWidth(font, *src);
#else
                u8 advance = glyphAdvance(font, *src);
#endif
#if BUILD_VERSION >= BW2_JP
                lineWidth += advance;
                *out = *src;
#elif BUILD_VERSION >= BW2_EU
                *out = *src;
                lineWidth += advance;
#endif
#if BUILD_VERSION >= BW2_EU
                if ((u32)textGetEscapeCodeLength(src, 2) == 2) {
                    src++;
                    out++;
                    left--;
                }
                src++;
                out++;
                left--;
#else
                left--;
                *out++ = *src++;
                lineWidth += advance;
#endif
            }
        }
        if (*src && breakAt && breakOut) {
            *breakOut = 0;
            src = breakAt;
            left = breakLeft;
        } else {
            *out = 0;
        }
#if BUILD_VERSION >= BW2_EU
        while (*src && (*src <= L' ' || *src == '|' || textGetEscapeCodeLength(src, 2))) {
            if ((u32)textGetEscapeCodeLength(src, 2) == 2) {
                src++;
                left--;
            }
            src++;
            left--;
        }
#else
        while (*src && (*src <= L' ' || *src == '|' || *src == L'\n')) {
            src++;
            left--;
        }
#endif
        line++;
        out = line->mText;
        count++;
        if (code && *src) {
            codeBytes = codeLength * 2;
            memcpy(out, code, codeBytes);
            out = (wchar_t*)((u8*)out + codeBytes);
        }
        *out = 0;
    }
    return count;
}
#if BUILD_VERSION >= BW2_JP
#pragma opt_dead_assignments reset
#endif

// A colour copied as one word
static inline sU8Color wordColour(const sU8Color& colour) {
    sGUIColour copy;
    copy.packed = *(const u32*)&colour;
    return copy.rgba;
}

// Turns sprite to angle: its rotation (sin, cos)
static inline void setAngle(cSprite* sprite, const f32& angle) {
    sVec2 rotation;
    rotation.x = sinf(angle);
    rotation.y = cosf(angle);
    sprite->setRotation(rotation);
}

// The draw order of the message box's frame pieces: just in front of the HUD's layer
static inline u16 frameOrder() {
    return (u16)((u16)(gDrawLayerCount - 5) - 0.1f);
}

f32 gSideFrameSideAngle = 0.0f;                 // the angles of the frame's three pieces (hudSideEntryDrawFrame)
f32 gSideFrameEdgeAngle = 0.0f;
f32 gSideFrameHeadAngle = 0.0f;

// a widget's size by value
template <class W> static inline sVec2 sizeOf(const W* widget) { return widget->mSize; }
// draws entry's frame: unless noFrame, the back (widget 4) stretched for lines (from 3 on, at most 5) and the
// two side pieces (widget 2, the second mirrored or not by mSide), raised by half the stretch when raise; then the head
// (widget 0) and the icon mpIcon beside it. Returns the back's height (stretched)
f32 hudSideEntryDrawFrame(u8* flag, void* record, int noFrame, int lines, int raise) {
    sHUDSideFrame* entry = (sHUDSideFrame*)record;
    int n = lines >= 5 ? 5 : lines;
#if BUILD_VERSION >= BW2_JP
    f32 lineScale = n / 3.0f;
    lineScale *= 1.15f;                 // JP: the frame 15 % taller per line
#else
    f32 lineScale = n / 3.0f;
#endif
    sVec2 head = entry->mHeadPos;
    sVec2 side = entry->mSidePos;
    sVec2 back = entry->mPos;
    f32 scale = maxByDifference(lineScale, 1.0f);
    f32 height = sizeOf(entry->mpWidgets[4]).y;
    f32 stretched = height;
    if (entry->mSide) {
        entry->mpWidgets[0]->mFlags |= 0x2000;
        entry->mpWidgets[2]->mFlags |= 0x2000;
    }
    if (!noFrame) {
        f32 raised = 0.0f;
        if (raise) {
            raised = 0.5f * (scale - 1.0f) * height;
            entry->mTextY += raised;
        }
        stretched *= scale;
        sVec2 frameScale = entry->mScale1C;
        frameScale.y *= scale;
        entry->mpWidgets[4]->drawFrame();
        entry->mpWidgets[4]->setColour(wordColour(entry->mColour));
        entry->mpWidgets[4]->setScale(frameScale);
        entry->mpWidgets[4]->mOrder = frameOrder();
        back.y += raised;
        entry->mpWidgets[4]->setPos(back);
        entry->mpWidgets[4]->draw(1, 1, 0);
        frameScale.x = 1.0f;
        entry->mpWidgets[2]->drawFrame();
        entry->mpWidgets[2]->setColour(wordColour(entry->mColour));
        setAngle(entry->mpWidgets[2], gSideFrameSideAngle);
        entry->mpWidgets[2]->setScale(frameScale);
        entry->mpWidgets[2]->mOrder = frameOrder();
        side.y += raised;
        entry->mpWidgets[2]->setPos(side);
        entry->mpWidgets[2]->draw(1, 1, 0);
        if (entry->mSide) {
            entry->mpWidgets[2]->mFlags &= ~0x2000;
            head.x += 0.5f * sizeOf(entry->mpWidgets[2]).x;
        } else {
            entry->mpWidgets[2]->mFlags |= 0x2000;
            head.x -= 0.5f * sizeOf(entry->mpWidgets[2]).x;
        }
        entry->mpWidgets[2]->drawFrame();
        entry->mpWidgets[2]->setColour(wordColour(entry->mColour));
        setAngle(entry->mpWidgets[2], gSideFrameEdgeAngle);
        entry->mpWidgets[2]->setScale(frameScale);
        entry->mpWidgets[2]->mOrder = frameOrder();
        head.y += raised;
        entry->mpWidgets[2]->setPos(head);
        entry->mpWidgets[2]->draw(1, 1, 0);
    }
    entry->mpWidgets[0]->drawFrame();
    entry->mpWidgets[0]->setColour(wordColour(entry->mColour));
    setAngle(entry->mpWidgets[0], gSideFrameHeadAngle);
    entry->mpWidgets[0]->mOrder = frameOrder();
    entry->mpWidgets[0]->setPos(head);
    entry->mpWidgets[0]->draw(1, 1, 0);
    cSprite* icon = (cSprite*)entry->mpIcon;
    if (icon) {
        sU8Color colour;
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        colour.a = entry->mIconAlpha;
        sVec2 pos;
        pos.x = head.x;
        pos.y = head.y;
        if (!entry->mSide) {
            icon->mFlags |= 0x2000;
            pos.x -= 2.0f;
            pos.y -= 10.0f;
        } else {
            pos.x += 2.0f;
            pos.y -= 10.0f;
        }
        ((cSprite*)entry->mpIcon)->setColour(colour);
        ((cSprite*)entry->mpIcon)->setScale(entry->mIconScale);
        setAngle(((cSprite*)entry->mpIcon), entry->mIconAngle);
        ((cSprite*)entry->mpIcon)->mOrder = gDrawLayerCount - 5;
        ((cSprite*)entry->mpIcon)->setPos(pos);
        ((cSprite*)entry->mpIcon)->draw(1, 1, 0);
        ((cSprite*)entry->mpIcon)->mFlags &= ~0x2000;
    }
    entry->mpWidgets[0]->mFlags &= ~0x2000;
    entry->mpWidgets[2]->mFlags &= ~0x2000;
    return stretched;
}

void hudMessageBoxDrawFrameAndTextId(cHUDMessageBox* self, void* record) {
#if BUILD_VERSION == BW2_EU
    hudSideEntryDrawFrame(&self->mLayoutFlag, record, self->mbSubtitlesOff, self->mLineCount, 0);   // EU: as tall as the text
#else
    hudSideEntryDrawFrame(&self->mLayoutFlag, record, self->mbSubtitlesOff, 3, 0);
#endif
    if (cCheatCodeReader::sInstance && cCheatCodeReader::sShowStringIds) {
        sVec2 pos = {50.0f, 100.0f};
        char text[0x28];
        u32 id = self->mCurrent.mTextId;
        if (id < gMissionData->getTextCount()) {
            sprintf(text, "String ID - Global Index %d", id);
        } else {
            sprintf(text, "String ID - Index %d", self->mCurrent.mTextId - gMissionData->getTextCount());
        }
        textDrawNarrow((sFont*)gFontTable.mpFonts[4], text, &pos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
    }
}

// the score banner of a network game (mCurrent.mKind: 1 / 2 won / lost a point, 3 / 4 the same as a final
// blow, blinking for its first 1.6 s): its text (0x76 to 0x79) in the side's colour behind the box draws, and the
// badge (widget 0xB0 / 0xB1, 0xB2 while blinking) left of the text; faded with mTextFade
void hudPanelDrawScoreBanner(cHUDMessageBox* self) {
    sVec2 at;
    sU8Color accent;
    sU8Color colour;
    accent.r = gProbeColour[0];
    accent.g = gProbeColour[1];
    accent.b = gProbeColour[2];
    accent.a = gProbeColour[3];
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    f32 time = hudMessageBoxGetTime(self, 1) - self->mBannerStartTime;
    u32 textId;
    cSprite* badge;
    switch (self->mCurrent.mKind) {
    case 1:
        accent.r = 255;
        accent.g = 208;
        accent.b = 10;
        textId = 0x76;
        badge = self->hud()->getWidget(0xB0);
        break;
    case 2:
        accent.r = 223;
        accent.g = 226;
        accent.b = 224;
        textId = 0x77;
        badge = self->hud()->getWidget(0xB1);
        break;
    case 3:
        accent.r = 255;
        accent.g = 208;
        accent.b = 10;
        textId = 0x78;
        if (time < 1.6f && (f32)fmod(time, 0.4f) < 0.2f) {
            badge = self->hud()->getWidget(0xB0);
        } else {
            badge = self->hud()->getWidget(0xB2);
        }
        break;
    case 4:
        accent.r = 223;
        accent.g = 226;
        accent.b = 224;
        textId = 0x79;
        if (time < 1.6f && (f32)fmod(time, 0.4f) < 0.2f) {
            badge = self->hud()->getWidget(0xB1);
        } else {
            badge = self->hud()->getWidget(0xB2);
        }
        break;
    }
    const wchar_t* text = gMissionData->getTextAux(textId)->mpText;
    u32 width = textMeasureWidth(gFontTable.mpFonts[3], text);
    sVec2 badgeScale;
    f32 boxWidth = 30.0f + (f32)width;
    sVec2 pos = {0.0f, 128.0f};
    f32 half = 0.5f * boxWidth;
    pos.x = 75.0f + half;
    if (gWideScreen) {
        pos.x -= 100.0f;
    }
#if BUILD_VERSION >= BW2_EU
    // EU: lowered for a message of more than three lines
    sFont* font = (sFont*)self->mpFont;
    s16 height = (s16)(font->mHeight * font->mScale);
    f32 lineHeight = height;
    int lines = self->mLineCount > 3 ? self->mLineCount : 3;
    f32 extra = lines;
    extra -= 3.0f;
    extra *= 0.5f;
    pos.y += extra * lineHeight;
    extra -= 1.0f;
#if BUILD_VERSION >= BW2_JP
    // JP: by the line gap, and 5 px more
    extra = maxByDifference(extra, 0.0f);
    pos.y += extra * gBitmapFontLineGapExtra;
    pos.y += 5.0f;
#else
    pos.y += 5.0f * maxByDifference(extra, 0.0f);
#endif
#endif
    accent.a = (u8)(255.0f * self->mTextFade);
    colour.a = (u8)(255.0f * self->mTextFade);
    hudPanelDrawBannerBox(self, &pos, &colour, &accent, boxWidth);
    badgeScale.y = 0.7f;
    badgeScale.x = 0.7f;
    badge->setScale(badgeScale);
    at.x = 8.0f + (pos.x - half);
    at.y = pos.y - 2.0f;
    badge->setColour(wordColour(colour));
    badge->setPos(at);
    badge->draw(1, 1, 0);
    sVec2 size = badge->mSize;
    at.x = 0.5f * size.x + at.x;
#if BUILD_VERSION >= BW2_JP
    at.y = pos.y - 14.0f;   // JP: 1 px higher
#else
    at.y = pos.y - 13.0f;
#endif
    textDrawWide(gFontTable.mpFonts[3], text, &at, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
}

// the score banner's box at pos, width wide: the two ends (widgets 0x112 / 0x114 in colour, 0x115 / 0x117 over
// them in accent) and the middle (0x113 / 0x116) stretched to the width
void hudPanelDrawBannerBox(cHUDMessageBox* self, const sVec2* pos, const sU8Color* colour, const sU8Color* accent, f32 width) {
    f32 half = 0.5f * width;
    sVec2 at;
    sVec2 scale;
#if BUILD_VERSION >= BW2_JP
    // JP: the box's colour pieces 5 % taller and 2 px lower than the accent ones
    scale.x = 1.0f;
    scale.y = 1.05f;
#endif
    cSprite* sprite = self->hud()->getWidget(0x112);
    sVec2 leftSize = sprite->mSize;
    sprite->setColour(wordColour(*colour));
    at.x = (pos->x - half) - 0.5f * leftSize.x;
#if BUILD_VERSION >= BW2_JP
    at.y = 2.0f + pos->y;
    sprite->setPos(at);
    sprite->setScale(scale);
#else
    at.y = pos->y;
    sprite->setPos(at);
#endif
    sprite->draw(1, 1, 0);
    sprite = self->hud()->getWidget(0x115);
    sprite->setColour(wordColour(*accent));
#if BUILD_VERSION >= BW2_JP
    at.y = pos->y;
#endif
    sprite->setPos(at);
    sprite->draw(1, 1, 0);
    sprite = self->hud()->getWidget(0x114);
    sVec2 rightSize = sprite->mSize;
    sprite->setColour(wordColour(*colour));
    at.x = 0.5f * rightSize.x + (pos->x + half);
#if BUILD_VERSION >= BW2_JP
    at.y = 2.0f + pos->y;
    sprite->setPos(at);
    sprite->setScale(scale);
#else
    at.y = pos->y;
    sprite->setPos(at);
#endif
    sprite->draw(1, 1, 0);
    sprite = self->hud()->getWidget(0x117);
    sprite->setColour(wordColour(*accent));
#if BUILD_VERSION >= BW2_JP
    at.y = pos->y;
#endif
    sprite->setPos(at);
    sprite->draw(1, 1, 0);
    sprite = self->hud()->getWidget(0x113);
#if BUILD_VERSION >= BW2_JP
    at.x = pos->x;
    at.y = 2.0f + pos->y;
#else
    at = *pos;
#endif
    sVec2 middleSize = sprite->mSize;
    scale.x = width / middleSize.x;
#if BUILD_VERSION >= BW2_JP
    scale.y = 1.05f;
#else
    scale.y = 1.0f;
#endif
    sprite->setScale(scale);
    sprite->setColour(wordColour(*colour));
    sprite->setPos(at);
    sprite->draw(1, 1, 0);
    sprite = self->hud()->getWidget(0x116);
#if BUILD_VERSION >= BW2_JP
    at.y = pos->y;
    scale.y = 1.0f;
#endif
    sprite->setScale(scale);
    sprite->setColour(wordColour(*accent));
    sprite->setPos(at);
    sprite->draw(1, 1, 0);
}

// relation 0 to 1; the HUD answers with feedback 0x26 or 0xE
void hudPanelPostScoreEvent(void* panel, int relation, int kind) {
    cHUDMessageBox* self = (cHUDMessageBox*)panel;
    int feedback[5] = {0x26, 0xE, 0xE, 0xE, 0xE};
    if (self->mScoreEventPhase[relation] == 0 || self->mScoreEventPhase[relation] == 3) {
        self->mScoreEventPhase[relation] = 1;
    }
    if (self->mScoreEventKind[relation] == 1 && kind == 2 || self->mScoreEventKind[relation] == 2 && kind == 1) {
        kind = 3;
    }
    hudPlaySoundAtCamera(self->hud(), feedback[kind], 0, 0);
    self->mScoreEventKind[relation] = kind;
    self->mScoreEventTime[relation] = gGameTime;
}

void hudPanelClearScoreEvents(void* panel) {
    cHUDMessageBox* self = (cHUDMessageBox*)panel;
    self->mScoreEventKind[1] = 0;
    self->mScoreEventKind[0] = 0;
    self->mScoreEventPhase[1] = 0;
    self->mScoreEventPhase[0] = 0;
    self->mScoreEventTime[1] = 0.0f;
    self->mScoreEventTime[0] = 0.0f;
}

// a side's score event over its name plate: fading in for 0.5 s (mScoreEventPhase 1), shown for 5 s
// (2), fading out for 0.5 s (3); the text 0x7B / 0x7C (scored / was scored on, 0x7D for kind 4, kind 3 both, pulsing)
// the box draws in the side's army colour
void hudPanelDrawScoreEvent(cHUDMessageBox* self, u32 side) {
    sU8Color accent;
    sU8Color colour;
    sU8Color textColour;
    accent.r = gProbeColour[0];
    accent.g = gProbeColour[1];
    accent.b = gProbeColour[2];
    accent.a = gProbeColour[3];
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    textColour.r = gProbeColour[0];
    textColour.g = gProbeColour[1];
    textColour.b = gProbeColour[2];
    textColour.a = gProbeColour[3];
    f32 fade = 1.0f;
    f32 since = gGameTime - self->mScoreEventTime[side];
    switch (self->mScoreEventPhase[side]) {
    case 0:
        return;
    case 1:
        if (since < 0.5f) {
            fade = since / 0.5f;
        } else {
            self->mScoreEventTime[side] = gGameTime;
            self->mScoreEventPhase[side] = 2;
        }
        break;
    case 2:
        if (since > 5.0f) {
            self->mScoreEventTime[side] = gGameTime;
            self->mScoreEventPhase[side] = 3;
        }
        break;
    case 3:
        if (since < 0.5f) {
            fade = 1.0f - since / 0.5f;
        } else {
            self->mScoreEventTime[side] = gGameTime;
            self->mScoreEventPhase[side] = 0;
            self->mScoreEventKind[side] = 0;
            return;
        }
        break;
    }
    if (side == 0) {
        sGUIColour army;
        army.packed = armyGetColour(self->mLine1.mArmy);
        accent = army.rgba;
    } else {
        sGUIColour army;
        army.packed = armyGetColour(self->mLine2.mArmy);
        accent = army.rgba;
    }
    u32 textId;
    switch (self->mScoreEventKind[side]) {
    case 0:
        return;
    case 1:
        textId = 0x7B;
        break;
    case 2:
        textId = 0x7C;
        break;
    case 3: {
        f32 now = gGameTime;
        f32 pulse = sin(3.0f * now);
        if (pulse < 0.0f) {
            pulse = -pulse;
            textId = 0x7B;
        } else {
            textId = 0x7C;
        }
        textColour.a = (u8)(255.0f * pulse);
        break;
    }
    case 4:
        textId = 0x7D;
        break;
    }
    const wchar_t* text = gMissionData->getTextAux(textId)->mpText;
    f32 width = (f32)textMeasureWidth(gFontTable.mpFonts[3], text);
    sVec2 at;
    sVec2 pos;
    pos.x = side == 1 ? 365.0f : 125.0f;
    pos.y = 138.0f;
    accent.a = (u8)(accent.a * fade);
    colour.a = (u8)(colour.a * fade);
    textColour.a = (u8)(textColour.a * fade);
    if (gWideScreen) {
        pos.x -= 100.0f;
    }
    hudPanelDrawBannerBox(self, &pos, &colour, &accent, kScoreEventBannerWidth);
    at.x = 3.0f + (pos.x - 0.5f * width);
    at.y = pos.y - 13.0f;
    textDrawWide(gFontTable.mpFonts[3], text, &at, &textColour, 0, (u16)(gDrawLayerCount - 5), 0);
}

f32 hudMessagesRowOffset(f32 row) {
    return 95.0f * row;
}

const f32 kScoreEventBannerWidth = 190.0f;        // their box's width

// the box grows (3 a second) and its edge shrinks (0.9) over the scale span
void hudMessageBoxAdvanceScale(cHUDMessageBox* self) {
    f32 time = self->mTime;
    if (self->mState == 7) {
        time = sTimes4.mLength - time;
    }
    f32 range = sTimes4.mEnd - sTimes4.mStart;
    f32 t = clampInPlace((time - sTimes4.mStart) / range, 0.0f, 1.0f);
    f32 dt = gFrameTime;
    f32 step = (1.0f / range) * dt;
    self->mCloseScaleX += 3.0f * step;
    self->mCloseAlpha -= 0.9f * step;
    self->mCloseScaleY += 3.0f * step;
    f32 fraction = clampByOd(t, 0.0f, 1.0f);
    self->mTextFade = fraction;
    if (fraction >= 1.0f) {
        self->mTextFade = 0.0f;
        self->mCloseScaleX = 4.0f;
        self->mCloseAlpha = 0.1f;
        self->mCloseScaleY = 4.0f;
    }
}

void hudMessageBoxStepTextFade(cHUDMessageBox* self) {
    f32 time, step, range, dt;
    dt = gFrameTime;
    range = sTimes4.mEnd - sTimes4.mStart;
    f32 rate = 1.0f / range;
    step = rate * dt;
    time = self->mTime;
    if (self->mState == 7) {
        time = sTimes4.mLength - time;
    }
    f32 span = sTimes4.mEnd - sTimes4.mStart;
    f32 t = clampByOd((time - sTimes4.mStart) / span, 0.0f, 1.0f);
    self->mCloseScaleX = self->mCloseScaleX - 3.0f * step;
    self->mCloseAlpha = step * 0.9f + self->mCloseAlpha;
    self->mCloseScaleY = self->mCloseScaleY - 3.0f * step;
    f32 fraction = clampByOd(t, 0.0f, 1.0f);
    self->mTextFade = fraction;
    if (fraction >= 1.0f) {
        self->mTextFade = 1.0f;
        self->mCloseScaleX = 1.0f;
        self->mCloseAlpha = 1.0f;
        self->mCloseScaleY = 1.0f;
    }
}

void hudMessageBoxUpdateFade(cHUDMessageBox* self) {
    f32 time = self->mTime;
    if (self->mState == 7) {
        time = sTimes3.mLength - time;
    }
    f32 span = sTimes3.mEnd - sTimes3.mStart;
    f32 t = unitClamp((time - sTimes3.mStart) / span);
    u8 alpha = (u8)(255.0f * t);
    self->mLine0.mIconScale = t;
    self->mLine0.mIconAngle = 0.0f;
    self->mLine0.mIconAlpha = alpha > 0 ? alpha : 0;      // max(alpha, 0)
    if (self->mbNextSameStyle) {
        self->mLine0.mIconScale = 1.0f;
        self->mLine0.mIconAlpha = 255;
    }
}

void hudMessageBoxResetSideEntry(cHUDMessageBox* self) {
    self->mLine0.mbLaidOut = 0;
}

// the side an int all the way (armyIsHostile's result passed unmasked)
// lays out the message's side entry (mLine0): hostile to the own unit or not, the width (420 with the HUD's
// mbComponentsVisible, else 455, kept once set), centred at x 37.5 + half the width (100 further left on a wide screen), y 75, the
// emitter as its icon, faded in and out over sTimes1 with the box unless mbNextSameStyle
void hudMessageBoxLayoutSideEntry(cHUDMessageBox* self) {
    int hostile = 0;
    if (self->hud() && self->hud()->mpOwnUnit) {
        hostile = armyIsHostile(self->mCurrent.mStyle, ((cUnit*)self->hud()->mpOwnUnit)->mOwnerArmy);
    }
    u8 wide = self->hud()->mbComponentsVisible;
    if (wide || self->mLine0.mFrameWidth < 0.0f) {
        if (wide) {
            self->mLine0.mFrameWidth = 420.0f;
#if BUILD_VERSION >= BW2_JP
            if (self->mLine0.mSide) {
                self->mLine0.mFrameWidth = 415.0f;   // JP: 5 px narrower on the right
            }
#endif
        } else {
            self->mLine0.mFrameWidth = 455.0f;
        }
    }
    sVec2 pos = {0.0f, 75.0f};
    pos.x = 0.5f * self->mLine0.mFrameWidth + 37.5f;
    if (gWideScreen) {
        pos.x -= 100.0f;
    }
    self->mLine0.mpIcon = self->mCurrent.mpEmitter;
    int army = self->mCurrent.mStyle;
    f32 time = self->mTime;
    if (self->mState == 7) {
        time = sTimes1.mLength - time;
    }
    f32 span = sTimes1.mEnd - sTimes1.mStart;
    f32 fade = clampByOd((time - sTimes1.mStart) / span, 0.0f, 1.0f);
    u8 alpha;
    if (self->mbNextSameStyle) {
        alpha = gProbeColour[3];
    } else {
        alpha = (u8)(gProbeColour[3] * fade);
    }
    hudSetUpSideEntry(&self->mLayoutFlag, &self->mLine0, hostile, army, &pos, alpha, fade);
}

void hudSetUpSideEntry(u8* flag, sHUDSideFrame* entry, int side, int army, const sVec2* pos, u8 alpha, f32) {
    entry->mArmy = army;
    entry->mSide = side;
    entry->mPos.x = pos->x;
    entry->mPos.y = pos->y;
    if (entry->mSide == 0) {
        entry->mPos.x += 12.5;
    } else {
        entry->mPos.x -= 12.5;
    }
    hudSideEntryPlacePieces(flag, entry);
    union {
        u32 word;
        sU8Color colour;
    } tint;
    tint.word = armyGetColour(army);
    entry->mColour.r = tint.colour.r;
    entry->mColour.g = tint.colour.g;
    entry->mColour.b = tint.colour.b;
    entry->mColour.a = alpha;
}

// in a network game (level type 3) the two players' name plates (mLine1 / mLine2): 175 wide at x 135 / 355,
// y 75, moved down by 320 (and right) for the end of the game (mbScoreBoxesRepositioned; mbRepositionScoreBoxes starts it), in the two players' army
// colours, faded in over sTimes6 (out when neither shown nor ended)
void hudPanelLayoutNamePlates(cHUDMessageBox* self) {
    if (gLevelSettings->mLevelType != 3) {
        return;
    }
    self->mLine1.mFrameWidth = 175.0f;
    self->mLine2.mFrameWidth = 175.0f;
    self->mLine1.mPos.x = 135.0f;
    self->mLine1.mPos.y = 75.0f;
#if BUILD_VERSION >= BW2_JP
    self->mLine2.mPos.x = 350.0f;   // JP: 5 px further left
#else
    self->mLine2.mPos.x = kSecondNamePlateX.x;
#endif
    self->mLine2.mPos.y = 75.0f;
    if (self->mbScoreBoxesRepositioned || self->mbRepositionScoreBoxes) {
        if (!self->mbScoreBoxesRepositioned) {
            self->mbScoreBoxesRepositioned = 1;
            self->mPanelFadeTime = 0.0f;
        }
        f32 dx = 75.0f;
        if (gWideScreen) {
            dx += 100.0f;
        }
        self->mLine1.mPos.x += dx;
        self->mLine1.mPos.y += 320.0f;
        self->mLine2.mPos.x += dx;
        self->mLine2.mPos.y += 320.0f;
    }
    if (gWideScreen) {
        self->mLine1.mPos.x -= 100.0f;
        self->mLine2.mPos.x -= 100.0f;
    }
    hudSideEntryPlacePieces(&self->mLayoutFlag, &self->mLine1);
    hudSideEntryPlacePieces(&self->mLayoutFlag, &self->mLine2);
    self->mLine1.mColour.r = gProbeColour[0];
    self->mLine1.mColour.g = gProbeColour[1];
    self->mLine1.mColour.b = gProbeColour[2];
    self->mLine1.mColour.a = gProbeColour[3];
    self->mLine2.mColour.r = gProbeColour[0];
    self->mLine2.mColour.g = gProbeColour[1];
    self->mLine2.mColour.b = gProbeColour[2];
    self->mLine2.mColour.a = gProbeColour[3];
    self->mLine1.mArmy = self->hud()->mpController->mArmy;
    s32 army1 = gLevelSettings->mPlayerArmy1;
    if (self->mLine1.mArmy == army1) {
        self->mLine2.mArmy = gLevelSettings->mPlayerArmy2;
    } else {
        self->mLine2.mArmy = army1;
    }
    sGUIColour army;
    army.packed = armyGetColour(self->mLine1.mArmy);
    self->mLine1.mColour = army.rgba;
    army.packed = armyGetColour(self->mLine2.mArmy);
    self->mLine2.mColour = army.rgba;
    bool out = !self->mbBoxClosed && !self->mbScoreBoxesRepositioned;
    f32 time = self->mPanelFadeTime;
    if (out) {
        time = sTimes6.mLength - time;
    }
    f32 span = sTimes6.mEnd - sTimes6.mStart;
    f32 t = clampByOd((time - sTimes6.mStart) / span, 0.0f, 1.0f);
    u8 alpha = (u8)(255.0f * t);
    self->mLine2.mColour.a = alpha;
    self->mLine1.mColour.a = alpha;
}

#if BUILD_VERSION < BW2_JP
const sVec2 kSecondNamePlateX = {355.0f, 0.0f};
#endif

// places entry's pieces around its centre mPos for its width mFrameWidth: the head (mHeadPos) at the end of its side,
// the second piece (mSidePos) beyond the other end, the text after the head, the back stretched to the width; mWidth the
// width the text may take
void hudSideEntryPlacePieces(u8* flag, sHUDSideFrame* entry) {
    f32 left;
#if BUILD_VERSION >= BW2_JP
    f32 x;       // JP: one x for both sides and the left inset
    f32 inset;
#endif
    f32 width = entry->mFrameWidth;
    f32 half = 0.5f;
    f32 halfWidth = half * width;
    if (!entry->mSide) {
#if BUILD_VERSION >= BW2_JP
        inset = 1.035f;   // JP: the text starts further out
        x = entry->mPos.x;
#else
        f32 x = entry->mPos.x;
#endif
        const f32& y = entry->mPos.y;
        left = x - halfWidth;
        entry->mHeadPos.y = y;
        entry->mHeadPos.x = left;
        sVec2 sideSize = entry->mpWidgets[2]->mSize;
        entry->mSidePos.y = y;
        entry->mSidePos.x = half * sideSize.x + (x + halfWidth);
        sVec2 headSize = entry->mpWidgets[0]->mSize;
#if BUILD_VERSION >= BW2_JP
        entry->mTextX = half * headSize.x + (x - halfWidth * inset);
#else
        entry->mTextX = half * headSize.x + left;
#endif
        entry->mTextY = -3.0f + y;
        sVec2 backSize = entry->mpWidgets[4]->mSize;
        entry->mScale1C.x = entry->mFrameWidth / backSize.x;
        entry->mScale1C.y = 1.0f;
    } else {
#if BUILD_VERSION >= BW2_JP
        x = entry->mPos.x;
        f32 left;
        f32 y = entry->mPos.y;
        entry->mHeadPos.y = y;
        left = entry->mPos.x - halfWidth;
#else
        f32 x = entry->mPos.x;
        f32 y = entry->mPos.y;
        entry->mHeadPos.y = y;
        f32 left = entry->mPos.x - halfWidth;
#endif
        entry->mHeadPos.x = entry->mPos.x + halfWidth;
        sVec2 sideSize = entry->mpWidgets[2]->mSize;
        entry->mSidePos.y = y;
#if BUILD_VERSION >= BW2_JP
        entry->mSidePos.x = left - half * sideSize.x;
        f32 inset = 1.02f;
        entry->mTextX = x - halfWidth * inset;
#else
        entry->mTextX = left;
        entry->mSidePos.x = left - half * sideSize.x;
#endif
        entry->mTextY = -3.0f + y;
        sVec2 backSize = entry->mpWidgets[4]->mSize;
        entry->mScale1C.x = entry->mFrameWidth / backSize.x;
        entry->mScale1C.y = 1.0f;
    }
    sVec2 headSize = entry->mpWidgets[0]->mSize;
    entry->mWidth = (int)(entry->mFrameWidth - 0.5f * headSize.x);
}

// x clamped in place, the upper bound first
static inline f32 clampInPlaceHiLo(f32 x, f32 hi, f32 lo) {
    f32 d = 0.0f;
    d = hi - x;
    if (d < 0.0f) {
        x = hi;
    }
    d = x - lo;
    if (d < 0.0f) {
        x = lo;
    }
    return x;
}

void hudMessageBoxAdvanceTimers(cHUDMessageBox* self) {
    f32 dt = gFrameTime;
    self->mTime += dt;
    f32 frame = gFrameTime;
    self->mPanelFadeTime += frame;
    self->mTime = clampInPlaceHiLo(self->mTime, sTimes5.mEnd, sTimes5.mStart);
    self->mPanelFadeTime = clampInPlaceHiLo(self->mPanelFadeTime, sTimes6.mEnd, sTimes6.mStart);
    f32 length = sTimes5.mEnd - sTimes5.mStart;
    if (self->mTime >= length) {
        self->mbTimeElapsed = 1;
    }
}

void hudMessageBoxRestartTiming(cHUDMessageBox* self) {
    self->mbTimeElapsed = 0;
    self->mTime = 0.0f;
    if (self->mState == 5 && self->mTime == 0.0f) {
        cHUDSoundBlock* block = self->hud()->mSoundBlock;
        if (block && !self->mbSubtitlesOff) {
            cViewer* view = gNumLocalViews ? gLocalViews[0] : 0;
            soundBlockPlay(block, 9, &view->mAttach.mPosition);
        }
    }
}

f32 hudMessageBoxGetTime(cHUDMessageBox*, int later) {
    if (later) {
        return gNoPauseTime;
    }
    return gGameTime;
}
