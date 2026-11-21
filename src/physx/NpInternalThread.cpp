// NpInternalThread: the scene's worker: its run loop and destructor.

#include "physx/NxUserAllocator.h"
#include "physx/NpInternalThread.h"
#include "physx/NpScene.h"
#include "physx/px_types.h"

extern "C" void __ct__10NxFPUGuardFv(u32*);                // Articulation
extern "C" void ResetFPU(u32*);                // Articulation
extern "C" int pollForWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler*, int);  // NpDefaultScheduler
extern "C" int pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(NpDefaultScheduler*, int);  // NpDefaultScheduler
extern "C" bool quitIsSignalled__8NxThreadFv(NxThread*);      // FPU
extern "C" void quit__8NxThreadFv(NxThread*);      // FPU

inline void NpInternalThread::operator delete(void* block)
{
    gPxAllocator->free(block);
}

void NpInternalThread::execute()
{
    u32 guard;
    __ct__10NxFPUGuardFv(&guard);
    ResetFPU(&guard);
    if (mGroup) {
        for (;;) {
            int result = pollForBackgroundWork__18NpDefaultSchedulerF12NxThreadWait(&mScene->mScheduler, 2);
            if (quitIsSignalled__8NxThreadFv(this) && result != 1) {
                quit__8NxThreadFv(this);
            }
        }
    } else {
        for (;;) {
            int result = pollForWork__18NpDefaultSchedulerF12NxThreadWait(&mScene->mScheduler, 2);
            if (quitIsSignalled__8NxThreadFv(this) && result != 1) {
                quit__8NxThreadFv(this);
            }
        }
    }
}

NpInternalThread::~NpInternalThread()
{
}
