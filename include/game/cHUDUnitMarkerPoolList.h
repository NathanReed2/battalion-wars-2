// The fixed pool list of the HUD markers: the 36 lists of the manager cHUDUnitMarkerManager.
#ifndef GAME_CHUDUNITMARKERPOOLLIST_H
#define GAME_CHUDUNITMARKERPOOLLIST_H

#include "game/cFixedPoolList.h"
#include "game/cHUDUnitMarker.h"

class cHUDUnitMarkerPoolList : public cFixedPoolList<cHUDUnitMarker> {
public:
    cHUDUnitMarkerPoolList();
    virtual ~cHUDUnitMarkerPoolList();
    virtual void deleteAll();
    virtual u32 getElementSize();
};

#endif
