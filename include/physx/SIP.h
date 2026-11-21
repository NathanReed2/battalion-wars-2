// The near phase core's shape pair records (ShapeInstancePair2), their pools and the pool manager.
#ifndef PHYSX_SIP_H
#define PHYSX_SIP_H

#include "physx/IceCore.h"
#include "physx/NearPhasePairCache.h"
#include "physx/NxUserAllocator.h"
#include "physx/px_types.h"

class Shape;

// A shape pair's base: the body's contact list link and the two shapes.
struct ShapePairBase {
    ShapePairBase(Shape* shape0, Shape* shape1)
        : nextInBodyContactList(0)
        , shape0(shape0)
        , shape1(shape1)
    {
    }
    ~ShapePairBase() {}

  ShapePairBase* nextInBodyContactList;
  Shape* shape0;
  Shape* shape1;
};

// A shape pair's interaction record: the pool, the flags, the touch stamp
// (the pool's free link while unused), the shapes' update counters, a self-linked list node and the pair's contact cache
class SIPPool;
struct ShapeInstancePair2 : ShapePairBase {
    ShapeInstancePair2(Shape& shape0, Shape& shape1, SIPPool* pool, u32 timeStamp)
        : ShapePairBase(&shape0, &shape1)
        , cache(&shape0, &shape1)
    {
        this->pool = pool;
        this->timeStamp = timeStamp;
        prev = this;
        next = this;
        lastUpdateCounterA = 0;
        lastUpdateCounterB = 0;
        flags = 0;
    }
    // the near phase core's list sentinel
    ShapeInstancePair2()
        : ShapePairBase(0, 0)
        , cache(0, 0)
    {
        pool = 0;
        timeStamp = 0xFFFFFFFF;
        prev = this;
        next = this;
        lastUpdateCounterA = 0;
        lastUpdateCounterB = 0;
        flags = 0;
    }
    ~ShapeInstancePair2() {}
    static void* operator new(unsigned long, void* place) { return place; }

  SIPPool* pool;
  u32 flags;              // 2: the pair has contacts
  u32 timeStamp;          // the scene's step stamp at the last touch; the next free entry's index while in the pool's free list
  u32 lastUpdateCounterA; // shape0's update counter when the pair was last updated
  u32 lastUpdateCounterB; // shape1's
  ShapeInstancePair2* next;
  ShapeInstancePair2* prev;
  NearPhasePairCache cache;
};

// 128 interaction records, a free list through their timeStamp (-1: none) and the high-water mark
class SIPPool {
public:
    SIPPool();
    ~SIPPool();
    static void* operator new(unsigned long size, int type)
    {
        return gPxAllocator->malloc(size, type);
    }
    static void operator delete(void* block)
    {
        gPxAllocator->free(block);
    }

  u32 mFirstFree;
  u32 mHighWater;
  u32 mUsed;
    ShapeInstancePair2* entries() { return (ShapeInstancePair2*)mStorage; }

  u8 mStorage[128 * sizeof(ShapeInstancePair2)]; // the records, constructed one at a time (allocateSIP)
};

// The pools (an ICE container of SIPPool pointers)
class SIPPoolManager {
public:
    SIPPoolManager();
    ~SIPPoolManager();

  IceCore::ContainerSizeT mPools;
};

#endif
