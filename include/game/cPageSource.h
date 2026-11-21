// The page sources: a page is built from one by calling prepare and then accepts for each
// unit, and its entries are sorted with isInOrder (is the first entry in order before the second).
#ifndef GAME_CPAGESOURCE_H
#define GAME_CPAGESOURCE_H

#include "game/gtypes.h"

class cPageItem;

class cPageSource {
public:
    virtual ~cPageSource() {}
    virtual void clear();                               // empty
    virtual void prepare();                               // empty
    virtual int accepts(cPageItem* item) = 0;         // called with each pool item
    virtual int isInOrder(cPageItem*, cPageItem*);
};

#endif
