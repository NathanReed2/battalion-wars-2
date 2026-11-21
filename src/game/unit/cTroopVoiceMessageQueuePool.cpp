// The pool of the troop voice messages.
#include "game/cUnitCarrier.h"
#include "game/cCharacterMovementController.h"
#include "game/cTroopVoiceMessageQueuePool.h"
cTroopVoiceMessageQueuePool* gTroopVoiceMessageQueuePool;  // created at the end of a level load
#include "game/cWorldFreeListSizeLoader.h"
#include "game/net/cLevelSettingsView.h"
#include "game/sHeapArena.h"

extern "C" {
// the pool slot's constructor cTroopVoiceMessageQueueItem(int) (cUnitCarrier), called on the slot as it is
cTroopVoiceMessageQueueItem* __ct__27cTroopVoiceMessageQueueItemFi(cTroopVoiceMessageQueueItem* item, int arg);
}

// ---- the fixed pool list of ----

// slot size rounded as the pool of the level does it
static inline u32 slotStride(u32 size, u32 alignment) {
    return (size + alignment) & ~alignment;
}

// The pool size of the level
static inline sWorldFreeListSizes* sizesOf(cLevelSettingsView* level) {
    return level->mpFreelistSettings;
}

// the pool's nodes made up front, as cHUDUnitSelector's createPool (the heap a parameter)
static inline void createPoolS3(cFixedPoolListBase& list, int count, u32 size, cMemTag heap) {
    list.mAlignment = 0x10;
    list.mElementSize = slotStride(sizeof(sPoolNode) + size, list.mAlignment);
    u32 bytes = count * list.mElementSize;
    heapAlignTop(list.mAlignment, heap.mValue, 10);
    list.mpNodes = (sPoolNode*)operator new[](bytes, heap, 0);
    char* block = (char*)list.mpNodes;
    int i;
    sPoolNode* node = 0;
    i = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            u32 stride = list.mElementSize;
            node->mpNext = (sPoolNode*)(block + stride);
            node->mpPrev = (sPoolNode*)(block - stride);
            node->mpOwner = &list;
            node->mSize = size;
        }
        i++;
        block += list.getElementSize();
    }
    sPoolNode* first = list.mpNodes;
    sPoolNode* freeRing = &list.mRing.mFree;
    list.mRing.mFree.mpPrev = node;
    list.mRing.mFree.mpNext = first;
    first->mpPrev = freeRing;
    list.mRing.mFree.mpPrev->mpNext = freeRing;
    list.mRing.mUsed.mpNext = &list.mRing.mUsed;
    list.mRing.mUsed.mpPrev = &list.mRing.mUsed;
    list.mRing.mpBegin = freeRing;
    list.mRing.mpEnd = freeRing;
    list.mTotal = count;
    list.mCount = 0;
}

inline cTroopVoiceMessageQueueItemList::~cTroopVoiceMessageQueueItemList() {
    if (mpNodes) {
        deleteAll();
    }
}

// the pool set up as cFixedPoolListBase::create in cPageManager does it (createPoolS3: node cleared before the counter)
cTroopVoiceMessageQueuePool::cTroopVoiceMessageQueuePool() {
    mPool.mRing.mpBegin = 0;
    mPool.mRing.mpEnd = 0;
    mPool.mRing.mUsed.mpNext = 0;
    mPool.mRing.mUsed.mpPrev = 0;
    mPool.mRing.mUsed.mpOwner = 0;
    mPool.mRing.mUsed.mSize = 0;
    mPool.mRing.mFree.mpNext = 0;
    mPool.mRing.mFree.mpPrev = 0;
    mPool.mRing.mFree.mpOwner = 0;
    mPool.mRing.mFree.mSize = 0;
    mPool.mpNodes = 0;                                  // set below
    mPool.mTotal = 0;
    mPool.mCount = 0;
    if (gLevelSettings && sizesOf(gLevelSettings)) {
        mSlotCount = sizesOf(gLevelSettings)->numMaxTroopVoiceMessageQueueItems;
        cMemTag heap;
        heap.mValue = ((sAllocHeader*)this)[-1].mHeap;
        createPoolS3(mPool, mSlotCount, sizeof(cTroopVoiceMessageQueueItem), heap);
    }
}

void cTroopVoiceMessageQueueItemList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cTroopVoiceMessageQueueItem* element = (cTroopVoiceMessageQueueItem*)mRing.mpBegin;
        delete element;
    }
}

u32 cTroopVoiceMessageQueueItemList::getElementSize() {
    return mElementSize;
}

cTroopVoiceMessageQueuePool::~cTroopVoiceMessageQueuePool() {
}

// made once per level load, after the resources are cleared
void cTroopVoiceMessageQueuePool::create() {
    gTroopVoiceMessageQueuePool = new cTroopVoiceMessageQueuePool;
}

void cTroopVoiceMessageQueuePool::destroy() {
    if (gTroopVoiceMessageQueuePool) {
        delete gTroopVoiceMessageQueuePool;
        gTroopVoiceMessageQueuePool = 0;
    }
}

// the pool is used through the interface of the grow lists, whose alloc takes the size of the element
cTroopVoiceMessageQueueItem* cTroopVoiceMessageQueuePool::spawn(int arg) {
    cTroopVoiceMessageQueueItem* item = (cTroopVoiceMessageQueueItem*)((cGrowPoolListBase*)&mPool)->alloc(0x10);
    if (item) {
        item = __ct__27cTroopVoiceMessageQueueItemFi(item, arg);
    }
    return item;
}

void cTroopVoiceMessageQueuePool::release(cTroopVoiceMessageQueueItem* item) {
    item->mpNext = 0;
    item->mMessageId = 0x30;
    item->mExpireTime = 0.0f;
    delete item;
}

template class cFixedPoolList<cTroopVoiceMessageQueueItem>;
