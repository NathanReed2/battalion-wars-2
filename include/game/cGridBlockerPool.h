// The pool of the cGridBlockerPoolEntry elements (defined by cPoolListRegistry.cpp) and the elements' operator new, for
// the units that make or walk them. Apart from cGridBlockerPoolEntry.h for the same reason as cPathObjectPool.h.
#ifndef GAME_CGRIDBLOCKERPOOL_H
#define GAME_CGRIDBLOCKERPOOL_H

#include "game/cGridBlockerPoolEntry.h"

extern cGridBlockerPoolList gGridBlockerPoolList;       // the pool the elements come

inline void* cGridBlockerPoolEntry::operator new(unsigned long size) {
    cGrowPoolListBase& list = gGridBlockerPoolList;
    return list.alloc(size);
}

#endif
