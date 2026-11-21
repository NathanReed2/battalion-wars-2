// cBackgroundThread
// Thread base of the load screen: runs a draw loop on a thread.
#ifndef GAME_CBACKGROUNDTHREAD_H
#define GAME_CBACKGROUNDTHREAD_H

#include "game/gtypes.h"

class cBackgroundThread {
public:
    cBackgroundThread();
    virtual ~cBackgroundThread();
    virtual void start();                   // creates and resumes the thread
    virtual void stop();
    virtual void stopAndWait();
    virtual void draw() = 0;                // the only pure virtual
    static void operator delete(void*) {}   // instances are never freed through the global delete
};

extern "C" {
void backgroundThreadKill();
void profilerBufferSwap();
void profilerStartFrame(f32);
void profilerEndFrame();
void backgroundThreadAllocStack();
void profilerInit();
}

#endif
