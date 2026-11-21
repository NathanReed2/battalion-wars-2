// The four fixed pool lists inside the HUD entity cHUDUnitSelector and their
// element types. The widgets are cHUDUnitMarkerGroup classes; the lists visit them through cPoolItem.
#ifndef GAME_CHUDUNITSELECTORLISTS_H
#define GAME_CHUDUNITSELECTORLISTS_H

#include "game/cFixedPoolList.h"
#include "game/cHUDUnitMarkerGroup.h"
#include "game/cHUDUncarriedMarkerGroup.h"
#include "game/cHUDPlayerUnitMarkerGroup.h"
#include "game/cHUDWidgetItem.h"

// widgets of three of the lists
class cHUDUnitMarkerGroupItem : public cHUDUnitMarkerGroup {
public:
    virtual ~cHUDUnitMarkerGroupItem();
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }
};

#define HUD_POOL_LIST(LIST, ITEM)                                                                                  \
    class LIST : public cFixedPoolList<ITEM> {                                                                     \
    public:                                                                                                        \
        LIST();                                                                                                   \
        virtual ~LIST();                                                                                          \
        virtual void deleteAll();                                                                                  \
        virtual u32 getElementSize();                                                                              \
    };

HUD_POOL_LIST(cHUDWidgetItemPoolList, cHUDWidgetItem)
HUD_POOL_LIST(cHUDUnitMarkerGroupPoolList, cHUDUnitMarkerGroupItem)
HUD_POOL_LIST(cHUDPlayerUnitMarkerGroupPoolList, cHUDPlayerUnitMarkerGroup)
HUD_POOL_LIST(cHUDUncarriedMarkerGroupPoolList, cHUDUncarriedMarkerGroup)

#endif
