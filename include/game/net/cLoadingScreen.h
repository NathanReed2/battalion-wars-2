// The load screen: a progress bar, or three lines of hint text
// typed out over time, drawn on its own thread. It is the progress sink of cLoadProgressScope.
#ifndef GAME_CLOADINGSCREEN_H
#define GAME_CLOADINGSCREEN_H

#include "game/gtypes.h"
#include "game/net/cScreenImage.h"
#include "game/net/cLoadProgressScope.h"
#include "game/net/os_time.h"
#include "game/net/cBackgroundThread.h"
#include "game/net/sFont.h"
#include "game/net/cDiscErrorScreen.h"

class cLoadingScreen : public cProgressSink, public cBackgroundThread {
public:
    cLoadingScreen(const f32* topLeft, const f32* bottomRight, const u8* colour);
    virtual void draw();
    virtual void addTotal(int count);
    virtual void reset();
    virtual void step() {
        mProgress++;
        if (mProgress > mTotal) {
            mProgress = mTotal;
        }
    }
    virtual void finish();
    // ~cLoadingScreen is implicit (virtual through cBackgroundThread)

    static void operator delete(void*) {}   // never deleted (built on the stack)

    void init(u32 id);
    void setStrings(int firstId);           // the three strings firstId, firstId + 1, firstId + 2
    void begin();
    void end();                             // counterpart of begin
    void drawText(u8 alpha);                // the lines typed out so far
    void drawBar(u8 alpha);
    bool promptsVisible() const {           // hint lines done typing, or the bar screen
        return !mTextMode || mTextDone;
    }

  f32 mLineStep;               // text and decoration move down by this per line
  sVec2 mTextPos;              // top left of the first line
  sVec2 mTextSize;             // bottom right = top left + size
  u32 mFont;                   // index into gFontTable
  u8 mTextMode;                // 1: type out the lines, 0: progress bar
  u8 mWasPaused;
  u8 mTextDone;
  int mFrame;
  int mTotalLength;            // characters in the three lines
  const wchar_t* mpLines[3];
  cScreenImage mLineMark;      // marker drawn before each typed line
  u32 mLineLengths[3];
  OSTime mStartTime;           // text timer origin, moved forward by the paused time
  OSTime mPauseTime;
  u8 pad_78[4];
  f32 mDuration;               // milliseconds to type the text (plus the line gaps)
  u8 mFilled;                  // the bar shows full
  sVec2 mTopLeft;              // bar rectangle
  sVec2 mBottomRight;
  u8 mFlatBar;                 // 1: plain rectangle, 0: slanted bar
  u16 mDepth;
  u8 mBarColour[4];
  int mTotal;                  // progress steps expected
    int mProgress;               // steps done
    u32 mHintFont;
    u32 mTitleFont;
    sVec2 mHintA;
    sVec2 mHintB;
    sVec2 mHintAlign;
    sVec2 mTitleA;
    sVec2 mTitleB;
    u8 mHintColour[4];
    u8 mTitleColour[4];
    cScreenImage mBackground;
  cScreenImage mLogo;
  cScreenImage mPromptA;
  cScreenImage mPromptB;
  u32 mHintId;                // string table entries shown while the bar is up
  u32 mTitleId;
  f32 mFade;                  // > 0: fading in, drives the alpha
  u8 mClearScreen;
  u8 mPromptAReady;
  u8 mPromptBReady;
  f32 mPhase;                 // pulse phase of the prompts
  f32 mFadeOut;
};

#endif
