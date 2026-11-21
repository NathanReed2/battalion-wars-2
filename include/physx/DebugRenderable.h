// Two empty one-byte objects of the platform layer: their constructors are empty functions the users call
// through extern "C", their destructors out-of-line deleting destructors the users' destructors call with the
// flag -1.
#ifndef PHYSX_DEBUGRENDERABLE_H
#define PHYSX_DEBUGRENDERABLE_H

#include "physx/px_types.h"

extern "C" void __ct__Q212NxFoundation15DebugRenderableFv(u8*); // Box.cpp, empty
extern "C" void __ct__6NxSyncFv(u8*); // FPU.cpp, empty

// NxFoundation::DebugRenderable (the Scene and NpScene hold one).
namespace NxFoundation {
class DebugRenderable {
public:
    DebugRenderable() { __ct__Q212NxFoundation15DebugRenderableFv(&mStorage); }
    ~DebugRenderable();
    static void operator delete(void*);   // defined inline in Box.cpp
  u8 mStorage;
};
}

// NxSync: a platform event (the scene's start events and the scheduler's events); mHandle is the byte the
// event functions take.
class NxSync {
public:
    NxSync() { __ct__6NxSyncFv(&mHandle); }
    ~NxSync();
  u8 mHandle;
};

#endif
