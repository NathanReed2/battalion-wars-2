// Tagged operator new / delete over the heap block allocator, and the memory tags' initialiser.
#include "game/cMemTag.h"
#include "game/sAllocHeader.h"
#include "game/cPoolVisitor.h"

// Heap tags, set to 0, 1 and 2 by the static initialiser
cMemTag gGameTag(0);
cMemTag gResourceTag(1);
cMemTag gLevelTag(2);

void* operator new(unsigned long size, const cMemTag& tag, int pool) {
    return heapAllocWithHeader(tag.mValue, size, pool);
}

void* operator new[](unsigned long size, const cMemTag& tag, int pool) {
    return heapAllocWithHeader(tag.mValue, size, pool);
}

void operator delete(void* block) {
    heapMarkBlockReleased(block);
}

void operator delete[](void* block) {
    heapMarkBlockReleased(block);
}

// hands the visitor on to the element's chained visitor (+4 of the element, cUnitMsgQueueVisitor::mpNext)
void cPoolVisitor::visitPoolList(void* element) {
    cPoolVisitor* next = ((cPoolVisitor**)element)[1];
    if (next) {
        next->visitPoolList(this);
    }
}
