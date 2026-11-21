// A widget of the HUD; overrides of cHUDUnitMarkerGroup.
#ifndef GAME_CHUDPLAYERUNITMARKERGROUP_H
#define GAME_CHUDPLAYERUNITMARKERGROUP_H

#include "game/cFixedPoolListBase.h"
#include "game/cHUDUnitMarkerGroup.h"

class cHUDPlayerUnitMarkerGroup : public cHUDUnitMarkerGroup {
public:
    cHUDPlayerUnitMarkerGroup(sWidgetLayout*, cHUD*, int, int);   // inline in cHUDUnitSelector: the base constructor, then mWidgetKind = 1 and mpUnitElement / mpUnitSprite = 0
    virtual ~cHUDPlayerUnitMarkerGroup() {}
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }
    virtual void render();
    virtual void update();
    virtual void show();
    virtual int isSelectable();
    virtual void updateMarkers();
    virtual cUnit* getUnitOfArmy(int army);
    virtual int isSelectFadeActive();
    virtual void drawBox();
    virtual void drawSharedStateIcon();
    virtual void drawName();
    virtual void copyMarkerLayout();
    virtual sVec2 getMarkerStep();
    virtual sVec2 getMarkerStartOffset();
    virtual int getArmyWidgetId(int base);
    virtual void drawOwnUnitPanel();

    cSprite* mpUnitElement;                 // clears both words;: the HUD element of the HUD's own unit
    cSprite* mpUnitSprite;                 // the sprite of the widget's unit (mpOwnUnit)
};

#endif
