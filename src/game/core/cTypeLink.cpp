// Reflection support: the base-type chain (cTypeLink, cTypeList). The chain nodes allocate from a scratch arena
// and never free.
#include "game/cTypeLink.h"
#include "game/cTypeList.h"

cTypeLink::cTypeLink(const cFxString& name) : mpNext(0), mName(name) {}

cTypeLink::cTypeLink(const char* name) : mpNext(0) {
    if (name) {
        mName = cFxString(name);
    } else {
        mName = cFxStringEmpty<cFxString>::sValue;
    }
}

void cTypeLink::operator delete(void*) {}

// links the argument itself (a temporary of the caller) into the chain; the cTypeList copies the chain
cTypeLink& cTypeLink::operator|(const cTypeLink& next) {
    cTypeLink* last = mpNext;
    if (last) {
        while (last->mpNext) {
            last = last->mpNext;
        }
    } else {
        last = this;
    }
    last->mpNext = const_cast<cTypeLink*>(&next);
    return *this;
}

cTypeList::cTypeList() : mpHead(0) {}

cTypeList::cTypeList(const cTypeLink& first) {
    const cTypeLink* link = &first;
    cTypeLink* tail = 0;
    while (link) {
        cTypeLink* copy = link->clone();
        if (!tail) {
            mpHead = copy;
        } else {
            tail->mpNext = copy;
        }
        tail = copy;
        link = link->mpNext;
    }
}

cTypeLink* cTypeLink::clone() const {
    cTypeLink* copy = new cTypeLink(mName);
    copy->mpNext = mpNext;
    return copy;
}
