// PhysicsThread: the scene thread.

#include "physx/PhysicsThread.h"

extern "C" void reset__6NxSyncFv(u8*);            // FPU, empty
extern "C" bool wait__6NxSyncFUi(u8*, int);       // FPU, returns true
extern "C" bool quitIsSignalled__8NxThreadFv(NxThread*); // FPU, returns true
extern "C" void quit__8NxThreadFv(NxThread*); // FPU, empty
extern "C" void executeScene(NpScene* scene); // NpScene

PhysicsThread::PhysicsThread(u8* flags, NpScene* scene)
{
    mStartEvent = flags;
    mScene = scene;
}

void PhysicsThread::execute()
{
    for (;;) {
        wait__6NxSyncFUi(mStartEvent, -1);
        reset__6NxSyncFv(mStartEvent);
        if (quitIsSignalled__8NxThreadFv(this)) {
            quit__8NxThreadFv(this);
        }
        executeScene(mScene);
    }
}
