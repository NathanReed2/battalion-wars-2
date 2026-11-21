// A list of up to 141 control-binding rows (0x80 bytes each), filled from one of the static row tables
// by a mode and a sub-mode.
#ifndef GAME_CCONTROLBINDINGLIST_H
#define GAME_CCONTROLBINDINGLIST_H

#include "game/gtypes.h"

struct cPlayerInput;

struct sBindingRow {
  u32 mType;           // 0x2D rows get mSub = 3 in patchRows
  u32 mSub;
  u32 mData[30];
};

struct sBindingTable {
    const sBindingRow* mpRows;
    u32 mCount;
};

class cControlBindingList {
public:
    cControlBindingList();
    bool fill(u32 mode, u32 sub);
    bool refill(u32 sub);
    bool patchRows();
    bool fillAgain(u32 mode, u32 sub);
    bool refillAgain(u32 sub);

  sBindingRow mRows[141];
  u32 mCount;
  u32 mMode;
  u32 mSub;
  cPlayerInput* mpOwner;
};

extern sBindingRow sBindingRowsDefaultMain[0x4F];
extern sBindingTable sBindingTablesRemote[2][2];
extern sBindingTable sBindingTablesDefault[2][2];

#endif
