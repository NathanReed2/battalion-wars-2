// A HUD component that fades in and out: it shows the
// mission clock as four digit sprites around a colon, sliding between its hidden and its shown place as it fades.
#ifndef GAME_CHUDTIMER_H
#define GAME_CHUDTIMER_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"

class cHUD;
class cSprite;
class cHUDVariables;

class cHUDTimer : public cHUDComponent {
public:
    cHUDTimer(cHUD*, cHUDVariables*);
    virtual ~cHUDTimer();
    virtual void render();
    virtual void update();

  u8 pad_2F;
  cHUDVariables* mpView;             // the constructor's second argument
  u8 mShown;
  u8 pad_35[3];
  cSprite* mpDigits[10];           // HUD widgets 0xC7 to 0xD0: the sprite of each digit
  int mDigit[4];                   // seconds, tens of seconds, minutes, tens of minutes
  u8 mColon;                       // the colon is drawn (the fraction of the second is below a half)
  u8 mAlpha;                       // the colour's alpha, from the fade
  u8 mDone;                        // set when the fade ran its time
  u8 pad_73;
  f32 mFadeTime;
  sVec2 mShownPos;
  sVec2 mHiddenPos;
  f32 mPulseTime;                      // 0 from the constructor
  f32 mPulseStart;
  u32 mLeast;                      // the least whole seconds the clock showed; 0x7FFFFFFF before
};

extern "C" {
void hudClockAdvanceFade(cHUDTimer* widget);
void hudClockPlaceByFade(cHUDTimer* widget);
void hudClockUpdateDigits(cHUDTimer* widget);
f32 hudClockComputePulse(cHUDTimer* widget);
void hudClockDrawBackdrop(cHUDTimer* widget, f32 pulse);
void hudClockDrawDigits(cHUDTimer* widget, f32 pulse);
void hudClockSetShown(cHUDTimer* widget, u8 shown);
}

#endif
