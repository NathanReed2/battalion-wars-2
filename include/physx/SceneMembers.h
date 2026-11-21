// The value subobjects that Scene's constructor builds in place.
#ifndef PHYSX_SCENEMEMBERS_H
#define PHYSX_SCENEMEMBERS_H

#include "physx/px_types.h"
#include "physx/NxBounds3.h"
#include "physx/NxArray.h"
#include "physx/DebugRenderable.h"

// three zero words and a float, 0x10 bytes.
class PxContainerSizeT {
public:
  int mMaxNbEntries;
  u32 mCurNbEntries;    // element count
  void** mEntries; // elements
  f32 mGrowthFactor;    // 2.0 in the constructor
};

// the same four stores as the container above, 0x10 bytes.
class PxContainer {
public:
  int mMaxNbEntries;
  int mCurNbEntries;
  int mEntries;
  f32 mGrowthFactor; // 2.0 in the constructor
};

// six zero words, 0x18 bytes.
// A table of 8-byte entries found by two 16-bit ids through a hash table and a chain of next indices.
struct sPxPairManagerEntry {
  u16 mId0;
  u16 mId1;
  u32 mValue;
    bool differs(u16 id0, u16 id1) const { return id0 != mId0 || id1 != mId1; }
};
struct PairManager {
    PairManager();
    ~PairManager(); // purge, then the global operator delete under the delete flag

  u32 mCapacity;
  u32 mHashMask;
  u32 mCount;
  u32* mpHashTable; // first entry index per hash slot, 0xFFFFFFFF = none
  u32* mpNext;      // next entry index of the chain, per entry
  sPxPairManagerEntry* mpEntries;

    // the bucket hash of an id pair key (smaller id in the low half)
    static u32 hashKey(int key) {
        key += ~(key << 15);
        key ^= key >> 10;
        key += key << 3;
        key ^= key >> 6;
        key += ~(key << 11);
        key ^= key >> 16;
        return key;
    }

    // the bucket of an id pair (id0 <= id1)
    u32 bucketOf(u32 id0, u32 id1) {
        int key = (id0 & 0xFFFF) | (id1 << 16);
        return mHashMask & hashKey(key);
    }

    // the entry of an id pair (id0 <= id1) in the chain of its bucket, 0 if absent
    sPxPairManagerEntry* find(u32 slot, u16 id0, u16 id1) {
        u32* table = mpHashTable;
        if (table == 0) {
            return 0;
        }
        u32 index = table[slot];
        while (index != 0xFFFFFFFF && mpEntries[index].differs(id0, id1)) {
            index = mpNext[index];
        }
        if (index == 0xFFFFFFFF) {
            return 0;
        }
        return &mpEntries[index];
    }

    // the index of an entry of mpEntries (ICE PairManager::GetPairIndex)
    u32 indexOf(const sPxPairManagerEntry* entry) const { return ((u32)entry - (u32)mpEntries) / sizeof(sPxPairManagerEntry); }

    // the smallest power of two above x
    static u32 powerOfTwoAbove(u32 x) {
        x |= x >> 1;
        x |= x >> 2;
        x |= x >> 4;
        x |= x >> 8;
        x |= x >> 16;
        return x + 1;
    }
};

// the base part of the broad phase, 0x2C bytes.
class PxPruningEngine {
public:
  int mCullFlag;
  NxBounds3 mWorldBox; // empty box: max = -FLT_MAX, min = FLT_MAX;
                                 // compared per axis, all six floats copied
  void* mPruners[4];  // created when null; indexed with a byte < 4
};

// the broad phase object of the scene; the scene's broad phase methods forward to it.
// Size 0x90.
class BroadPhase : public PxPruningEngine {
public:
    BroadPhase();
    ~BroadPhase(); // the members' and the engine's destructors, ICE's allocator under the flag
    // BroadPhase::RawBounds. The broad phase's boxes: the box, its index in the list.
    // Inlines in BroadPhase.cpp
    struct RawBounds {
        RawBounds();
        static void* operator new(unsigned long size);
        static void operator delete(void* block);

  u32 mUserData;
  NxBounds3 mBounds;
  u32 mIndex;
    };

  int mpSweepAndPrune;
  PairManager mPairManager;
  u8 pad_48[4];
  f32 mSceneBoundsMinX; // FLT_MAX
  f32 mSceneBoundsMinY;
  f32 mSceneBoundsMinZ;
  f32 mSceneBoundsMaxX; // -FLT_MAX
  f32 mSceneBoundsMaxY;
  f32 mSceneBoundsMaxZ;
  int mDynamicPrunerIndex;
  int mNarrowPhaseFlags;
  PxContainerSizeT mDirtyShapes;
  int mRawBoundsBegin;
  int mRawBoundsEnd;
  int mRawBoundsCapacityEnd;
  u8 pad_88[4];
  int mpRawBoundsReport; // the descriptor's raw bounds report
};

// an empty class: the scene's lock, NpPhysicsSDK's lock, the scene's two API locks
// (4-byte blocks of the allocator's type 0x1F) and the near phase core's.
class NxMutex {
public:
    NxMutex();
    ~NxMutex(); // the allocator's free under the delete flag
    static void operator delete(void* block) { gPxAllocator->free(block); }
};

// The scene lock's holder: one byte, its constructor and destructor inlined. Scene's destructor tests its
// address before destroying the lock.
class SceneLockHolder {
public:
    ~SceneLockHolder() {}

  NxMutex mMutex;
};

// an empty class (DebugRenderable.h).

// The scene statistics, 0x38 bytes.
class SceneStats {
public:
    SceneStats();

  int mCounters[14];
};
typedef SceneStats SceneStatsData;

// The statistics' updates go through volatile words, so each update reloads the word after storing it.
static inline int statAdd(volatile SceneStats& stats, int index, unsigned int n)
{
    stats.mCounters[index] += n;
    return stats.mCounters[index];
}

// a count up by one with its maximum (the word after it); the maximum returned
static inline int statRaise(volatile SceneStats& stats, int index)
{
    int count = ++stats.mCounters[index];
    if (count > stats.mCounters[index + 1]) {
        stats.mCounters[index + 1] = count;
    }
    return stats.mCounters[index + 1];
}

// An id pool, 0x14 bytes: take the
// smallest free id and remove it, or else the counter's value and bump it; released ids go back to the free list.
class IDPool {
public:
    IDPool()
        : mNextId(0)
    {
    }

  u32 mNextId;          // next new id
  NxArray<u32> mFreeIds; // free ids
};

// The scene holds three of these. 0x34 bytes.
class CCDSkeleton {
public:
    CCDSkeleton()
        : mpBuffer(0)
    {
        for (int i = 0; i < 9; i++) {
            mBufferInfo[i] = 0;
        }
    }
    ~CCDSkeleton()
    {
        if (mpBuffer) {
            gPxAllocator->free(mpBuffer);
            mpBuffer = 0;
        }
    }

  void* mpBuffer; // freed by the destructor
  int mBufferInfo[9];
  u8 pad_28[0xC];
};

// The scene's holder of three blocks: its inlined destructor destroys them
// last to first, each with its own null check. 0x9C bytes.
class CCDTest {
public:
    ~CCDTest() {}

  CCDSkeleton mFirstSkeleton;
  CCDSkeleton mSecondSkeleton;
  CCDSkeleton mThirdSkeleton;
};

// An element of the scene's trigger list.
class ShapePairWTriggerFlag {
public:
  void* mpTriggerShape; // the trigger shape
  void* mpOtherShape; // the other shape
  int mStatus;   // the trigger status
};

#endif
