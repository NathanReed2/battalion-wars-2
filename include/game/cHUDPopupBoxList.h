// A list of items with two overrides of its own.
#ifndef GAME_CHUDPOPUPBOXLIST_H
#define GAME_CHUDPOPUPBOXLIST_H

#include "game/cItemList.h"

class cHUDPopupBoxList : public cItemList {
public:
    virtual void resetSelection() {}
    virtual bool activateSelection() { return true; }
};

#endif
