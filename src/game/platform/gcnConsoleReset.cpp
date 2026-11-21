// The console reset / power handler: a helper thread polls the reset switch every frame, the main thread acts on it.
#include "game/net/gcnConsoleReset.h"
#include "game/net/os_types.h"
#include "revolution/OS.h"
#include "revolution/VI.h"
#include "revolution/DVD.h"
#include "revolution/GX/GXMisc.h"
#include "revolution/SC.h"
#include "game/cControllerTable.h"
#include "game/net/cBackgroundThread.h"
#include "game/soundEngine.h"
#include "game/video.h"

extern "C" {
s32 OSGetResetSwitchState();
s32 OSGetResetButtonState();
int DVDCheckDiskAsync(DVDCommandBlock* block, DVDCBCallback callback);   // BW2's SDK has it; the headers do not
void OSRestart(u32 resetCode);
void VISetGamma(VIGamma gamma);
void THPPlayerStop();
void GXSetCurrentGXThread();
}

gcnConsoleReset* gResetHandler;                     // the instance (sResetHandler)
u8 gSkipStrapOnRestart;                                // OSRestart's reset code is 2 when set: the next boot skips the strap
static gcnConsoleReset sResetHandler;              // constructed by the static initialiser
DVDCommandBlock gResetDiscCheckBlock;                   // the reset's disc check

// The four flags other contexts write (disc callback, power callback, helper thread) are volatile.
gcnConsoleReset::gcnConsoleReset() {
    miDiskCheckResult = -1;
    mbDiskCheckDone = 0;
    mbPowerOffRequested = 0;
    mbSuspended = 0;
    mbResetRequested = 0;
    mbEnabled = 1;
    mbPowerOffAllowed = 1;
    mpMainThread = 0;
    mpIdleWait = 0;
    mpResetCallback = 0;
    gResetHandler = this;
}

gcnConsoleReset::~gcnConsoleReset() {
    gResetHandler = 0;
}

s32 resetIsMainThread(gcnConsoleReset* handler) {
    return OSGetCurrentThread() == handler->mpMainThread;
}

void resetPowerCallback() {
    gResetHandler->mbPowerOffRequested = gResetHandler->mbPowerOffAllowed;
}

s32 resetStartHelperThread(gcnConsoleReset* handler) {
    if (OSCreateThread(&handler->mThread, resetHelperThreadMain, handler, &handler->mStack[0x1000], 0x1000, 15, 1)) {
        OSResumeThread(&handler->mThread);
    }
    handler->mpMainThread = OSGetCurrentThread();
    OSSetPowerCallback(resetPowerCallback);
    return 1;
}

void resetPollSwitch(gcnConsoleReset* handler) {
    if (!handler->mbResetRequested) {
        if (OSGetResetSwitchState()) {
            handler->mbResetRequested = 1;
        }
    }
}

void resetUpdate(gcnConsoleReset* handler) {
    if (handler->mbEnabled) {
        if (!handler->mbSuspended) {
            if (!handler->mbResetRequested) {
                if (OSGetResetButtonState()) {
                    handler->mbResetRequested = 1;
                }
            } else {
                resetLeaveGame(handler, 0);
            }
            if (handler->mbPowerOffRequested) {
                resetLeaveGame(handler, 0);
            }
        }
    }
}

void* resetHelperThreadMain(void* arg) {
    while (true) {
        resetPollSwitch((gcnConsoleReset*)arg);
        VIWaitForRetrace();
    }
}

void resetDiskCheckCallback(s32 result) {
    gcnConsoleReset* handler = gResetHandler;
    handler->miDiskCheckResult = result;
    handler->mbDiskCheckDone = 1;
}

void resetLeaveGame(gcnConsoleReset* handler, int toMenu) {
    static u8 sStarted;   // set once the reset has started
    if (!handler->mbEnabled) {
        return;
    }
    if (!resetIsMainThread(handler)) {
        handler->mbResetRequested = 1;
        OSReport("gcnConsoleReset::DoQuit() Not main thread\n");
        return;
    }
    if (sStarted) {
        return;
    }
    sStarted = 1;
    handler->miDiskCheckResult = -1;
    handler->mbDiskCheckDone = 0;
    DVDCheckDiskAsync(&gResetDiscCheckBlock, (DVDCBCallback)resetDiskCheckCallback);
    OSCancelThread(&handler->mThread);
    backgroundThreadKill();
    GXSetCurrentGXThread();
    THPPlayerStop();
    VIWaitForRetrace();
    if (handler->mpIdleWait) {
        handler->mpIdleWait();
    }
    if (handler->mpResetCallback) {
        handler->mpResetCallback();
    }
    soundStartFadeOut(1);
    soundUpdate();
    VIWaitForRetrace();
    gxWaitForDrawDone();
    VIWaitForRetrace();
    GXDrawDone();
    VIWaitForRetrace();
    s16 offset[2];
    offset[0] = 0;
    offset[1] = 0;
    videoMovePicture(offset);
    VISetBlack(1);
    VISetGamma(VI_GM_1_0);
    VIFlush();
    VIWaitForRetrace();
    gControllerTable.shutdown();
    for (u32 frames = 0; !handler->mbDiskCheckDone; frames++) {
        VIWaitForRetrace();
        if (frames > 120) {
            handler->mbDiskCheckDone = 1;
        }
    }
    while (SCCheckStatus() == 1) {
    }
    if (handler->mbPowerOffRequested) {
        OSShutdownSystem();
    }
    if (toMenu) {
        OSReturnToMenu();
    }
    if (handler->miDiskCheckResult == 1) {
        OSRestart(gSkipStrapOnRestart ? 2 : 0);
    } else {
        OSReturnToMenu();
    }
}
