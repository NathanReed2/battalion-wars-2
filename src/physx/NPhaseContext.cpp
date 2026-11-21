// NPhaseContext.cpp: the near phase's per-thread context: the pair filter, the mesh tags' capacity, the calling
// thread's context made on first use.

#include "physx/NxQuatOps.h"
#include "physx/AxisConstraint.h"
#include "physx/Joint.h"
#include "physx/Material.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxMat33.h"
#include "physx/NxMat34.h"
#include "physx/NxQuat.h"
#include "physx/NxUserAllocator.h"
#include "physx/NxVec3.h"
#include "physx/NxVecOps.h"
#include "physx/PhysicsSDK.h"
#include "physx/NxContactStreamIterator.h"
#include "physx/NxShapeInterface.h"
#include "physx/Body.h"
#include "physx/CapsuleShape.h"
#include "physx/NPhaseContext.h"
#include "physx/Shape.h"
#include "physx/Scene.h"
#include "physx/SIP.h"
#include "physx/px_libc.h"
#include "physx/px_types.h"
#include "game/net/placement_new.h"
#include "physx/JointRows.h"
#include "physx/JointBodies.h" // isFixed, bodiesFixed
#include "physx/NxVecInline.h"
#include "physx/NxMatInline.h"

extern "C" void lock__7NxMutexFv(NxMutex* lock); // the lock / unlock pair on the scene's lock
extern "C" void unlock__7NxMutexFv(NxMutex* lock);
extern "C" void growContextBuffers__16NPhaseCoreSingleFUi(NPhaseCoreSingle* self, u32 count); // grows the near phase core's context buffers

extern "C" bool needContacts__5SceneCFRC5ShapeRC5Shape(Scene* scene, Shape* a, Shape* b);
extern "C" void growBuffers__13NPhaseContextFUi(void* object, u32 capacity);      // grows the thread context's buffers

extern "C" bool needContacts__5SceneCFRC5ShapeRC5Shape(Scene* scene, Shape* a, Shape* b);
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner); // the calling thread's NPhaseContext, made when it has none

extern "C" bool PxTlsSetValue(int n, int value);                    // FPU.cpp: sets value n of the calling thread's entry
extern "C" NPhaseContext* __ct__13NPhaseContextFP5Scene(NPhaseContext* self, u32 owner); // NPhaseContext's constructor

// the pair filter of a thread context's scene
extern "C" bool needContacts__13NPhaseContextFRC5ShapeRC5Shape(void* d, Shape* a, Shape* b)
{
    return needContacts__5SceneCFRC5ShapeRC5Shape((Scene*)((NPhaseContext*)d)->mpScene, a, b);
}

// the capacity raised, then passed to each thread context
extern "C" void growContextBuffers__16NPhaseCoreSingleFUi(NPhaseCoreSingle* self, u32 count)
{
    if (count > self->mBufferSize) {
        self->mBufferSize = count;
        for (u32 i = 0; i < self->mContexts.size(); i++) {
            growBuffers__13NPhaseContextFUi(self->mContexts[i], self->mBufferSize);
        }
    }
}

// the calling thread's near phase context, made (allocator type 0x66) for the owner's scene with
// the owner's capacity, kept as the thread's value and in the owner's list (under its lock)
extern "C" NPhaseContext* createContext__16NPhaseCoreSingleFv(NPhaseCoreSingle* owner)
{
    NxMutex* lock;
    NPhaseContext* context = (NPhaseContext*)gPxAllocator->malloc(0x788, 0x66);
    if (context) {
        context = __ct__13NPhaseContextFP5Scene(context, owner->mScene);
    }
    growBuffers__13NPhaseContextFUi(context, owner->mBufferSize);
    PxTlsSetValue(owner->mTlsSlot, (int)context);
    lock = &owner->mContextLock;
    lock__7NxMutexFv(lock);
    owner->mContexts.pushBack(context);
    unlock__7NxMutexFv(lock);
    return context;
}
