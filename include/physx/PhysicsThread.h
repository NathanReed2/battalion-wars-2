// PhysicsThread: the scene's simulation thread, derived from NxThread; it waits on the scene's start event and
// runs the scene's step.
#ifndef PHYSX_PHYSICSTHREAD_H
#define PHYSX_PHYSICSTHREAD_H

#include "physx/NxThread.h"
#include "physx/NxUserAllocator.h"

class NpScene;   // scene implementation

class PhysicsThread : public NxThread {
public:
    PhysicsThread(u8*, NpScene*);
    static void* operator new(unsigned long size, int type) { return gPxAllocator->malloc(size, type); }
    static void operator delete(void* block) { gPxAllocator->free(block); }
    virtual ~PhysicsThread() {}
    virtual void execute();  // the loop

  u8 pad_04[4];    // the thread base has only the table pointer
  u8* mStartEvent;    // the scene's start event
  NpScene* mScene;    // the scene
};

#endif
