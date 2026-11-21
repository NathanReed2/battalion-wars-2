// A widget of the HUD; overrides of cHUDUnitMarkerGroup.
#ifndef GAME_CHUDUNCARRIEDMARKERGROUP_H
#define GAME_CHUDUNCARRIEDMARKERGROUP_H

#include "game/cFixedPoolListBase.h"
#include "game/cHUDUnitMarkerGroup.h"

class cHUDUncarriedMarkerGroup : public cHUDUnitMarkerGroup {
public:
    cHUDUncarriedMarkerGroup(sWidgetLayout*, cHUD*, int, int);   // inline in cHUDUnitSelector: the base constructor, then mWidgetKind = 2
    virtual ~cHUDUncarriedMarkerGroup() {}
    static void operator delete(void* element) {
        ((cFixedPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }
    virtual void render();
    virtual void update();
    virtual void show();
    virtual int isSelectable();
    virtual s8 getGroupType();
    virtual void startPulse();
    virtual void startFlash(int);
    virtual int areUnitsFollowing();
    virtual cUnit* getUnitOfArmy(int army);
    virtual int isSelectFadeActive();
    virtual void updatePulse();
    virtual void drawBox();
    virtual void drawBlink();
    virtual void drawLeftArrow();
    virtual void drawRightArrow();
    virtual void getFrameColour(sU8Color* colour);
    virtual int areUnitsInSameState();
    virtual const wchar_t* getUnitName(cUnit* unit);
    virtual int getArmyWidgetId(int base);
};

#endif
