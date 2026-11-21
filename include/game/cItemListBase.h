// The common interface of the item lists cItemList and cItemListGroup (the same virtuals and first three members):
// holds either through one pointer. Never constructed on its own.
#ifndef GAME_CITEMLISTBASE_H
#define GAME_CITEMLISTBASE_H

#include "game/gtypes.h"

class cHUD;

class cItemListBase {
public:
    cItemListBase();                                // inline in cHUDPauseMenu
    virtual s8 getSelectedIndex() const = 0;                         // the selected index
    virtual void setInactive(u8 value);                    // inline in cItemList.h
    virtual void update() = 0;
    virtual void render() = 0;
    virtual bool activateSelection() = 0;
    virtual void* getSelectedItem() = 0;                       // the selected item, 0 when none
    virtual void* getSelectedItemUnchecked() const = 0;
    virtual void setAlpha(f32) = 0;
    virtual void resetSelection() = 0;
    virtual void setSelectedIndex(s8) = 0;
    virtual void setOwner(int, cHUD*) = 0;

  cHUD* mpHud;                         // setOwner's second argument
  s32 mpOwner;                          // setOwner's first argument
  u8 mbInactive;
};

#endif
