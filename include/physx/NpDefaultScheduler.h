// The scene's task scheduler: two ring buffers of tasks (A: the simulation's, B: background work) under a spin
// lock, and the events that signal work and the end of the simulation.
#ifndef PHYSX_NPDEFAULTSCHEDULER_H
#define PHYSX_NPDEFAULTSCHEDULER_H

#include "physx/px_types.h"
#include "physx/NxSpinMutex.h"
#include "physx/DebugRenderable.h"

class NxThread;   // the queued task (NxThread.h): pollForWork runs its execute slot

// A ring buffer of tasks (grows to 16, then doubles, copying in ring order; tasks are taken from the head)
struct sPxTaskRing {
  NxThread** data;
  u32 capacity;
  u32 count;
  u32 head;
  u32 tail;
};

class NpDefaultScheduler {
public:
    NpDefaultScheduler();
    ~NpDefaultScheduler();     // not virtual
    virtual void addTask(void*);  // queue a task into ring A (signals the events when it was empty)
    virtual void addBackgroundTask(void*);  // queue a task into ring B
    virtual void waitTasksComplete();  // runs tasks until none is left

  NxSpinMutex mLock;    // the scheduler's lock
  u8 mbSimulationEnded;    // set by the constructor; ring A is not taken from while it is set
  u8 mbShutdown;    // set on shutdown: neither ring is taken, the waits return 3
  sPxTaskRing mRingA;    // ring A
  sPxTaskRing mRingB;    // ring B
  u32 mRingATaskCount;    // ring A's tasks in progress
  u32 mRingBTaskCount;    // ring B's tasks in progress
  NxSync mRingAWorkEvent;    // event objects
  NxSync mSimulationEndWaitEvent;    // ring A has work
  NxSync mShutdownWaitEvent;    // ring A has work (wait type 2)
  NxSync mRingBWorkEvent;    // ring B has work
};

#endif
