// The size-class pool (cSizeClassPool: the effect objects, GUI objects; three instances) and the bookkeeping of the heap blocks
// that heapAllocWithHeader hands out: every block is chained to the list of its memory frame, which is checked and shut down
// when the frame ends.
#include "game/cSizeClassPool.h"
#include "game/cMemTag.h"
#include "game/cPoolItem.h"
#include "game/cPoolList.h"
#include "game/sAllocHeader.h"

// What the frame list knows of a block's contents: a virtual destructor in slot 0
class sFrameObject {
public:
    virtual ~sFrameObject();
};

// The blocks made for one memory frame (heap), first to last
struct sMemFrame {
    sMemFrame() : mpFirst(0), mpLast(0) {}
    sAllocHeader* mpFirst;
    sAllocHeader* mpLast;
};
sMemFrame gMemoryFrames[3];
s32 gActiveCameraKind = -1;                   // the current camera base's mCameraKind (cCamera stores it)

extern "C" {
int printf(const char*, ...);
extern int gCurrentMemoryFrame;                                        // 1 or 2 while a level is being set up
}

// The ring pointers and nodes of a pool start out empty (inlined into the pool's constructor)
inline sPoolSlot::sPoolSlot() : mpElement(0) {
}

inline sPoolBucketNode::sPoolBucketNode() {
    mpNext = 0;
    mpPrev = 0;
    mpOwner = 0;
    mSize = 0;
}

cSizeClassPool::cSizeClassPool(cMemTag* tag, u32 poolId) {
    mpTag = tag;
    mPoolId = poolId;
    mTotal = 0;
    mCount = 0;
    reset();
}

void* cSizeClassPool::alloc(int size) {
    sPoolNode* node;
    int bucket = (size + 0x10) / 64;
    node = mFree[bucket].mpNext;
    if (node == &mFree[bucket]) {
        node = (sPoolNode*)heapAllocWithHeader(mpTag->mValue, (bucket + 1) * 64, mPoolId);
        if (node) {
            node->mpNext = 0;
            node->mpPrev = 0;
            node->mpOwner = this;
            node->mSize = size + 0x10;
        }
        mTotal++;
    } else {
        sPoolRing::unlink(node);
    }
    sPoolRing::linkFront(&mUsed[bucket], node);
    node->mSize = size + 0x10;
    void* element = node + 1;
    mpBegin[bucket].mpElement = element;
    mCount++;
    return element;
}

void cSizeClassPool::free(void* element) {
    sPoolNode* usedRing;
    if (element) {
        sPoolNode* node = (sPoolNode*)element - 1;
        int bucket = (int)node->mSize / 64;
        sPoolRing::unlink(node);
        sPoolRing::linkFront(&mFree[bucket], node);
        mCount--;
        usedRing = &mUsed[bucket];
        sPoolNode* first = usedRing->mpNext;
        if (first == usedRing) {
            mpBegin[bucket].mpElement = usedRing + 1;
        } else {
            mpBegin[bucket].mpElement = first + 1;
        }
    }
}

// the visitor over one size class's used ring
static inline void visitRange(cPoolItem* it, cPoolItem* end, cPoolVisitor* visitor) {
    while (it != end) {
        it->acceptVisitor(visitor);
        it = (cPoolItem*)(sPoolRing::nodeOf(it)->mpNext + 1);
    }
}

void cSizeClassPool::forEach(cPoolVisitor* visitor) {
    for (int i = 0; i < 64; i++) {
        visitRange((cPoolItem*)mpBegin[i].mpElement, (cPoolItem*)mpEnd[i].mpElement, visitor);
    }
}

void cSizeClassPool::deleteAll() {
    for (int i = 0; i < 64; i++) {
        while (mpBegin[i].mpElement != mpEnd[i].mpElement) {
            cPoolItem* element = (cPoolItem*)mpBegin[i].mpElement;
            delete element;
        }
    }
}

u32 cSizeClassPool::getUsed() {
    return mCount;
}

u32 cSizeClassPool::getFree() {
    return mTotal - mCount;
}

// the elements have no common size
u32 cSizeClassPool::getElementSize() {
    return 0;
}

void cSizeClassPool::reset() {
    mTotal = 0;
    mCount = 0;
    for (int i = 0; i < 64; i++) {
        resetBucket(i);
    }
}

void cSizeClassPool::resetBucket(int bucket) {
    mFree[bucket].mpNext = &mFree[bucket];
    mFree[bucket].mpPrev = &mFree[bucket];
    sPoolNode* usedRing = &mUsed[bucket];
    usedRing->mpNext = usedRing;
    usedRing->mpPrev = usedRing;
    mpBegin[bucket].mpElement = usedRing + 1;
    mpEnd[bucket].mpElement = usedRing + 1;
}

// Slots 7 and 8 of the vtable: empty
inline void cSizeClassPool::push(void*) {
}

inline void cSizeClassPool::remove(void*) {
}

void cSizeClassPool::swapAdjacent(void*, void*) {
}

// The place of a walk along a frame's blocks.
struct sBlockCursor {
    sAllocHeader* mpBlock;
};

// the end of memory frame n: every block still on its list is checked, and the objects in them still alive
// are destroyed; then the list is empty
void shutdownMemoryFrame(int frame) {
    sBlockCursor cursor = { gMemoryFrames[frame].mpFirst };
    if (gCurrentMemoryFrame != frame) {
        printf("**SERIOUS ERROR**: Memory frames different during pool shutdown %d/%d", frame, gCurrentMemoryFrame);
    }
    for (; cursor.mpBlock != 0; cursor.mpBlock = cursor.mpBlock->mpNext) {
        sAllocHeader* block = cursor.mpBlock;
        if (block->mGuard != 0x1734A8BF) {
            printf("**SERIOUS ERROR**: Pool header corrupted at: %08x\n", block);
        }
        if (frame != block->mHeap) {
            printf("**SERIOUS ERROR**: Pool header - frame mismatch: %08x\n", block);
        }
        if (block->mConstructed == 1 && block->mReleased != 1) {
            sFrameObject* object = (sFrameObject*)(block + 1);
            printf("shutting down allocated object at (%08x) in memory frame %d...\n", object, frame);
            object->~sFrameObject();
            block->mReleased = 1;
        }
    }
    gMemoryFrames[frame].mpFirst = 0;
    gMemoryFrames[frame].mpLast = 0;
}

void sAllocHeader::init(u32 size, u32 heap) {
    mHeap = heap;
    mSize = size;
    mReleased = 0;
    mConstructed = 0;
    mReserved = 0;
    mpNext = 0;
    mGuard = 0x1734A8BF;
    if (gMemoryFrames[heap].mpFirst == 0) {
        gMemoryFrames[heap].mpFirst = this;
    }
    if (gMemoryFrames[heap].mpLast != 0) {
        gMemoryFrames[heap].mpLast->mpNext = this;
    }
    gMemoryFrames[heap].mpLast = this;
}
