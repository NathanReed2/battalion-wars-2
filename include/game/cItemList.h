// A list of items with one selected; the destructor is not virtual.
// The accessors below are the inline functions the vtables of the derived
// classes hold.
#ifndef GAME_CITEMLIST_H
#define GAME_CITEMLIST_H

#include "game/gtypes.h"
#include "game/cItemListBase.h"
#include "game/net/sVec2.h"

class cItemList : public cItemListBase {
public:
    cItemList();
    ~cItemList();
    virtual s8 getSelectedIndex() const {                        // the selected index
        return (s8)mSelected;
    }
    virtual void update();
    virtual void render();
    virtual bool activateSelection();                            // (the derived classes override it)
    virtual void setSelectedIndex(s8 index) {
        mSelected = index;
    }
    virtual void* getSelectedItem() {                          // the selected item, 0 when none
        s8 index = mSelected;
        if (index >= 0) {
            return mpItems[index];
        }
        return 0;
    }
    virtual void* getSelectedItemUnchecked() const {                       // the selected item, without the check
        return mpItems[(s8)mSelected];
    }
    virtual void setAlpha(f32 value) {
        mAlpha = value;
    }
    virtual void resetSelection();                            // (the derived classes override it)
    virtual void setOwner(int, cHUD*);                  // stores both, and the hud into every item

    void setItems(void**, s8, u8, bool);            // (items, count, owned, keepOld): frees the old items first when owned and not kept
    void freeItems();                               // deletes every item

  u8 mItemCount;                           // the item count (read as s8)
  u8 mSelected;                        // index into mpItems, -1 for none
  void** mpItems;
  f32 mIdleTimer;
  sVec2 mPos;                          // draws the frame of around it; moves it with the owner's position; / set the members below
  f32 mRowOffsetY;
  sVec2 mCellSpacing;
  s32 mColumns;                          // the derived constructors set it
  f32 mAlpha;                          // 1.0 from the constructor; scales the alpha of the text drawn under the list with it
  u8 mbCursorSelect;                           // 1 from the constructor
  u8 mbOwnsItems;                           // 0 from the constructor; the destructor calls when set
};

// not overridden: every derived table holds this one body
inline void cItemListBase::setInactive(u8 value) {
    mbInactive = value;
}

#endif
