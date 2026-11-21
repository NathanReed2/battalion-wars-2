// A list of items.
#ifndef GAME_CHUDMODALLISTITEMS_H
#define GAME_CHUDMODALLISTITEMS_H

#include "game/cItemList.h"

class cHUDModalListItems : public cItemList {
public:
    virtual bool activateSelection();
    virtual void resetSelection();                            // nothing
};

#endif
