// Unit groups: the list of units behind a script's "unitgroup" handle, its list nodes and their heap.
#include "game/cGroupMessageQueue.h"
#include "game/cUnitGroupItem.h"
#include "game/sUnitGroup.h"
#include "game/sUnitGroupData.h"
#include "game/sLuaHeap.h"
#include "game/net/cMsgClassId.h"
#include "game/cUnit.h"
#include "game/cPoolNode.h"
#include "game/sU8Color.h"
#include "game/sU8ColorInit.h"

// is its out-of-line copy; the heap's owner here inlines it.
inline cFxMemoryHeapDougLea::~cFxMemoryHeapDougLea() {}

// built at start-up with its constructor
static sU8ColorInit sUnusedColour(0, 0, 0, 255);
static s32 sItemHeapFree = -1;                                  // bytes left in the item heap, -1 while there is none
static sLuaHeap sItemHeap;

cUnitGroupItem::cUnitGroupItem(cUnit* unit) : mpNext(0), mpUnit(unit), mId(unit->mId) {}

cUnitGroupItem::~cUnitGroupItem() {}

void cUnitGroupItem::createHeap() {
    if (sItemHeapFree == -1) {
        sItemHeapFree = 0x4000;
        sItemHeap.init("UnitGroupItem Heap", 0x4000);           // string
    }
}

void cUnitGroupItem::destroyHeap() {
    sItemHeap.shutdown();
    sItemHeapFree = -1;
}

void* cUnitGroupItem::operator new(unsigned long size) {
    sItemHeapFree -= size;
    return sItemHeap.mHeap.alloc(size);
}

void cUnitGroupItem::operator delete(void* item) {
    sItemHeapFree += sItemHeap.mHeap.getBlockSize(item);
    sItemHeap.mHeap.free(item, 0);
}

inline cGroupMessageQueue::cGroupMessageQueue(sUnitGroupData* group) : mpGroup(group) {}

sUnitGroupData::sUnitGroupData() : mCount(0), mRefCount(0), mpCursor(0), mpFirst(0), mpScript(0), mMessages(this) {}

inline cGroupMessageQueue::~cGroupMessageQueue() {}

// the pool node in front of the element names the list the block came
inline void sUnitGroupData::operator delete(void* element) {
    ((cPoolOwner*)((sPoolNode*)element - 1)->mpOwner)->free(element);
}

sUnitGroupData::~sUnitGroupData() {
    while (mpFirst) {
        cUnitGroupItem* next = mpFirst->mpNext;
        delete mpFirst;
        mpFirst = next;
    }
}

int sUnitGroupData::addRef(int delta) {
    mRefCount += delta;
    return mRefCount;
}

void sUnitGroupData::add(cUnit* unit) {
    if (!find(unit)) {
        cUnitGroupItem* first = mpFirst;
        cUnitGroupItem* item = new cUnitGroupItem(unit);
        mpFirst = item;
        item->mpNext = first;
        mCount++;
    }
}

// mpFirst is kept when the first item goes (only the previous item's link is rewritten)
void sUnitGroupData::remove(cUnit* unit) {
    cUnitGroupItem* previous = 0;
    cUnitGroupItem* item = mpFirst;
    while (item) {
        if (item->mId == unit->mId) {
            if (previous) {
                previous->mpNext = item->mpNext;
            }
            delete item;
            mCount--;
        }
        previous = item;
        item = item->mpNext;
    }
}

u32 sUnitGroupData::getCount() {
    return mCount;
}

u32 sUnitGroupData::getTotalHealth() {
    s32 total = 0;
    for (cUnit* unit = getFirst(); unit; unit = getNext()) {
        s32 health = (s32)unit->getHealth();
        total += health < 0 ? 0 : health;
    }
    if (total < 0) {
        total = 0;
    }
    return total;
}

inline void* cGroupMessageQueue::getClassId() {
    return &gGroupMessageQueueMsgClassId;
}
