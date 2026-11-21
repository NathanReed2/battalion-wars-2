#ifndef GAME_CSORTEDHANDLEBASE_H
#define GAME_CSORTEDHANDLEBASE_H

#include "game/cPoolNode.h"

class cSortedHandleBase {
public:
    virtual ~cSortedHandleBase() {}
    virtual void acceptVisitor();
    virtual void updateSortKey() {}
    virtual int getSortKey();
    static void operator delete(void* element) {
        ((cPoolOwner*)((sPoolNode*)element - 1)->mpOwner)->free(element);
    }
};

#endif
