// The animated start-up screen: two pictures that swap while it runs (mTimer). cStrapScreen
// derives from it.
#ifndef GAME_CANIMATEDSTARTUPSCREEN_H
#define GAME_CANIMATEDSTARTUPSCREEN_H

#include "game/cStartupScreen.h"

// the three names, the colours and the timings
struct sScreenDescQuad {
  const char* mPackName;
  const char* mFirstName;
  const char* mSecondName;
  sScreenColour mColour[2];
  f32 mFadeTime;
  f32 mHoldTime;
  u8 mDrawOver;
};

class cAnimatedStartupScreen : public cStartupScreen {
public:
    cAnimatedStartupScreen() : mpFirst(0), mpSecond(0), mTimer(0.0f) {}   // inlined

    virtual void load(u32);
    virtual void draw(sU8Color);         // picks the picture, then draws
    virtual void unload();
    virtual void clear();
    virtual void assignQuad(const sScreenDescQuad*);

  sSprite* mpFirst;
  sSprite* mpSecond;
  cFxString8 mFirstName;
  cFxString8 mSecondName;
  f32 mTimer;
};

#endif
