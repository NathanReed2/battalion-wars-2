// ShapeInstancePair.cpp: the shape instance pairs' pools and their manager.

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

// NearPhasePairCache's operator delete.

inline void NearPhasePairCache::operator delete(void* block)
{
    gPxAllocator->free(block);
}

// The solver's body record
class SolverBody : public SolverBodyData {
public:
    SolverBody();
    ~SolverBody();
    static void* operator new[](unsigned long size)
    {
        return gPxAllocator->malloc(size, 0x27);
    }
    static void operator delete(void* block)
    {
        gPxAllocator->free(block);
    }
    static void operator delete[](void* block);

  u32 mSolverIterationCount; // the solver iterations its rows take part in
};

#include "physx/SolverCore.h"

// A group's solver bodies (GroupSolveContext)
struct SolverBodyPool {
  SolverBody* bodies;
  u32 capacity;
  u32 count;
  u32 maxIterations; // the most solver iterations a body asks for
  SolverCore* solver; // the bodies' array
  SolverBody* staticBody; // a static body, all zero
  SolverCore* rowSolver;
  void* rows;
  u32 rowCapacity;
  u32 rowCount;
  u32 arrayBegin;
  u32 arrayEnd;
  u32 arrayCapacityEnd;
  u8 pad_34[4];
};

void SolverBody::operator delete[](void* block);

SIPPool::SIPPool()
{
    mFirstFree = 0xFFFFFFFF;
    mHighWater = 0;
    mUsed = 0;
}

// freed through the SDK's allocator
SIPPool::~SIPPool() {}

// a record from the free list, else the next unused one (none when all 128 are)
extern "C" ShapeInstancePair2* allocateSIP__7SIPPoolFR5ShapeR5ShapeUi(SIPPool* self, Shape& shape0, Shape& shape1, u32 timeStamp)
{
    u32 freeIndex = self->mFirstFree;
    if (freeIndex != 0xFFFFFFFF) {
        self->mFirstFree = self->entries()[freeIndex].timeStamp;
    } else {
        freeIndex = self->mHighWater;
        if (freeIndex == 128) {
            return 0;
        }
        self->mHighWater = freeIndex + 1;
    }
    self->mUsed++;
    return new (&self->entries()[freeIndex]) ShapeInstancePair2(shape0, shape1, self, timeStamp);
}

// a record back to the free list
extern "C" void deallocateSIP__7SIPPoolFP18ShapeInstancePair2(SIPPool* self, ShapeInstancePair2* sip)
{
    if (sip) {
        sip->cache.~NearPhasePairCache();
    }
    u32 index = ((u32)sip - (u32)self->entries()) / sizeof(ShapeInstancePair2);
    sip->timeStamp = self->mFirstFree;
    self->mFirstFree = index;
    self->mUsed--;
}

SIPPoolManager::SIPPoolManager() {}

SIPPoolManager::~SIPPoolManager()
{
    udword n = mPools.GetNbEntries();
    SIPPool** pools = (SIPPool**)mPools.mEntries;
    while (n--) {
        SIPPool* pool = *pools++;
        if (pool) { // ICE's DELETESINGLE
            delete pool;
        }
    }
}

// the pools sorted by their records in use, through a radix sort of the counts on the stack
extern "C" void sortPools__14SIPPoolManagerFv(SIPPoolManager* self)
{
    udword nb = self->mPools.GetNbEntries();
    if (nb < 2) {
        return;
    }
    udword* keys = (udword*)__alloca(nb * sizeof(udword));
    SIPPool** pools = (SIPPool**)self->mPools.mEntries;
    for (udword i = 0; i < nb; i++) {
        keys[i] = pools[i]->mUsed;
    }
    IceCore::RadixSort sorter;
    const udword* ranks = sorter.Sort(keys, nb, IceCore::RADIX_UNSIGNED).mRanks;
    if (sorter.mNbHits) {
        return;
    }
    SIPPool** copy = (SIPPool**)__alloca(nb * sizeof(SIPPool*));
    for (udword i = 0; i < nb; i++) {
        copy[i] = pools[i];
    }
    for (udword i = 0; i < nb; i++) {
        pools[i] = copy[ranks[i]];
    }
}

// a record from the first pool with one free, else from a new pool
extern "C" ShapeInstancePair2* createInstance__14SIPPoolManagerFR5ShapeR5ShapeUi(SIPPoolManager* self, Shape& shape0,
                                                                  Shape& shape1, u32 flags)
{
    udword n = self->mPools.GetNbEntries();
    SIPPool** pools = (SIPPool**)self->mPools.mEntries;
    while (n--) {
        ShapeInstancePair2* sip = allocateSIP__7SIPPoolFR5ShapeR5ShapeUi(*pools++, shape0, shape1, flags);
        if (sip) {
            return sip;
        }
    }
    SIPPool* pool = new (0x26) SIPPool;
    self->mPools.Add((unsigned long)pool);
    return allocateSIP__7SIPPoolFR5ShapeR5ShapeUi(pool, shape0, shape1, flags);
}

// a record released; its pool deleted when empty
extern "C" void deleteInstance__14SIPPoolManagerFP18ShapeInstancePair2(SIPPoolManager* self, ShapeInstancePair2* sip)
{
    SIPPool* pool = sip->pool;
    deallocateSIP__7SIPPoolFP18ShapeInstancePair2(pool, sip);
    if (pool->mUsed == 0) {
        const unsigned long* entries = self->mPools.mEntries;
        for (udword i = 0; i < self->mPools.GetNbEntries(); i++) {
            if ((SIPPool*)entries[i] == pool) {
                if (pool) { // ICE's DELETESINGLE
                    delete pool;
                }
                self->mPools.DeleteIndex(i);
                return;
            }
        }
    }
}

// one solver body per body of the group: its velocities, its inverse mass and world
// inverse inertia (zero for a kinematic body), the body told its solver body, the iteration count kept
extern "C" void addGroupSolverBodies__14SolverBodyPoolFP4Body(SolverBodyPool* context, Body* group)
{
    u32 size = group->mConstraintGroup.mBodyCount;
    context->count = 0;
    context->maxIterations = 0;
    if (size > context->capacity) {
        context->solver->freeSolverBodies(context->bodies);
        context->bodies = (SolverBody*)context->solver->allocSolverBodies(size);
        context->capacity = size;
    }
    for (Body* body = group; body; body = body->mConstraintGroup.mNext) {
        SolverBody* solverBody = &context->bodies[context->count++];
        solverBody->mLinearVelocity = body->mCurrentLinearVelocity;
        solverBody->mAngularVelocity = body->mCurrentAngularVelocity;
        *(Body**)solverBody->pad_3C = body; // the body
        if (!(body->getPublicFlags() & 0x80)) {
            solverBody->mInvMass = body->mInverseMass;
            solverBody->mInvInertia = body->mWorldInvInertia;
        } else {
            solverBody->mInvMass = 0.0f;
            solverBody->mInvInertia.m[0][0] = 0.0f;
            solverBody->mInvInertia.m[0][1] = 0.0f;
            solverBody->mInvInertia.m[0][2] = 0.0f;
            solverBody->mInvInertia.m[1][0] = 0.0f;
            solverBody->mInvInertia.m[1][1] = 0.0f;
            solverBody->mInvInertia.m[1][2] = 0.0f;
            solverBody->mInvInertia.m[2][0] = 0.0f;
            solverBody->mInvInertia.m[2][1] = 0.0f;
            solverBody->mInvInertia.m[2][2] = 0.0f;
        }
        body->mpSolverBody = (int)solverBody;
        u32 iterations = body->getSolverIterationCount();
        solverBody->mSolverIterationCount = iterations;
        if (iterations > context->maxIterations) {
            context->maxIterations = iterations;
        }
    }
}
