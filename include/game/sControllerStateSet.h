// What controllerStateSetGetCurrent returns: an object whose virtuals give the objects the map HUD component
// and the map view are handed to, and the object that is asked
// about each icon.
#ifndef GAME_SCONTROLLERSTATESET_H
#define GAME_SCONTROLLERSTATESET_H

#include "game/gtypes.h"
#include "game/cControllerItemGate.h"

class cHUDMap;
class cHUDUnitSelector;
class cHUDWidgetItem;
class cHUDUnitMarkerGroup;
class cInteractionState;
class cReticuleDrawer;
class cPlayerController;
struct sVector4;
struct sVec2;
struct sMapView;

class cMapComponentState {
public:
    virtual void take(cHUDMap* component);
};

class cMapViewState {
public:
    virtual void take(sMapView*);
};

// The map states of the controller state sets (cControllerStateSets.cpp): the zoom states share one take,
// the pan states theirs.
class cMapZoomState : public cMapComponentState {
public:
    virtual void take(cHUDMap* map);
};

class cMapPanState : public cMapViewState {
public:
    virtual void take(sMapView* view);
};

// asked about each icon
class cControllerIconGate {
public:
    virtual int isItemKeptOnScreen(cHUDUnitSelector* entity, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target);
    virtual int advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem** pItem, s8 a, s8 b);
};

class cPlayerAim;

// What the aim's world query asks: whether the aim may keep the probe's or the water's hit, and whether
// it may aim at all this frame (with the point it fills)
class cAimQueryGate {
public:
    virtual int mayKeepHit(cPlayerAim* aim);
    virtual int mayAim(cPlayerAim* aim, sVector4* point);
};

class cControllerStateSet {
public:
    virtual cAimQueryGate* aimGate();           // what the aim's world query asks
    virtual cReticuleDrawer* reticuleDrawer();      // what draws the reticule
    virtual cControllerIconGate* hudItemState();
    virtual void markerState();
    virtual cInteractionState* interactionState();      // what is asked about the interaction part
    virtual cControllerItemGate* itemGate();        // what is asked about the controller items
    virtual cMapViewState* viewTaker();
    virtual cMapComponentState* inner();
};

extern "C" cControllerStateSet* controllerStateSetGetCurrent();

#endif
