// The fixed pool list of page entries.
// cPageManager keeps the page items' entries in
// the first and the entries of the pages in the second.
#ifndef GAME_CPAGEENTRYFIXEDPOOLLIST_H
#define GAME_CPAGEENTRYFIXEDPOOLLIST_H

#include "game/cFixedPoolList.h"
#include "game/sPageEntry.h"

class cPageEntryFixedPoolList : public cFixedPoolList<sPageEntry> {
public:
    cPageEntryFixedPoolList();
    virtual ~cPageEntryFixedPoolList() {
        if (mpNodes) {
            deleteAll();
        }
    }
    virtual void deleteAll() {                  // deletes the elements through their virtual destructor
        while (mRing.mpBegin != mRing.mpEnd) {
            sPageEntry* element = (sPageEntry*)mRing.mpBegin;
            delete element;
        }
    }
};

#endif
