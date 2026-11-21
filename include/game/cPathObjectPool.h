// The pool of the cPathObjectPoolEntry elements and the elements' operator new.
#ifndef GAME_CPATHOBJECTPOOL_H
#define GAME_CPATHOBJECTPOOL_H

#include "game/cPathObjectPoolEntry.h"

extern cPathObjectPoolList gPathObjectPoolList;       // the pool the elements come from

inline void* cPathObjectPoolEntry::operator new(unsigned long size) {
    cGrowPoolListBase& list = gPathObjectPoolList;
    return list.alloc(size);
}

#endif
