// The 0x60-byte header of a DSP-ADPCM sample, the first part of a cSample (the cSample constructor
// initialises it first). The layout is Nintendo's DSPADPCM header; the single halfwords are unsigned.
#ifndef GAME_SDSPHEADER_H
#define GAME_SDSPHEADER_H

#include "game/gtypes.h"

struct sDspHeader {
  u32 mSampleCount;
  u32 mNibbleCount;
  u32 mSampleRate;             // 44100 until the file says otherwise
  u16 mLoopFlag;
  u16 mFormat;
  u32 mLoopStart;
  u32 mLoopEnd;
  u32 mCurrentAddress;
  s16 mCoef[16];
  u16 mGain;
  u16 mPredScale;
  u16 mHist1;
  u16 mHist2;                  // left alone
  u16 mLoopPredScale;
  u16 mLoopHist1;
  u16 mLoopHist2;
  s16 mPad[11];
};

#endif
