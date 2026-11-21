// The register of the cursor's pages (cPageManager) and the page sources the controller cursor builds its
// pages with. A page is a ring of entries, one per unit its source takes, sorted by the source.
#define CPAGEMANAGER_LATE_DTORS
#include "game/cUpdateVisitor.h"
#include "game/cUpdateHandle.h"
#include "game/cUncarriedPageSource.h"
#include "game/cPlayerCarrierPageSource.h"
#include "game/cArmyPageSource.h"
#include "game/cUnitTypePageSource.h"
#include "game/cPage.h"
#include "game/net/cPageManager.h"
#include "game/cPoolList.h"
#include "game/cPageItem.h"
#include "game/cPageSource.h"
#include "game/cMemTag.h"
#include "game/cPoolItem.h"
#include "game/cReflectionManager.h"
#include "game/cObjectHeader.h"
#include "game/cObjectId.h"
#include "game/cUnitCarrier.h"
#include "game/cCapturePoint.h"
#include "game/cUpdateHandle.h"
#include "game/cHandleOwner.h"
#include "game/cUpdateVisitor.h"
#include "game/cWorldObject.h"
#include "game/net/cObjectPoolList.h"
#include "game/sHeapArena.h"

extern "C" {
int unitFindFirstActionAnswer(cPageItem* item, int, int);
int unitHasBuildingGroupType(cPageItem* item);
}

extern cMemTag gGameTag;
extern s32 gNoObject[2];                                // word 0 is the "no object" id

// cSKUSpecificData::onLevelLoaded (empty)
extern "C" void onLevelLoaded__16cSKUSpecificDataFv() {
}

// ---- the lists ----

inline cPageEntryFixedPoolList::cPageEntryFixedPoolList() {
    clear();
}

inline cPageFixedPoolList::cPageFixedPoolList() {
    clear();
}

// slot size rounded as the pools of the game do it
static inline u32 slotStride(u32 size, u32 alignment) {
    return (size + alignment) & ~alignment;
}

inline void cFixedPoolListBase::create(int count, u32 size) {
    mAlignment = 0x10;
    mElementSize = slotStride(sizeof(sPoolNode) + size, mAlignment);
    u32 bytes = count * mElementSize;
    heapAlignTop(mAlignment, gGameTag.mValue, 10);
    char* block = (char*)operator new[](bytes, gGameTag, 0);
    mpNodes = (sPoolNode*)block;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            u32 stride = mElementSize;
            node->mpNext = (sPoolNode*)(block + stride);
            node->mpPrev = (sPoolNode*)(block - stride);
            node->mpOwner = this;
            node->mSize = size;
        }
        i++;
        block += getElementSize();
    }
    sPoolNode* first = mpNodes;
    sPoolNode* freeRing = &mRing.mFree;
    mRing.mFree.mpPrev = node;
    mRing.mFree.mpNext = first;
    first->mpPrev = freeRing;
    mRing.mFree.mpPrev->mpNext = freeRing;
    mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mUsed.mpPrev = &mRing.mUsed;
    mRing.mpBegin = freeRing;
    mRing.mpEnd = freeRing;
    mTotal = count;
    mCount = 0;
}

// A new element comes from the list the placement names.
inline void* operator new(unsigned long size, cFixedPoolListBase& list) {
    return list.alloc(size);
}

// ---- pages and entries ----

inline sPageEntry::sPageEntry(cPageItem* item) : mpItem(item), mSortKey(0) {
}

inline cPageEntryRing::cPageEntryRing() {
    mUsed.mpOwner = 0;
    mUsed.mSize = 0;
    mUsed.mpNext = &mUsed;
    mUsed.mpPrev = &mUsed;
    sPageEntry* end = (sPageEntry*)(&mUsed + 1);
    mpFirst = end;
    mpEnd = end;
    mEntryCount = 0;
    mRefCount = 0;
}

inline cPage::cPage() {
}

static inline sPageEntry* nextEntry(sPageEntry* entry) {
    return (sPageEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1);
}

cPageManager::cPageManager() {
    mPages.create(32, sizeof(cPage));
    mSpare.create(400, sizeof(sPageEntry));
    mItems.create(300, sizeof(sPageEntry));
}

void cPageManager::collect() {
    releaseUnused();
}

void cPageManager::releaseUnused() {
    cPage* page = (cPage*)mPages.mRing.mpBegin;
    while (page != (cPage*)mPages.mRing.mpEnd) {
        cPage* next = (cPage*)(sPoolRing::nodeOf(page)->mpNext + 1);
        if (page->mSecondary.mRefCount == 0) {
            destroyPage(page);
        }
        page = next;
    }
}

// the entries go back to the spare list, then the page to its own
void cPageManager::destroyPage(cPage* page) {
    cPageEntryRing& entries = page->mSecondary;
    while (!entries.isEmpty()) {
        sPageEntry* entry = page->mSecondary.mpFirst;
        page->mSecondary.remove(entry);
        mSpare.push(entry);
        delete entry;
    }
    delete page;
}

void cPageManager::addItem(cPageItem* item) {
    new (mItems) sPageEntry(item);
}

void cPageManager::removeItem(cPageItem* item) {
    sPageEntry* entry = (sPageEntry*)mItems.mRing.mpBegin;
    sPageEntry* end = (sPageEntry*)mItems.mRing.mpEnd;
    while (entry != end) {
        if (entry->mpItem == item) {
            delete entry;
            return;
        }
        entry = nextEntry(entry);
    }
}

void cPageManager::shutdown() {
    while (mPages.mRing.mpBegin != mPages.mRing.mpEnd) {
        destroyPage((cPage*)mPages.mRing.mpBegin);
    }
    mSpare.deleteAll();
    mItems.deleteAll();
}

cPageRef cPageManager::createPage(cPageSource* source, cPageRef* parent) {
    cPage* page = new (mPages) cPage;
    if (page == 0) {
        return cPageRef();
    }
    sPageEntry* entry;
    sPageEntry* end;
    if (parent == 0) {
        entry = (sPageEntry*)mItems.mRing.mpBegin;
        end = (sPageEntry*)mItems.mRing.mpEnd;
    } else {
        entry = parent->mp->mSecondary.mpFirst;
        end = parent->mp->mSecondary.mpEnd;
    }
    source->prepare();
    while (entry != end) {
        cPageItem* item = entry->mpItem;
        if (source->accepts(item)) {
            sPageEntry* pageEntry = new (mSpare) sPageEntry(item);
            mSpare.remove(pageEntry);
            page->mSecondary.push(pageEntry);
        }
        entry = nextEntry(entry);
    }
    sortPage(&page->mSecondary, source);
    return cPageRef(page);
}

// bubble sort of the page's entries by the source's order
void cPageManager::sortPage(cPageEntryRing* page, cPageSource* source) {
    if (page->getUsed() >= 2) {
        sPageEntry* a;
        sPageEntry* b;
        int n;
        int swapped;
        do {
            a = page->mpFirst;
            b = nextEntry(a);
            swapped = 0;
            n = page->getUsed() - 1;
            while (n > 0) {
                if (!source->isInOrder(a->mpItem, b->mpItem)) {
                    page->swapAdjacent(a, b);
                    sPageEntry* t = a;
                    a = b;
                    b = t;
                    swapped++;
                }
                a = nextEntry(a);
                b = nextEntry(b);
                n--;
            }
        } while (swapped != 0);
    }
}

inline cPoolItem::~cPoolItem() {
}

void cPoolItem::updateSortKey() {
}

// cSizeClassPool::remove / push (slots 8 and 7, empty inlines)
extern "C" void remove__14cSizeClassPoolFPv() {
}

extern "C" void push__14cSizeClassPoolFPv() {
}

// ---- the ring of a page ----

inline cPageEntryRing::~cPageEntryRing() {
}

void cPageEntryRing::remove(void* element) {
    free(element);
}

void cPageEntryRing::free(void* element) {
    if (element) {
        sPoolNode* node = sPoolRing::nodeOf(element);
        sPoolRing::unlink(node);
        node->mpNext = 0;
        node->mpPrev = 0;
        mEntryCount--;
        if (mUsed.mpNext == &mUsed) {
            mpFirst = (sPageEntry*)(&mUsed + 1);
        } else {
            mpFirst = (sPageEntry*)(mUsed.mpNext + 1);
        }
    }
}

void cPageEntryRing::push(void* element) {
    sPoolNode* node = sPoolRing::nodeOf(element);
    sPoolRing::linkFront(&mUsed, node);
    mpFirst = (sPageEntry*)element;
    mEntryCount++;
}

void cPageEntryRing::swapAdjacent(void* first, void* second) {
    if (mpFirst == first) {
        mpFirst = (sPageEntry*)second;
    } else if (mpEnd == second) {
        mpEnd = (sPageEntry*)first;
    }
    sPoolNode* a = sPoolRing::nodeOf(first);
    sPoolNode* b = sPoolRing::nodeOf(second);
    a->mpPrev->mpNext = b;
    b->mpNext->mpPrev = a;
    a->mpNext = b->mpNext;
    b->mpPrev = a->mpPrev;
    a->mpPrev = b;
    b->mpNext = a;
}

void* cPageEntryRing::alloc(int) {
    return 0;
}

void cPageEntryRing::forEach(cPoolVisitor* visitor) {
    sPageEntry* end;
    sPageEntry* it;
    it = mpFirst;
    end = mpEnd;
    if (!isEmpty()) {
        do {
            sPageEntry* cur = it;
            it = nextEntry(cur);
            cur->acceptVisitor(visitor);
        } while (it != end);
    }
}

u32 cPageEntryRing::getFree() {
    return 0;
}

void cPageEntryRing::deleteAll() {
    while (mpFirst != mpEnd) {
        delete mpFirst;
    }
}

u32 cPageEntryRing::getElementSize() {
    return 0;
}

// ---- the page sources ----

// The object registered under an id kept as a plain number.
static inline cReflect* findObject(s32 value) {
    cObjectId id;
    id.mValue = value;
    cObjectHeader* header = cReflectionManager::get().findObject(id);
    return header ? static_cast<cReflect*>(header) : 0;
}

// The unit that carries an item (what its container id names).
static inline cUnitCarrier* carrierOf(cPageItem* item) {
    return static_cast<cUnitCarrier*>(findObject(item->mContainerId));
}

// the sources of two of the cursor's slots
int cUncarriedPageSource::accepts(cPageItem* item) {
    if (item->mFlags2E8 & 1) {
        return findObject(item->mContainerId)->isKindOf(&cCapturePoint::sClass);
    }
    return 1;
}

int cUncarriedPageSource::isInOrder(cPageItem*, cPageItem*) {
    return 1;
}

int cPlayerCarrierPageSource::accepts(cPageItem* item) {
    if (!(item->mFlags2E8 & 1)) {
        return 0;
    }
    return carrierOf(item)->mpPlayer != 0;
}

int cPlayerCarrierPageSource::isInOrder(cPageItem*, cPageItem*) {
    return 1;
}

void cArmyPageSource::prepare() {
}

int cArmyPageSource::accepts(cPageItem* item) {
    int result = 0;
    if (!unitHasBuildingGroupType(item) && (item->mFlags2E8 & 7) != 1 && mArmy == item->mArmy) {
        result = 1;
    }
    return result;
}

int cArmyPageSource::isInOrder(cPageItem*, cPageItem*) {
    return 1;
}

cUnitTypePageSource::cUnitTypePageSource() {
    mValue = 0;
    mId = -1;
}

void cUnitTypePageSource::set(int id, void* value) {
    mId = id;
    mValue = value;
}

void cUnitTypePageSource::clear() {
    set(-1, 0);
}

int cUnitTypePageSource::accepts(cPageItem* item) {
    if (item->mContainerId != gNoObject[0]) {
        if ((cPageItem*)carrierOf(item)->mpPlayerPassenger == item) {
            return 0;
        }
    }
    int result = 0;
    if (item->getInfo()->mUnitSprite == mValue && (item->mFlags2E8 & 7) != 1) {
        result = 1;
    }
    return result;
}

int cUnitTypePageSource::isInOrder(cPageItem* a, cPageItem* b) {
    int keyA = unitFindFirstActionAnswer(a, 0, 1);
    int keyB = unitFindFirstActionAnswer(b, 0, 1);
    if (keyA != keyB) {
        return keyA > keyB;
    }
    f32 tieA = a->mPlayerDistanceSq;
    f32 tieB = b->mPlayerDistanceSq;
    return tieA >= tieB;
}

// ---- the handle of a world object's base ----

// The handles come from gUpdateHandlePoolList.
inline void* operator new(unsigned long size, cObjectPoolList& list) {
    return list.alloc(size);
}

inline cUpdateHandle::cUpdateHandle(cUpdatable* part) {
    mpOwner = part;
}

cHandleOwner::~cHandleOwner() {
    if (mpOwner) {
        delete (cSortedHandleBase*)mpOwner;
    }
}

cUpdateHandle::~cUpdateHandle() {
}

void cHandleOwner::setHandle(int on) {
    if (on) {
        mpOwner = new (gUpdateHandlePoolList) cUpdateHandle(this);
    } else if (mpOwner) {
        delete (cSortedHandleBase*)mpOwner;
    }
}

// ---- the visitor (cUpdateVisitor) ----

// the parts are world objects
void cUpdateVisitor::visit(void* part) {
    static_cast<cWorldObject*>(part)->onUpdate();
}
