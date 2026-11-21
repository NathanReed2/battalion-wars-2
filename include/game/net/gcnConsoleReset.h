// The console reset / power handler (gcnConsoleReset): the one instance is global.
// A helper thread polls the reset switch every frame; update runs on the main thread and calls the reset.
#ifndef GAME_GCNCONSOLERESET_H
#define GAME_GCNCONSOLERESET_H

#include "game/gtypes.h"

#include "revolution/OS/OSThread.h"

// The disk check result and the request flags are written from callbacks and the helper thread: volatile.
class gcnConsoleReset {
public:
    gcnConsoleReset();
    virtual ~gcnConsoleReset();

  volatile s32 miDiskCheckResult;                    // DVDCheckDiskAsync result, -1 while asked
  volatile u8 mbDiskCheckDone;                     // set when that result has arrived
  u8 mbSuspended;                     // does nothing while set
  volatile u8 mbResetRequested;                     // reset requested: set by the reset switch or the button
  volatile u8 mbPowerOffRequested;                     // power-off requested
  u8 mbEnabled;                     // handler enabled; cleared by cDiscErrorScreen::update when the drive status is -1
  u8 mbPowerOffAllowed;                     // likewise
  u8 mStack[0x1000];             // stack of the thread
  u8 pad_100E[2];
  OSThread mThread;              // the helper thread
  OSThread* mpMainThread;        // the thread that created the handler
  void (*mpIdleWait)();          // cNandQueue::init installs the wait-for-idle callback here
  void (*mpResetCallback)();            // called by the reset
};

extern "C" {
s32 resetIsMainThread(gcnConsoleReset*);
void resetPowerCallback();
s32 resetStartHelperThread(gcnConsoleReset*);
void resetPollSwitch(gcnConsoleReset*);
void resetUpdate(gcnConsoleReset*);
void* resetHelperThreadMain(void*);
void resetDiskCheckCallback(s32);
void resetLeaveGame(gcnConsoleReset*, int);
}

extern gcnConsoleReset* gResetHandler;

extern u8 gSkipStrapOnRestart;  // OSRestart's reset code is 2 when set: the next boot skips the strap

#endif
