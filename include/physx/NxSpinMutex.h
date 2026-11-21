// A recursive spin lock. Acquiring spins until the state word is free (-1) or the owner is this thread, then
// counts the recursion; the release decrements the count and stores -1 / 0 back.
#ifndef PHYSX_NXSPINMUTEX_H
#define PHYSX_NXSPINMUTEX_H

#include "physx/px_types.h"

class NxSpinMutex {
public:
    NxSpinMutex()
        : mLockState(-1), mOwnerThread(0), mRecursionCount(0)
    {
    }
  s32 mLockState;    // -1 free
  u32 mOwnerThread;    // owner thread
  u32 mRecursionCount;    // recursion count
};

#endif
