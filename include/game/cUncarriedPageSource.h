// A page source without data: the second of the two cUnitGroupSelector keeps.
#ifndef GAME_CUNCARRIEDPAGESOURCE_H
#define GAME_CUNCARRIEDPAGESOURCE_H

#include "game/cPageSource.h"

class cUncarriedPageSource : public cPageSource {
public:
    cUncarriedPageSource() { clear(); }
    inline virtual ~cUncarriedPageSource();
    virtual int accepts(cPageItem* item);
    virtual int isInOrder(cPageItem*, cPageItem*);  // returns 1
};

#ifndef CUNITGROUPSELECTOR_PAGE_SOURCE_DTORS_LATE
inline cUncarriedPageSource::~cUncarriedPageSource() {
}
#endif

#endif
