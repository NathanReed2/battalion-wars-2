// A HUD component, made by the HUD's
// constructor and kept as its "panel": up to 20 queued messages, a text box
// that slides in and out, and the per-side score events.
#ifndef GAME_CHUDMESSAGEBOX_H
#define GAME_CHUDMESSAGEBOX_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/net/cHUDComponent.h"
#include "game/cHUDSelectorMessageBox.h"
#include "game/cObjectId.h"
#include "game/cHUD.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/sGUIState.h"
#include "game/sTextLine.h"

class cSprite;
class cHUDVariables;
struct sTextEntry;
struct sFont;
class cViewer;

extern s32 gNoObject[2];

// One queued message of cHUDMessageBox.
struct cHUDMessage {
    cHUDMessage() {
        mObjectId.mValue = gNoObject[0];
        mpEmitter = 0;
        mText2Id = 0;
        mTextId = 0;
        mObjectId.mValue = gNoObject[0];
        mbTimed = 0;
        mStyle = 0;
        mDuration = 0.0f;
        mPictureId = -1;
        mKind = 0;
        mbInterrupts = 0;
    }
    ~cHUDMessage();
  u16 mText2Id;
  u16 mTextId;                         // hudMenuForwardMessagePage's text argument
  cObjectId mObjectId;                 // gNoObject
  u8 mbTimed;
  u8 mStyle;                           // hudMenuForwardMessagePage's style argument
  f32 mDuration;                       // below 0: none; 0: until the voice-over ends; else tenths of a second
  s32 mPictureId;                          // -1: none; else draws widget 0x89 + it
  cSprite* mpEmitter;                  // hudMenuForwardMessagePage's emitter argument
  u8 mClock;                           // hudMessageBoxGetTime's argument (which clock)
  u8 mbInterrupts;                           // hudMenuForwardMessagePage's last argument
  s32 mKind;                          // 1 to 4 pick the event sound
};

// a rectangle in screen pixels
struct sBoxS16 {
    void set(s16 x0, s16 y0, s16 x1, s16 y1) {
        mX0 = x0;
        mY0 = y0;
        mX1 = x1;
        mY1 = y1;
    }
    s16 mX0;
    s16 mY0;
    s16 mX1;
    s16 mY1;
};

// A side entry (the panel keeps three; one is also built on the stack)
struct sHUDSideFrame {
    sHUDSideFrame(cSprite** widgets) : mArmy(5), mpIcon(0), mpWidgets(widgets) {}
  u32 mWidth;                      // the width of the text
  sVec2 mHeadPos;                    // hudMessageDrawCommanderHeads draws the CO's head here
  sVec2 mSidePos;                    // hudSideEntryDrawFrame: the frame's second piece
  f32 mTextX;                      // hudDrawTextLinesCentred: the text's x (plus its static sTextOffsetX)
  f32 mTextY;                      // hudDrawTextLinesCentred: the y the lines are centred on (scaled to the view)
  sVec2 mScale1C;                  // hudSideEntryDrawFrame: the frame's scale (y stretched with the line count)
  sVec2 mPos;
  f32 mFrameWidth;
  u8 mSide;
  u8 pad_31[3];
  sU8Color mColour;
  f32 mIconAngle;
  f32 mIconScale;
  u32 mIconAlpha;
  u32 mbLaidOut;
  s32 mArmy;
  void* mpIcon;
  cSprite** mpWidgets;
};

class cHUDMessageBox : public cHUDComponent {
public:
    cHUDMessageBox(cHUD* hud, cHUDVariables* variables);
    virtual ~cHUDMessageBox();
    virtual void render();
    virtual void update();

    cHUD* hud() const { return (cHUD*)mpHUD; }    // the base holds the HUD

  u8 mLayoutFlag;
  sBoxS16 mPictureBox;                      // (400, 120, 320, 80); moves its first corner
  u8 mCloseMargin;
  u8 mOpenMargin;
  u8 pad_3A[2];
  sU8Color mFrameColour;
  sU8Color mShadowColour;
  sU8Color mTextColour;
  sBoxS16 mRestBox;                    // the box when the message is up: (550, 400, 82, 400) from the constructor
  sBoxS16 mBox;                        // the box now; hudMessageBoxCloseEdges moves its x edges towards each other by mStep a frame, hudMessageBoxSlideToRestBox back out to mRestBox
  sBoxS16 mClipBox;
  wchar_t mText[0x100];                // the message text; lays it out
  sTextLine* mpLine;                  // gMessageBoxLines[mLineIndex]
  s16 mTextLeftX;
  u8 pad_266[2];
  s32 mFrameLines;
  void* mpFont;                       // gFontTable.mpFonts[3]
  f32 mTime;                          // seconds
  u8 mStep;
  u8 mOpenStep;
  u8 mLineSpacing;
  u8 mbDelayNext;
  cHUDMessage mCurrent;              // the message shown
  u8 mEntryCount;
  u8 pad_299[3];
  cHUDMessage mEntries[20];
  f32 mEndTime;                       // when the message goes: -1 never, 0 after the voice-over
  f32 mVoiceStartTime;
  f32 mTextFade;
  f32 mScrollTime;
  f32 mScrollOffset;
  u8 mbDrawn;
  u8 pad_531[3];
  s32 mLineIndex;
  f32 mNextLineTime;
  f32 mLineSeconds;
  u8 mbMessageActive;
  u8 mbCompletesMission;
  u8 pad_542[2];
  s32 mCooldownFrames;                        // counts down a frame in update
  s32 mState;
  s32 mNextState;                     // the state after state 1's mDelay frames
  u8 mbDelaying;
  u8 pad_551[3];
  s32 mDelay;
  f32 mCloseScaleX;
  f32 mCloseAlpha;
  f32 mCloseScaleY;
  u32 mBannerFlags;
  u8 pad_568[0x578 - 0x568];
  cHUDVariables* mpVariables;
  u32 mFrame;                         // counts the frames / draw
  sGUIBounds mBounds;                 // the same constructor as a GUI widget's area
  bool mbSubtitlesOff;
  u8 mbTimeElapsed;
  u8 mbNextSameStyle;
  u8 pad_59B;
  s32 mFramesSinceStart;
  u8 mbVoiceOverPending;
  u8 mbUntimedPosted;
  u8 mbBoxClosed;
  u8 pad_5A3;
  f32 mPanelFadeTime;
  sHUDSideFrame mLine0;
  sHUDSideFrame mLine1;
  sHUDSideFrame mLine2;
  cSprite* mpWidgets[7];              // HUD widgets 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4
  cSprite* mpWidgetsC7[10];           // HUD widgets 0xC7 to 0xD0
  s32 mScoreEventKind[2];                     // by side: the last score event kind
  s32 mScoreEventPhase[2];
  f32 mScoreEventTime[2];                     // game time of that event
  u8 mbEventSoundPending;                         // sets it; plays the event sound and clears it
  u8 pad_701[3];
  f32 mBannerStartTime;
  u8 mbScoreBoxesRepositioned;
  u8 mbNextInterrupts;                         // set before a script function is called from native code (cCoopMarkers callScript)
  u8 mbRepositionScoreBoxes;                         // repositions the skirmish score boxes
  u8 pad_70B;
  s32 mLineCount;
};

extern s32 gDrawLayerCount;                // number of draw layers
extern f32 gFrameTime;                // time of one frame
extern f32 gGameTime;                // game time (seconds)
extern f32 gNoPauseTime;
extern u8 gMissionComplete;
extern u8 gMissionWon[4];
extern s32 gMessageBoxLaidOutWidth;               // compared signed with the line width
extern f32 gNetworkScoreShownFirst;                // the score hudMessageDrawNetworkScores drew last for the first player
extern f32 gNetworkScoreShownSecond;                // and for the second
extern void* gStreamPlayer;              // the sound manager
extern sTextLine gMessageBoxLines[8];        // the lines of the laid-out text
extern u32 gNumLocalViews;                // number of local views (at most 2)
extern cViewer* gLocalViews[];    // the views of the local players

// The functions of cHUDMessageBox.
extern "C" {
void hudMessageBoxBindWidgets(cHUDMessageBox* self);
void hudMessageBoxStartQueuedMessage(cHUDMessageBox* self);
void hudMessageBoxCheckFinished(cHUDMessageBox* self);
int hudPanelDrawDigit(cHUDMessageBox* self, int digit, sVec2 pos, sU8Color colour, int leading);
void hudDrawTextLinesCentred(u8* flag, sHUDSideFrame* entry, f32 alpha, sFont* font, sU8Color colour, sTextLine* lines);
#if BUILD_VERSION >= BW2_JP
u32 textCountLines(const wchar_t* text);
void hudDrawTextCentred(u8* flag, sHUDSideFrame* entry, f32 alpha, sFont* font, sU8Color colour, const wchar_t* text);
#endif
void hudMessageBoxUpdateShown(cHUDMessageBox* self);
void hudMessageBoxSlideToRestBox(cHUDMessageBox* self);
void hudMessageBoxCloseEdges(cHUDMessageBox* self);
void hudMessageDrawNetworkPanels(cHUDMessageBox* self);
bool hudMessageBoxIsTextQueued(cHUDMessageBox* self, u32 textId);
void hudMessageBoxForgetQueued(cHUDMessageBox* self);
void hudMessageBoxStartVoiceOver(cHUDMessageBox* self, const sTextEntry* text);
void hudMessageBoxLayoutText(cHUDMessageBox* self);
int textGetEscapeCodeLength(const wchar_t* text, u32 length);
void hudMessageBoxDrawFrameAndTextId(cHUDMessageBox* self, void* record);
void hudMessageBoxAdvanceScale(cHUDMessageBox* self);
void hudMessageBoxStepTextFade(cHUDMessageBox* self);
void hudMessageBoxUpdateFade(cHUDMessageBox* self);
void hudMessageBoxResetSideEntry(cHUDMessageBox* self);
void hudSetUpSideEntry(u8* flag, sHUDSideFrame* entry, int side, int army, const sVec2* pos, u8 alpha, f32);        // f32 unused, callers pass 1.0 / the fade fraction
void hudMessageBoxAdvanceTimers(cHUDMessageBox* self);
void hudMessageBoxRestartTiming(cHUDMessageBox* self);
f32 hudMessageBoxGetTime(cHUDMessageBox* self, int later);
void hudMessageBoxPostMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter,
                 u8 clock);
void hudMessageBoxPostTimedMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter,
                 bool clock, int kind);
void hudMessageBoxPostPauseMessage(cHUDMessageBox* self, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, int picture,
                 u8 clock);
void hudMessageBoxShowMessage(cHUDMessageBox* self, cHUDMessage* message);
void hudMessageBoxQueueMessage(cHUDMessageBox* self, cHUDMessage* message);

void hudMessageDrawPictureMessage(cHUDMessageBox* self);
void hudMessageDrawTextMessage(cHUDMessageBox* self);
void hudMessageDrawNamePlates(cHUDMessageBox* self);
void hudMessageDrawNetworkScores(cHUDMessageBox* self);
void hudMessageDrawNamePlateSides(cHUDMessageBox* self);
void hudMessageDrawCommanderHeads(cHUDMessageBox* self);
int textLayoutWrapLines(wchar_t* text, sFont* font, u32 width, void* table);
f32 hudSideEntryDrawFrame(u8* flag, void* record, int noFrame, int lines, int raise);
void hudMessageDrawStyledText(cHUDMessageBox* self);
u32 hudGetMessageStyleColour(u8 style);       // the style's colour word (hudTargetMarker: mTextColours[style]; its definition says sU8Color)
void hudPanelDrawScoreBanner(cHUDMessageBox* self);
void hudPanelDrawBannerBox(cHUDMessageBox* self, const sVec2* pos, const sU8Color* colour, const sU8Color* accent, f32 width);
void hudPanelDrawScoreEvent(cHUDMessageBox* self, u32 side);
void hudMessageBoxLayoutSideEntry(cHUDMessageBox* self);
void hudPanelLayoutNamePlates(cHUDMessageBox* self);
void hudSideEntryPlacePieces(u8* flag, sHUDSideFrame* entry);
}

extern "C" {
void hudPanelClearScoreEvents(void* panel);
void hudPanelPostScoreEvent(void* panel, int relation, int kind);
}

#endif
