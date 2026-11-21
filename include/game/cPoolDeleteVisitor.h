// A pool visitor that deletes what the pools hold: built on the stack and sent over the
// registry list.
#ifndef GAME_CPOOLDELETEVISITOR_H
#define GAME_CPOOLDELETEVISITOR_H

#include "game/cPoolVisitor.h"
#include "game/cPoolListEntry.h"
#include "game/cGrowPoolListBase.h"

class cPoolDeleteVisitor : public cPoolVisitor {
public:
    // the element (cPoolListEntry) names a pool, which deleteAll()s
    virtual void visitPoolList(void* element) {
        cGrowPoolListBase* pool = (cGrowPoolListBase*)((cPoolListEntry*)element)->mpPool;
        if (pool) {
            pool->deleteAll();
        }
    }
};

#endif
