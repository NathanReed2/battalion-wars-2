// A page source that holds one item id and a value. The cursor slots of
// cUnitGroupSelector embed one each and sort them by id.
#ifndef GAME_CUNITTYPEPAGESOURCE_H
#define GAME_CUNITTYPEPAGESOURCE_H

#include "game/cPageSource.h"

class cUnitTypePageSource : public cPageSource {
public:
    cUnitTypePageSource();                             // id -1, value 0
    inline virtual ~cUnitTypePageSource();
    virtual void clear();                       // set(-1, 0)
    virtual int accepts(cPageItem* item);         // the units whose info word is the value
    virtual int isInOrder(cPageItem*, cPageItem*);      // by group type, then by priority (descending)
    void set(int, void*);

  void* mValue;
  s8 mId;
};

#ifndef CUNITGROUPSELECTOR_PAGE_SOURCE_DTORS_LATE
inline cUnitTypePageSource::~cUnitTypePageSource() {
}
#endif

#endif
