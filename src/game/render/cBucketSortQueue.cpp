// The 0x2000-byte pool of 12-byte slots and the queue that sorts
// objects by a weight into buckets taken from it (cBucketSortQueue).
#include "game/cBucketSortQueue.h"
#include "game/engine_unit_calls.h"
#include "game/sHeapArena.h"
#include "game/vec_ops.h"

extern "C" {
void* memset(void* dst, int value, unsigned long size);
}

static sQueueEntry* sPoolBase;
static sQueueEntry* sPoolEnd;
static sQueueEntry* sPoolCursor;    // the next free slot
static int sBucketPoolEntryCount;            // set to 0x200 by the pool's set-up; not read by this unit
u8 gBucketSortQueueInUse;

extern "C" {

bool bucketPoolAllocate() {
    sBucketPoolEntryCount = 0x200;
    sPoolBase = (sQueueEntry*)heapAlloc(0x2000, 0, 10);
    sPoolEnd = (sQueueEntry*)((u8*)sPoolBase + 0x2000);
    return sPoolBase != 0;
}

void bucketPoolRelease() {
    heapReleaseNoop(sPoolBase, 0x2000, 0, 10);
}

sQueueEntry* bucketPoolTakeSlots(int count) {
    sPoolCursor = sPoolBase + count;
    return sPoolBase;
}

}

void cBucketSortQueue::takeBuckets() {
    mpBuckets = bucketPoolTakeSlots(mBucketCount);
    memset(mpBuckets, 0, mBucketCount * sizeof(sQueueEntry));
}

cBucketSortQueue::cBucketSortQueue(int mode, void (*callback)(cReflect*, int), u32 count, f32 nearEnd, f32 farEnd) {
    f32 swap;
    f32 margin = 0.01f * (farEnd - nearEnd);
    mpCallback = callback;
    f32 high;
    f32 low = nearEnd - margin;
    high = farEnd + margin;
    switch (mode) {
    case 0:
        break;
    case 1:
        swap = low;
        low = high;
        high = swap;
        break;
    }
    mBucketCount = count;
    f32 last = (f32)(count - 1);
    mOffset = -low;
    f32 countF = (f32)count;
    mScale = countF / (high - low);
    mLastBucketF = last;
    takeBuckets();
}

void cBucketSortQueue::flush(int forget) {
    int n;
    sQueueEntry* bucket = mpBuckets;
    if (bucket) {
        n = mBucketCount;
        for (; n-- != 0; bucket++) {
            sQueueEntry* entry = bucket->mpNext;
            while (entry) {
                sQueueEntry* next = entry->mpNext;
                mpCallback(entry->mpObject, entry->mArg);
                entry = next;
            }
        }
        if (forget) {
            mpBuckets = 0;
        }
    }
}

cBucketSortQueue::~cBucketSortQueue() {
    flush(1);
}

// takes the next slot of the pool, 0 when it is full
static inline sQueueEntry* takeEntry() {
    sQueueEntry* entry = sPoolCursor;
    sQueueEntry* next = entry + 1;
    if (next > sPoolEnd) {
        return 0;
    }
    sPoolCursor = next;
    return entry;
}

// the bucket clamp as clampByOd with the 0.0 literal
void cBucketSortQueue::add(cReflect* object, f32 weight, int arg) {
    f32 x = mScale * (weight + mOffset);
    u16 index = (u16)clampByOd(x, 0.0f, mLastBucketF);
    for (;;) {
        sQueueEntry* entry = takeEntry();
        if (entry) {
            entry->mpObject = object;
            entry->mArg = arg;
            entry->mpNext = mpBuckets[index].mpNext;
            mpBuckets[index].mpNext = entry;
            break;
        }
        flush(1);
        takeBuckets();
    }
}

cBucketSortQueue gBucketSortQueue;      // with the destructor chain node: the static initialiser
