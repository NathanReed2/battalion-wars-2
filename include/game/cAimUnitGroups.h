// A part of cPlayerAim: two unit groups.
#ifndef GAME_CAIMUNITGROUPS_H
#define GAME_CAIMUNITGROUPS_H

#include "game/gtypes.h"
#include "game/sUnitGroup.h"

class cAimUnitGroups {
public:
    cAimUnitGroups();
    ~cAimUnitGroups();

  int mGroupCount;
  u8 pad_04[0x1C];
  sUnitGroup mGroupA;
  sUnitGroup mGroupB;
};

#endif
