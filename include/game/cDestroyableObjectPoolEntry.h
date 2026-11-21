// A pooled element that a cDestroyableObject creates in its constructor: the
// pool item and the part it stands for (the object itself).
#ifndef GAME_CDESTROYABLEOBJECTPOOLENTRY_H
#define GAME_CDESTROYABLEOBJECTPOOLENTRY_H

#include "game/cGrowPoolList.h"
#include "game/cPoolEntry.h"

class cDestroyableObject;

typedef cPoolPartEntry<cDestroyableObject> cDestroyableObjectPoolEntry;

// The list class of the pool.
class cDestroyableObjectPoolList : public cGrowPoolList<cDestroyableObjectPoolEntry> {
public:
    virtual void sort();
};

extern cDestroyableObjectPoolList gDestroyableObjectPoolList;

#endif
