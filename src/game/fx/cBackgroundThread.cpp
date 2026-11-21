// Engine support code: the background loading thread (cBackgroundThread).
#include "game/net/cBackgroundThread.h"
#include "game/net/os_types.h"
#include "game/sHeapArena.h"
#include "game/version.h"
#include "game/net/gcnConsoleReset.h"
#include "revolution/OS.h"
#include "revolution/VI.h"
#include "game/video.h"

extern "C" {
void OSReport(const char* format, ...);
}

OSThread gBackgroundThread;

cBackgroundThread* gBackgroundThreadObject;            // the object whose thread runs
// volatile: backgroundThreadMain polls these on its own thread while the main thread starts and kills it
volatile u8 gBackgroundThreadRunning;                       // the thread runs
volatile u8 gBackgroundThreadStopped;                       // the thread has stopped
volatile u8 gBackgroundThreadInDraw;                       // the thread is inside draw()
volatile u8 gBackgroundThreadKilled;                       // backgroundThreadKill: the thread is not to draw again
volatile u8 gBackgroundThreadExists;                       // the thread exists
u8* gBackgroundThreadStack;                      // stack of the thread

extern "C" {

void profilerInit() {
}

void profilerEndFrame() {
}

void profilerBufferSwap() {
}

void profilerStartFrame(f32) {
}

void profilerBeginDraw() {
}

struct sEntry30 {
    u32 mFlags;
    f32 mValue;
    u8 pad[0x28];
};
f32 entriesFindFirstFlag10Value(sEntry30** list) {
    sEntry30* entry = *list;
    while (!(entry->mFlags & 0x10)) {
        entry++;
    }
    return entry->mValue;
}

void backgroundThreadAllocStack() {
    heapAlignTop(0x40, 0, 4);
    gBackgroundThreadStack = (u8*)heapAlloc(0x4000, 0, 4);
}

}

extern "C" void* backgroundThreadMain(cBackgroundThread* object) {
    while (gBackgroundThreadRunning) {
        VIWaitForRetrace();
        if (gBackgroundThreadRunning) {
            if (!gBackgroundThreadKilled) {
                gBackgroundThreadInDraw = 1;
                object->draw();
            }
            gBackgroundThreadInDraw = 0;
        }
    }
    gBackgroundThreadStopped = 1;
    return 0;
}

extern "C" void backgroundThreadForgetObject(cBackgroundThread* object) {
    if (gBackgroundThreadObject == object) {
        gBackgroundThreadObject = 0;
    }
}

cBackgroundThread::cBackgroundThread() {
    backgroundThreadForgetObject(this);
}

cBackgroundThread::~cBackgroundThread() {
    if (gBackgroundThreadObject == this) {
        stop();
    }
}

void cBackgroundThread::start() {
    backgroundThreadForgetObject(this);
    gBackgroundThreadRunning = 1;
    gBackgroundThreadObject = this;
    gBackgroundThreadStopped = 0;
    if (OSCreateThread(&gBackgroundThread, (OSThreadFunc)backgroundThreadMain, this, gBackgroundThreadStack + 4, 0x4000, 8, 1)) {
        OSResumeThread(&gBackgroundThread);
        gBackgroundThreadExists = 1;
    }
}

void cBackgroundThread::stop() {
    if (gBackgroundThreadObject == this) {
        gBackgroundThreadStopped = 0;
        gBackgroundThreadRunning = 0;
        while (!gBackgroundThreadStopped) {
#if BUILD_VERSION >= BW2_EU
            resetUpdate(gResetHandler);   // EU: the reset button works while waiting for the thread
#endif
        }
        gxWaitForDrawDone();
        backgroundThreadForgetObject(this);
        gBackgroundThreadExists = 0;
    }
}

void cBackgroundThread::stopAndWait() {
    if (gBackgroundThreadObject == this) {
        gBackgroundThreadStopped = 0;
        gBackgroundThreadRunning = 0;
        while (!gBackgroundThreadStopped) {
#if BUILD_VERSION >= BW2_EU
            resetUpdate(gResetHandler);   // EU: the reset button works while waiting for the thread
#endif
        }
        gxWaitForDrawDone();
        backgroundThreadForgetObject(this);
        gBackgroundThreadExists = 0;
    }
}

extern "C" void backgroundThreadKill() {
    if (gBackgroundThreadExists) {
        gBackgroundThreadKilled = 1;
        for (int i = 0; gBackgroundThreadInDraw; ) {
            i++;
            VIWaitForRetrace();
            if (i > 4) {
                gBackgroundThreadInDraw = 0;
                break;
            }
        }
        gxWaitForDrawDone();
        OSCancelThread(&gBackgroundThread);
        gBackgroundThreadExists = 0;
        OSReport("Kill background thread...\n");
    }
}
