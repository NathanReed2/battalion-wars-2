// The boot sequence: shows the strap and the ESRB warning while the boot tasks of cGame::init run, a few at a time
// between frames.
#ifndef GAME_CBOOTSEQUENCE_H
#define GAME_CBOOTSEQUENCE_H

#include "game/version.h"
#include "game/cStrapScreen.h"

#if BUILD_VERSION >= BW2_EU
#define BOOT_SCREENS 1      // EU: the strap only (the ESRB warning is set up but never shown)
#else
#define BOOT_SCREENS 2
#endif

// One boot step (the table kBootTasks of cGame)
struct sBootTask {
  void (*mCallback)();
  u32 mMinTime;                // milliseconds the step needs
  bool mAlways;                // runs even when less time is left
};

class cBootSequence {
public:
    cBootSequence(const sBootTask*, int);                // the task table, its length

    void run();                                         // shows the screens in turn, then finishes the tasks
    void reserved();                                    // empty, called first by run (the name has no evidence)
    void begin();                                       // time scale 1, the players' views off
    void holdColour(u8*, f32);                          // colour, seconds: fills the screen with the colour
    void unloadScreens();
    void end();                                         // puts the time scale and the views back
    u32 runTask(u32);                                   // milliseconds left; runs the next task if it fits, returns the milliseconds it took
    void finishTasks();
#if BUILD_VERSION >= BW2_EU
    void setDpdEnabled(int enabled);                    // EU: both remotes' pointers on or off (show, each frame)
#endif

  f32 mSavedTimeScale;
  cStrapScreen mStrap[1];      // arrays of one: __construct_array with count 1
  cStartupScreen mWarning[1];
  cStartupScreen* mScreens[BOOT_SCREENS];   // mStrap[0], mWarning[0] (EU: mStrap[0])
  u32 mGroup;                  // passed to load of the screens, counts up
  const sBootTask* mpTask;     // the next task
  int mTasksLeft;
};

#endif
