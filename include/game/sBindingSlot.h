// One of the 36 slots of cUnitGroupSelector: the widget item made for it and the binding (item id and value) it was
// made for.
#ifndef GAME_SBINDINGSLOT_H
#define GAME_SBINDINGSLOT_H

#include "game/cUnitTypePageSource.h"

class cHUDWidgetItem;

struct sBindingSlot {
    sBindingSlot();
    ~sBindingSlot();

  cHUDWidgetItem* mpItem;
  cUnitTypePageSource mBinding;
};

#endif
