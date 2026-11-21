// The fixed pool list of the pages.
// cPageManager keeps its pages in it.
#ifndef GAME_CPAGEFIXEDPOOLLIST_H
#define GAME_CPAGEFIXEDPOOLLIST_H

#include "game/cFixedPoolList.h"
#include "game/cPage.h"

class cPageFixedPoolList : public cFixedPoolList<cPage> {
public:
    cPageFixedPoolList();
    virtual ~cPageFixedPoolList() {
        if (mpNodes) {
            deleteAll();
        }
    }
    virtual void deleteAll() {                  // deletes the elements through their virtual destructor
        while (mRing.mpBegin != mRing.mpEnd) {
            cPage* element = (cPage*)mRing.mpBegin;
            delete element;
        }
    }
};

#endif
