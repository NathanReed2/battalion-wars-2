// A page source without data: the first of the two cUnitGroupSelector keeps.
#ifndef GAME_CPLAYERCARRIERPAGESOURCE_H
#define GAME_CPLAYERCARRIERPAGESOURCE_H

#include "game/cPageSource.h"

class cPlayerCarrierPageSource : public cPageSource {
public:
    cPlayerCarrierPageSource() { clear(); }
    inline virtual ~cPlayerCarrierPageSource();
    virtual int accepts(cPageItem* item);
    virtual int isInOrder(cPageItem*, cPageItem*);  // returns 1
};

#ifndef CUNITGROUPSELECTOR_PAGE_SOURCE_DTORS_LATE
inline cPlayerCarrierPageSource::~cPlayerCarrierPageSource() {
}
#endif

#endif
