// Reflection support: the edit-hint list base.
#include "game/cEditHintList.h"

cEditHintList::cEditHintList() : mpNext(0) {}

cEditHintList::~cEditHintList() {}

// the copy is made by the inline copy constructor, which leaves the link empty (as cTypeLink::clone)
cEditHintList* cEditHintList::clone() const {
    cEditHintList* copy = new cEditHintList(*this);
    copy->mpNext = mpNext;
    return copy;
}

void cEditHintList::write(cWriter*) {}
