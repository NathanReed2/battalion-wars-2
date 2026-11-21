// A queue that sorts objects by a weight into buckets.
// Destroying it flushes the queue: the callback is called with every object, bucket by bucket. Used to
// have the units and destroyable objects near the camera handled in order.
// The buckets and the entries of the queue are slots of a pool that the constructor takes
// from the front; add() takes entries after the buckets and flushes the queue when the pool is full.
#ifndef GAME_CBUCKETSORTQUEUE_H
#define GAME_CBUCKETSORTQUEUE_H

#include "game/gtypes.h"

class cReflect;
class cBucketSortQueue;

extern cBucketSortQueue gBucketSortQueue;       // the storage of the one queue
extern u8 gBucketSortQueueInUse;                 // set while the queue is in use

// A slot of the pool: a bucket uses only mpNext (the head of its list), an entry all three
struct sQueueEntry {
  cReflect* mpObject;
  int mArg;
  sQueueEntry* mpNext;
};

class cBucketSortQueue {
public:
    cBucketSortQueue() { mpBuckets = 0; }                           // the static initialiser stores only this
    // (mode, callback, buckets, near, far): the weights between near and far fall into that many buckets
    cBucketSortQueue(int, void (*)(cReflect*, int), u32, f32, f32);
    ~cBucketSortQueue();                                            // flushes the queue; the deleting form frees the storage
    void add(cReflect*, f32, int);                              // (object, weight, arg)
    void takeBuckets();                                         // the buckets come from the pool front, cleared
    void flush(int);                                            // calls the callback for every entry; true: forget the buckets

    static void* operator new(unsigned long) {
        gBucketSortQueueInUse = 1;
        return &gBucketSortQueue;
    }
    static void operator delete(void*) {
        gBucketSortQueueInUse = 0;
    }

  f32 mScale;                  // buckets / (far' - near'): near' and far' are the range widened by 1 % at both ends
  f32 mOffset;                 // minus the lower end of the range
  void (*mpCallback)(cReflect*, int);  // calls it with (object, arg)
  sQueueEntry* mpBuckets;      // 0 until; cleared by the flush
  u32 mBucketCount;
  f32 mLastBucketF;            // buckets - 1 as a float (the upper clamp of add())
};

extern "C" {
bool bucketPoolAllocate();
void bucketPoolRelease();
}

#endif
