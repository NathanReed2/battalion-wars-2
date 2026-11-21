// The resource directory: three hash tables of loaded resources by name.
#ifndef GAME_CRESOURCEMANAGER_H
#define GAME_CRESOURCEMANAGER_H

#include "game/cFxString8.h"
#include "game/cMemTag.h"
#include "game/net/placement_new.h"
#include "game/cCircularListHead.h"

// One entry of a table: the resource and its name, in a bucket's doubly linked list.
struct cResourceNode {
    cResourceNode() {
        mNext = 0;
        mPrev = 0;
    }

  void* mValue;
  cFxString8 mName;
  cResourceNode* mNext;
  cResourceNode* mPrev;
};

// A bucket is the head of a circular list: its first/last words stand in for the sentinel node
// (an empty bucket points both at that sentinel). The three tables use three bucket types.
#define RESOURCE_BUCKET_CLASS(name)                                     struct name {                                                           name() {                                                                mFirst = (cResourceNode*)((char*)this - 8);                         mLast = mFirst;                                                 }  cResourceNode* mFirst;  cResourceNode* mLast;                                }

RESOURCE_BUCKET_CLASS(cNodeHierarchyBucket);     // table 1
RESOURCE_BUCKET_CLASS(cAnimationBucket);     // table 2
RESOURCE_BUCKET_CLASS(cSpareResourceBucket);     // table 3

// cCircularListHead (cCircularListHead.h) is the base destructor of cObjectList.

// Constructs a bucket in place.
template <class T>
void constructBucket(T* place);

extern "C" long labs(long hash);
extern cMemTag gResourceTag;     // the resource tag

template <class Bucket>
struct cResourceTable {
    cResourceTable() {
        mCount = 0;
        mIterBucket = 0;
        mIterNode = 0;
        mBucketCount = 0;
        reserve(0x400);
    }

    // Hash of a name (37 * h + c), made positive.
    static int hashOf(const cFxString8& name) {
        int h = 0;
        u32 length = name.length();
        const char* chars = name.chars();
        for (; length--; ++chars) {
            h *= 37;
            h += *chars;
        }
        if (h < 0) h = -h;
        return h;
    }

    static int keyHash(const cFxString8& name) {
        return hashOf(name);
    }

    // Bucket of a name: its hash through labs, modulo the bucket count.
    static int bucketIndex(const cFxString8& name) {
        return labs(keyHash(name)) % 0x400;
    }

    // The bucket storage seen as buckets.
    Bucket* buckets() { return (Bucket*)((u8*)this + offsetof(cResourceTable, mBucketStorage)); }
    Bucket* bucketAt(int index) { return &buckets()[index]; }

    // Sets the number of buckets, constructing the new ones.
    void reserve(int count) {
        cResourceTable* self = this;
        if (self->mBucketCount > count) {
            self->mBucketCount = count;
            return;
        }
        Bucket* buckets = (Bucket*)self->mBucketStorage;
        for (int i = 0; i < count; ++i) {
            constructBucket(&buckets[i]);
        }
        self->mBucketCount = count;
    }

    // Files the value under its name at the front of its bucket.
    void add(void* value, const cFxString8& name) {
        cResourceNode* node = new (gResourceTag, 0) cResourceNode;
        node->mValue = value;
        node->mName = name;
        int index = bucketIndex(node->mName);
        Bucket* bucket = bucketAt(index);
        cResourceNode* first = node->mNext = bucket->mFirst;
        node->mPrev = (cResourceNode*)((char*)bucket - 8);
        bucket->mFirst = node;
        first->mPrev = node;
        ++mCount;
    }

    static cResourceNode* firstIn(Bucket* base, int index) {
        Bucket* bucket = &base[index];
        cResourceNode* node = bucket->mFirst;
        if ((char*)node + 8 == (char*)bucket) {
            node = 0;
        }
        return node;
    }

    // The node of the name, or 0.
    cResourceNode* find(const cFxString8& name) {
        int index = bucketIndex(name);
        Bucket* bucket = bucketAt(index);
        cResourceNode* node = firstIn(buckets(), index);
        while (node) {
            if (name.equals(node->mName)) {
                return node;
            }
            node = node->mNext;
            if ((char*)node + 8 == (char*)bucket) {
                node = 0;
            }
        }
        return 0;
    }

    // Iteration over all nodes, bucket by bucket (the position is kept in mIterBucket and mIterNode).
    cResourceNode* current() const { return mIterNode; }

    cResourceNode* begin() {
        Bucket* base = buckets();
        mIterBucket = 0;
        cResourceNode* first = base[mIterBucket].mFirst;
        mIterNode = ((char*)first + 8 == (char*)&base[mIterBucket]) ? 0 : first;
        while (!mIterNode && mIterBucket < 0x3FF) {
            ++mIterBucket;
            cResourceNode* node = base[mIterBucket].mFirst;
            if ((char*)node + 8 == (char*)&base[mIterBucket]) {
                node = 0;
            }
            mIterNode = node;
        }
        return current();
    }

    cResourceNode* next(cResourceNode* node) {
        cResourceNode* following = node->mNext;
        if ((char*)following + 8 == (char*)&buckets()[mIterBucket]) {
            following = 0;
        }
        if (!following) {
            if (node != mIterNode) {
                mIterBucket = labs(hashOf(node->mName));
            }
            if (mIterBucket == 0x3FF) {
                return 0;
            }
            do {
                ++mIterBucket;
                following = firstIn(buckets(), mIterBucket);
                mIterNode = following;
            } while (!following && mIterBucket < 0x3FF);
            return following;
        }
        mIterNode = following;
        return following;
    }

  int mCount;
  int mIterBucket;
  cResourceNode* mIterNode;
  u32 pad_0C;
  int mBucketCount;
  u32 pad_14;
  u8 mBucketStorage[0x4000];             // room for 0x800 buckets; the first 0x400 are constructed
};

class cResourceManager {
public:
    cResourceManager();
    static cResourceManager* get();
    void addNodeHierarchy(void* value, cFxString8 name);
    void addAnimation(void* value, cFxString8 name);
    void* findNodeHierarchy(const cFxString8& name);
    void* findAnimation(const cFxString8& name);
    void* findSample(const cFxString8& name);
    void* findTexture(const cFxString8& name);
    void* findEffect(const cFxString8& name);
    void clear();
    static cResourceManager* sInstance;

  cResourceTable<cNodeHierarchyBucket> mNodeHierarchies;
  cResourceTable<cAnimationBucket> mAnimations;
  cResourceTable<cSpareResourceBucket> mTable3;
};

#endif
