// A unit's table of 8 timed entries (cUnit::mAttackers and another): a unit and the game time (gGameTime) at which
// its entry runs out.
#ifndef GAME_CTIMEDUNITLIST_H
#define GAME_CTIMEDUNITLIST_H

#include "game/gtypes.h"

class cUnit;

struct sTimedUnitEntry {
  cUnit* mpUnit;                   // 0: free
  f32 mExpiry;
};

struct cTimedUnitList {
    cTimedUnitList();

  u16 mCount;                      // the entries still in time after the last
  u8 pad_02[2];
  sTimedUnitEntry mEntries[8];
};

extern "C" {
void timedUnitTableClear(cTimedUnitList*);
bool timedUnitTableAddUnit(cTimedUnitList*, cUnit*, f32);
bool timedUnitTablePushFront(cTimedUnitList*, cUnit*, f32);
void timedUnitTableExpireUnit(cTimedUnitList*, cUnit*, u32);
bool timedUnitTableHasUnit(cTimedUnitList*, cUnit*);
void timedUnitTableRemoveExpired(cTimedUnitList*, u32);
}

inline cTimedUnitList::cTimedUnitList() {
    timedUnitTableClear(this);
}

#endif
