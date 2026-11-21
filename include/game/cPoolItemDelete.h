// The fixed pool give-back of cPoolItem::operator delete (included by cPoolItem.h). The destructor
// deletes the element through the owner of its node; the elements of a grow list use
// POOL_ELEMENT_DELETE (cPoolElement.h) instead.
#ifndef GAME_CPOOLITEMDELETE_H
#define GAME_CPOOLITEMDELETE_H

#include "game/cFixedPoolListBase.h"

inline void cPoolItem::operator delete(void* element) {
    ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
}

#endif
