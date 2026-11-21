// A group of cItemList lists numbered as one (activateSelection and resetSelection pure).
#ifndef GAME_CITEMLISTGROUP_H
#define GAME_CITEMLISTGROUP_H

#include "game/cItemListBase.h"
#include "game/cItemList.h"

struct sListEntry {
    cItemList* mpList;
    u32 mFirst;                                     // number of the list's first item in the group
};

class cItemListGroup : public cItemListBase {
public:
    cItemListGroup(sListEntry*, u32);                 // (entries, count)
    virtual s8 getSelectedIndex() const;                        // the selected index of the group, -1 for none
    virtual void update();
    virtual void render();
    virtual bool activateSelection() = 0;
    virtual void* getSelectedItem();                           // the first selected item of the lists
    virtual void* getSelectedItemUnchecked() const;                     // the same
    virtual void setAlpha(f32);
    virtual void resetSelection() = 0;
    virtual void setSelectedIndex(s8);
    virtual void setOwner(int, cHUD*);

  sListEntry* mpEntries;
  u32 mCount;
  sVec2 mPos;
  f32 mAlpha;                          // setAlpha
};

#endif
