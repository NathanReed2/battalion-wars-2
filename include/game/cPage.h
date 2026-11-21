// A page of items built from a page source, and the counted pointer the cursor state
// (cUnitGroupSelector) keeps to it.
#ifndef GAME_CPAGE_H
#define GAME_CPAGE_H

#include "game/cPoolList.h"
#include "game/cPoolItem.h"
#include "game/cPageEntryRing.h"

class cPage : public cPoolItem {
public:
    cPage();
    virtual ~cPage() {}
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cPageEntryRing mSecondary;
};

// Counted pointer to a page: copies and destructors keep mRefCount.
class cPageRef {
public:
    cPageRef() : mp(0) {}
    cPageRef(cPage* page) : mp(page) {
        page->mSecondary.mRefCount++;
    }
    cPageRef(const cPageRef& other) : mp(other.mp) {
        if (mp) {
            mp->mSecondary.mRefCount++;
        }
    }
    ~cPageRef() {
        if (mp) {
            mp->mSecondary.mRefCount--;
        }
    }
    void release() {
        if (mp) {
            mp->mSecondary.mRefCount--;
            mp = 0;
        }
    }
    cPageRef& operator=(const cPageRef& other) {
        release();
        mp = other.mp;
        if (mp) {
            mp->mSecondary.mRefCount++;
        }
        return *this;
    }

  cPage* mp;
};

#endif
