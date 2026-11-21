// The item the HUD returns for the widget it made.
#ifndef GAME_CHUDWIDGETITEM_H
#define GAME_CHUDWIDGETITEM_H

#include "game/cHUDUnitMarkerGroup.h"
#include "game/cPoolItem.h"

class cHUDWidgetItem : public cPoolItem {
public:
    cHUDWidgetItem(cHUDUnitMarkerGroup* widget) : mpWidget(widget) {}
    virtual ~cHUDWidgetItem();

  cHUDUnitMarkerGroup* mpWidget;
};

#endif
