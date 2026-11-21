// NpInternalThread: a worker thread of the scene that runs the scene's task queue. mIndex is the worker's
// index (a bit position in the scene's worker masks), mGroup selects which queue pass it runs.
#ifndef PHYSX_NPINTERNALTHREAD_H
#define PHYSX_NPINTERNALTHREAD_H

#include "physx/NxThread.h"

class NpScene;   // scene implementation

class NpInternalThread : public NxThread {
public:
    static void operator delete(void*);       // defined inline in NpInternalThread.cpp
    static void* operator new(unsigned long, int);   // defined inline in NpScene.cpp
    NpInternalThread(NpScene*, u32, u8);   // inline
    virtual ~NpInternalThread();
    virtual void execute();  // the run loop

  u8 pad_04[4];    // the thread base has only the table pointer
  NpScene* mScene;    // the scene
  u32 mIndex;    // the worker's index
  u8 mGroup;    // 0 / 1: which queue pass
};

#endif
