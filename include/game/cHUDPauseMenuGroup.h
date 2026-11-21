// Three item lists numbered as one.
#ifndef GAME_CHUDPAUSEMENUGROUP_H
#define GAME_CHUDPAUSEMENUGROUP_H

#include "game/cItemListGroup.h"
#include "game/sHUDTextBar.h"

class cHUDTextLine;

class cHUDPauseMenuGroup : public cItemListGroup {
public:
    cHUDPauseMenuGroup(cHUD*);
    virtual void render();
    virtual bool activateSelection();
    virtual void setAlpha(f32);
    virtual void resetSelection();                            // the selected item stops hovering, nothing is selected

  u8 pad_24[4];
  cItemList mLists[3];              // the group's lists: mEntries points at them
  sListEntry mEntries[3];
  cHUDTextLine* mpItems[6];
  sHUDTextBar mSlot;
};

#endif
