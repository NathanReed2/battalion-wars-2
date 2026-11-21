// cCameraFade: the full-screen colour fade (fade out, fade in, flash) of the game camera. One global, gCameraFade
// update is called once per frame, draw by every view's 2D pass.
// The owner's notes call it "CameraFade".
#ifndef GAME_CCAMERAFADE_H
#define GAME_CCAMERAFADE_H

#include "game/gtypes.h"
#include "game/sU8Color.h"

enum eCameraFadeState {
    kFadeNone = 1,      // nothing drawn
    kFadeHeld = 2,      // the colour covers the screen (a fade out ended)
    kFadeIn = 3,        // the colour fades away (waits for the world below the camera while mReady is 0)
    kFadeOut = 4,       // the colour fades
    kFadeFlash = 5      // fades in, then out again (mDuration, then mDuration2)
};

class cCameraFade {
public:
    cCameraFade();                                                  // inline in the static initialiser
    ~cCameraFade();
    static void operator delete(void*);                             // empty (defined in cCameraFade)

    bool update();
    void draw();
    bool flash(const sU8Color*, f32, f32, u8);                      // (colour, seconds, seconds out, priority)
    bool fadeIn(const sU8Color*, f32);                              // (colour, seconds)
    bool fadeOut(const sU8Color*, f32);                             // (colour, seconds)
    void drawFlash();
    void drawFadeIn();
    void drawFadeOut();
    void clear();

  sU8Color mColour;
  f32 mAlphaRate;              // alpha change per frame (the sign tells the direction)
  u8 mAlpha;                   // 0x80 from the initialiser, never read
  s32 mState;                  // eCameraFadeState
  u16 mFrame;                  // frames since the start
  u16 mDuration;               // frames
  u16 mDuration2;              // flash: frames of the second half
  u8 mFlags;                   // bit 0: the flash is in its second half
  u8 mPriority;                // a flash replaces a running one only with at least this priority
  f32 mTimeout;                // fade in: game time after which it starts without waiting for the world
  u8 mReady;                   // fade in: the world below the camera is loaded (or the timeout passed)
  f32 mVolumeRate;             // volume change per frame
  f32 mVolume;                 // 1.0 outside a fade
};

extern cCameraFade gCameraFade;

void drawQuad(sU8Color colour);             // a full-screen quad of the colour (cCameraFade)

#endif
