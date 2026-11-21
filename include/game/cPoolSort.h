// Bucket sort of a grow pool list by the elements' sort key: the elements leave the list, go into 256
// buckets between the smallest and the largest key, and are pushed back from the largest bucket down.
#ifndef GAME_CPOOLSORT_H
#define GAME_CPOOLSORT_H

#include "game/cGrowPoolList.h"

struct sSortBuckets {
    sSortBuckets() : mReady(0) {}

    void clear() {
        for (int i = 0; i < 256; i++) {
            mBucket[i] = 0;
        }
    }

    void setRange(u32 minKey, u32 maxKey) {
        mMax = maxKey;
        mMin = minKey;
        mStep = ((maxKey - minKey + 0xFF) >> 8) & 0xFFFFFE;
        mReady = 1;
    }

    sPoolNode* bucketAt(u32 index) const { return mBucket[index]; }

  sPoolNode* mBucket[256];
  u32 mMax;
  u32 mMin;
  u32 mStep;
  int mReady;
};

// The bucket index of a key offset: clamped to 0..255.
inline u32 clampBucket(u32 value) {
    u32 capped = value < 255 ? value : 255;
    return capped > 0 ? capped : 0;
}

// The element at it; it moves on to the next one.
template <class T>
inline T* poolStep(T*& it) {
    T* cur = it;
    it = (T*)(sPoolRing::nodeOf(cur)->mpNext + 1);
    return cur;
}

// The sort, written out in each list's sort() (SORT_BY_KEY(T, this)).
#define SORT_BY_KEY(T, LIST)                                                                                           \
    T* cur;                                                                                                            \
    sSortBuckets buckets;                                                                                              \
    T* end;                                                                                                            \
    T* it = (T*)(LIST)->mRing.mpBegin;                                                                                 \
    end = (T*)(LIST)->mRing.mpEnd;                                                                                     \
    if (!(LIST)->isEmpty()) {                                                                                          \
        u32 maxKey = 0;                                                                                                \
        u32 minKey = 0xFFFFFFFF;                                                                                       \
        do {                                                                                                           \
            cur = poolStep(it);                                                                                        \
            cur->updateSortKey();                                                                                              \
            u32 key = cur->getSortKey();                                                                               \
            if (key < minKey) {                                                                                        \
                minKey = key;                                                                                          \
            }                                                                                                          \
            if (key > maxKey) {                                                                                        \
                maxKey = key;                                                                                          \
            }                                                                                                          \
        } while (it != end);                                                                                           \
        buckets.clear();                                                                                               \
        buckets.mMax = maxKey;                                                                                         \
        sPoolNode** bucket = buckets.mBucket;                                                                          \
        T* next = (T*)(LIST)->mRing.mpBegin;                                                                           \
        buckets.setRange(minKey, maxKey);                                                                              \
        do {                                                                                                           \
            T* following = (T*)(sPoolRing::nodeOf(next)->mpNext + 1);                                                  \
            cur = next;                                                                                                \
            next = following;                                                                                          \
            (LIST)->remove(cur);                                                                                       \
            u32 key = cur->getSortKey();                                                                               \
            u32 index = clampBucket((key - buckets.mMin) / buckets.mStep);                                             \
            sPoolNode* walk = bucket[index];                                                                           \
            sPoolNode* smaller = 0;                                                                                    \
            sPoolNode* larger = 0;                                                                                     \
            while (walk) {                                                                                             \
                T* other = (T*)(walk + 1);                                                                             \
                if (other->getSortKey() > key) {                                                                       \
                    larger = walk;                                                                                     \
                }                                                                                                      \
                if (other->getSortKey() <= key) {                                                                      \
                    smaller = walk;                                                                                    \
                    walk = 0;                                                                                          \
                } else {                                                                                               \
                    walk = walk->mpNext;                                                                               \
                }                                                                                                      \
            }                                                                                                          \
            sPoolNode* node = sPoolRing::nodeOf(cur);                                                                  \
            if (smaller) {                                                                                             \
                smaller->mpPrev = node;                                                                                \
                node->mpNext = smaller;                                                                                \
            } else {                                                                                                   \
                node->mpNext = 0;                                                                                      \
            }                                                                                                          \
            if (larger) {                                                                                              \
                larger->mpNext = node;                                                                                 \
                node->mpPrev = larger;                                                                                 \
            } else {                                                                                                   \
                node->mpPrev = 0;                                                                                      \
                bucket[index] = node;                                                                                  \
            }                                                                                                          \
        } while (next != end);                                                                                         \
        for (int i = 255; i >= 0; i--) {                                                                               \
            sPoolNode* walk = buckets.bucketAt(i);                                                                     \
            while (walk) {                                                                                             \
                T* element = (T*)(walk + 1);                                                                           \
                walk = walk->mpNext;                                                                                   \
                (LIST)->push(element);                                                                                 \
            }                                                                                                          \
        }                                                                                                              \
    }

#endif
