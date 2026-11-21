// The SDK's NxMutex try-lock guard, taken around the calls that reach the core (ReadWriteMutex's API lock); the
// function ends when it is not granted. Its destructor unlocks a held mutex; trylock__7NxMutexFv / unlock__7NxMutexFv
// are NxMutex::trylock / unlock (FPU); the including unit declares them first.
#ifndef PHYSX_NXMUTEXTRYLOCK_H
#define PHYSX_NXMUTEXTRYLOCK_H

#include "physx/ReadWriteMutex.h"
#include "physx/px_types.h"

struct NxMutexTryLock {
    u32 mLock;
    NxMutexTryLock()
        : mLock(0)
    {
    }
    ~NxMutexTryLock()
    {
        if (mLock) {
            unlock__7NxMutexFv(mLock);
        }
    }
};

#define API_LOCK_OR(lock, owner, failed)                \
    NxMutexTryLock lock;                                \
    if (trylock__7NxMutexFv((owner).ReadWriteMutex::mApiLock)) {   \
        lock.mLock = (owner).ReadWriteMutex::mApiLock;     \
    } else {                                            \
        return failed;                                  \
    }

#define API_LOCK(lock, owner) API_LOCK_OR(lock, owner, )

// The same lock, cleared again on the refused path
#define API_LOCK_CLEARED(lock, owner)                   \
    NxMutexTryLock lock;                                \
    if (trylock__7NxMutexFv((owner).ReadWriteMutex::mApiLock)) {   \
        lock.mLock = (owner).ReadWriteMutex::mApiLock;     \
    } else {                                            \
        lock.mLock = 0;                                 \
        return;                                         \
    }

#endif
