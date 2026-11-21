// cControllerWatcher: the controller watcher (global, function-local static of get()). Every frame it
// asks its cControllerSlots which expected Wii Remotes are ready or mismatched; once that has held for a while it pauses
// the game and draws a message box, and it resumes when the controllers are back.
// In a network game (gGame.mIsNetworkGame) it still pauses (flags, player bit) and draws the box; only the mode switch and the
// redraw of the saved frame are skipped.
// The loading screen and the mission code call get(), update() and the flags.
#ifndef GAME_CCONTROLLERWATCHER_H
#define GAME_CCONTROLLERWATCHER_H

#include "game/gtypes.h"
#include "game/net/cControllerSlots.h"

class cControllerWatcher {
public:
    cControllerWatcher();
    static cControllerWatcher& get();
    void update();
    int pause(void* context, int locked);
    int resume(void* context, int locked);
    int settle(int ready);
    void drawMessage(u32 kind);

  u8 mPaused;                          // the game is paused for the message
  bool mIdle;                          // no mission is running (cGame clears it for a mission)
  s32 mSavedMode;                      // cGameLoop's mode, restored on resume (-1: none)
  u16 mCountMismatch;                  // frames (up to 30) the problem was seen as 'mismatch'
  u16 mCountReady;                     // frames (up to 30) it was seen as 'ready'
  s32 mShown;                          // message on screen: 0 none, 1 ready text, 2 mismatch text
  s64 mLastProblem;                    // OSGetTime of the last frame with a problem
  cControllerSlots mSlots;
};

#endif
