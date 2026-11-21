// The base of the HUD components
#ifndef GAME_CHUDCOMPONENT_H
#define GAME_CHUDCOMPONENT_H

#include "game/gtypes.h"
#include "game/cPoolItem.h"
#include "game/net/sVec2.h"

class cHUD;

// The pool the HUD components are allocated.
class cHUDComponentPool {
public:
    virtual void* alloc(u32 size);
    virtual void free(void* block);
};

class cHUDComponent : public cPoolItem {
public:
    cHUDComponent();
    virtual ~cHUDComponent() {}
    virtual void releaseTargets();                            // empty
    virtual void render() = 0;
    virtual const sVec2* getTargetPosition();                    // returns &mPosA
    virtual const sVec2* getShownPosition();                    // returns &mPosB; reads two floats through it
    virtual f32 getAlphaScale();                             // returns mAlphaScale
    virtual void setAlphaScale(f32);                         // stores mAlphaScale
    virtual void startFade(int, f32, u8);                // (mode, time, reset): starts a fade (the mode decides how mTimeLeft follows mDuration)
    virtual void update() = 0;                      // update() calls it

    void advanceTime();                             // mTimeLeft counts down one frame
    void step();                                    // advanceTime, the fade of mMode, then update()
    void fadeIn();                                  // setAlphaScale(1 - time / duration), rising 0..1 (mAlphaScale scales the alpha)
    void fadeOut();                                 // setAlphaScale(time / duration), falling 1..0
    void pulse();                                   // setAlphaScale of a sine (mbPulseSine) or cosine of the phase of the time

    // blocks come with the pool pointer 8 bytes in front
    static void operator delete(void* block) {
        cHUDComponentPool* pool = ((cHUDComponentPool**)block)[-2];
        pool->free(block);
    }

  u8 mbRequiresOwnUnit;                           // 1 from the constructor; cHUD's update and render run a component with it set only while the HUD has an own unit
  u8 pad_05[3];
  cHUD* mpHUD;                       // 0 from the constructor; cHUDVoiceMessageBox's constructor stores the HUD here
  sVec2 mPosA;                         // set from the widget layout
  sVec2 mPosB;
  f32 mAlphaScale;
  f32 mTimeLeft;
  f32 mDuration;
  s32 mMode;                           // sets it (0, 1 or 2 decide how mTimeLeft follows mDuration)
  u8 mbPulseSine;
  u8 mbPulseForever;
  u8 mbRenderEnabled;
};

#endif
