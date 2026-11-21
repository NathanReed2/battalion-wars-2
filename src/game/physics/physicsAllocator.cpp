// The physics allocator
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/physics/physHandleCalls.h"

sAllocState* sPhysicsAllocatorState;                      // the physics allocator's state

// the heap's destructor is inline: sAllocState's calls the cNetAllocator one
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

// constructor of the physics allocator state: a heap of the given size
sAllocState::sAllocState(u32 size) : mStatus(0), mbOwnsHeap(1) {
    const char* name = "OdeMemHeap";
    mbOwnsHeap = 1;
    mHeap.mpBuffer = heapAlloc(size, 1, 10);
    mHeap.mAllocator.initFromBuffer(name, mHeap.mpBuffer, size);
}

// destructor of the physics allocator state
sAllocState::~sAllocState() {
    mHeap.mAllocator.shutdown();
    mHeap.mpBuffer = 0;
    mStatus = 0;
}

extern "C" void physAllocatorCreate(u32 size) {
    sPhysicsAllocatorState = new sAllocState(size);
}

extern "C" void physAllocatorDestroy() {
    if (sPhysicsAllocatorState) {
        delete sPhysicsAllocatorState;
        sPhysicsAllocatorState = 0;
    }
}

extern "C" void physAllocatorPrepare() {
}

extern "C" void* physicsAlloc(u32 size) {
    sAllocState* state = sPhysicsAllocatorState;
    void* block = state->alloc(size);
    state->mCount++;
    state->mTotal += size;
    if (!block) {
        gActiveLog->print("Out of physics memory");
    }
    return block;
}

extern "C" void* physicsAllocDebug(u32 size, const char*, int, int, int) {
    return physicsAlloc(size);
}

extern "C" void physicsFree(void* block, int) {
    sPhysicsAllocatorState->mHeap.mAllocator.free(block, 0);
}

// the old size argument is ignored
extern "C" void* physicsRealloc(void* oldBlock, u32, u32 newSize) {
    sAllocState* state = sPhysicsAllocatorState;
    void* block = state->realloc(oldBlock, newSize);
    state->mCount++;
    state->mTotal += newSize;
    if (!block) {
        gActiveLog->print("Out of physics memory");
    }
    return block;
}

// class operator new of the allocator state: a heap block
void* sAllocState::operator new(u32 size) {
    return heapAlloc(size, 1, 10);
}

// class operator delete of the allocator state: gives the 0x80-byte block back
void sAllocState::operator delete(void* block) {
    heapReleaseNoop(block, 0x80, 1, 10);
}
