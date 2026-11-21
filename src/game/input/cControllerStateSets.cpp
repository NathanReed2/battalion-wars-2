// The four controller state sets of cControllerSetTable's controller: global objects
// of a vptr and eight state objects, built by the static initialiser.
// Each set's vtable has eight virtuals that give the address of state 0..7.

#include "game/gtypes.h"
#include "game/cStickInteractionState.h"
#include "game/cPointerInteractionState.h"
#include "game/cInteractionState.h"
#include "game/cStickAimGate.h"
#include "game/cPointerAimGate.h"
#include "game/cControllerSet2AimGate.h"
#include "game/cControllerSet1AimGate.h"
#include "game/cStickItemGate.h"
#include "game/cPointerItemGate.h"
#include "game/cControllerSet2ItemGate.h"
#include "game/cControllerSet1ItemGate.h"
#include "game/sControllerStateSet.h"

#pragma sym on

class cHUDWidgetItem;

// Each slot's four states derive from the type the slot gives. Set 2's interaction state is a class of its own;
// set 1's derives from the base cInteractionState with no overrides.
// The states of slots 4, 6 and 7 without own virtuals have weak tables emitted here; they and the four set classes
// are defined in reverse table order.
// The four set destructors are defined in cControllerStateSetsImpl.h.

// slot 2
class cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) = 0;
    virtual int advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem** pEnd, s8 a, s8 b);
};

// slot 3: each state has its own empty function
class cMarkerState { public: virtual void updateMarkers(); };

class cControllerSet1MapPanState : public cMapPanState {};
class cControllerSet2MapPanState : public cMapPanState {};
class cPointerMapPanState : public cMapPanState {};
class cStickMapZoomState : public cMapZoomState {};
class cControllerSet1MapZoomState : public cMapZoomState {};
class cControllerSet2MapZoomState : public cMapZoomState {};
class cPointerMapZoomState : public cMapZoomState {};
class cControllerSet1InteractionState : public cInteractionState {};
class cStickHudItemState : public cHudItemState { public: virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem**, cHUDUnitMarkerGroup*); };
class cPointerHudItemState : public cHudItemState { public: virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem**, cHUDUnitMarkerGroup*); };
class cControllerSet2HudItemState : public cHudItemState { public: virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem**, cHUDUnitMarkerGroup*); };
class cControllerSet1HudItemState : public cHudItemState { public: virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem**, cHUDUnitMarkerGroup*); };
class cStickReticuleDrawer { public: virtual void draw(); };
class cPointerReticuleDrawer { public: virtual void draw(); };
class cControllerSet2ReticuleDrawer { public: virtual void draw(); };
class cControllerSet1ReticuleDrawer { public: virtual void draw(); };
class cStickMarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cPointerMarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cControllerSet2MarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cControllerSet1MarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cMapViewTrackState : public cMapViewState { public: virtual void take(sMapView* view); };

class cControllerStateSet1 {
public:
    ~cControllerStateSet1();
    virtual void* aimGate() { return &mState0; }
    virtual void* reticuleDrawer() { return &mState1; }
    virtual void* hudItemState() { return &mState2; }
    virtual void* markerState() { return &mState3; }
    virtual void* interactionState() { return &mState4; }
    virtual void* itemGate() { return &mState5; }
    virtual void* viewTaker() { return &mState6; }
    virtual void* mapZoomTaker() { return &mState7; }
  cControllerSet1AimGate mState0;
  cControllerSet1ReticuleDrawer mState1;
  cControllerSet1HudItemState mState2;
  cControllerSet1MarkerState mState3;
  cControllerSet1InteractionState mState4;
  cControllerSet1ItemGate mState5;
  cControllerSet1MapPanState mState6;
  cControllerSet1MapZoomState mState7;
};

class cControllerStateSet2 {
public:
    ~cControllerStateSet2();
    virtual void* aimGate() { return &mState0; }
    virtual void* reticuleDrawer() { return &mState1; }
    virtual void* hudItemState() { return &mState2; }
    virtual void* markerState() { return &mState3; }
    virtual void* interactionState() { return &mState4; }
    virtual void* itemGate() { return &mState5; }
    virtual void* viewTaker() { return &mState6; }
    virtual void* mapZoomTaker() { return &mState7; }
  cControllerSet2AimGate mState0;
  cControllerSet2ReticuleDrawer mState1;
  cControllerSet2HudItemState mState2;
  cControllerSet2MarkerState mState3;
  cControllerSet2InteractionState mState4;
  cControllerSet2ItemGate mState5;
  cControllerSet2MapPanState mState6;
  cControllerSet2MapZoomState mState7;
};

class cPointerControlStateSet {
public:
    ~cPointerControlStateSet();
    virtual void* aimGate() { return &mState0; }
    virtual void* reticuleDrawer() { return &mState1; }
    virtual void* hudItemState() { return &mState2; }
    virtual void* markerState() { return &mState3; }
    virtual void* interactionState() { return &mState4; }
    virtual void* itemGate() { return &mState5; }
    virtual void* viewTaker() { return &mState6; }
    virtual void* mapZoomTaker() { return &mState7; }
  cPointerAimGate mState0;
  cPointerReticuleDrawer mState1;
  cPointerHudItemState mState2;
  cPointerMarkerState mState3;
  cPointerInteractionState mState4;
  cPointerItemGate mState5;
  cPointerMapPanState mState6;
  cPointerMapZoomState mState7;
};

class cStickControlStateSet {
public:
    ~cStickControlStateSet();
    virtual void* aimGate() { return &mState0; }
    virtual void* reticuleDrawer() { return &mState1; }
    virtual void* hudItemState() { return &mState2; }
    virtual void* markerState() { return &mState3; }
    virtual void* interactionState() { return &mState4; }
    virtual void* itemGate() { return &mState5; }
    virtual void* viewTaker() { return &mState6; }
    virtual void* mapZoomTaker() { return &mState7; }
  cStickAimGate mState0;
  cStickReticuleDrawer mState1;
  cStickHudItemState mState2;
  cStickMarkerState mState3;
  cStickInteractionState mState4;
  cStickItemGate mState5;
  cMapViewTrackState mState6;
  cStickMapZoomState mState7;
};

// The static initialiser constructs these four objects and registers their destructors with the global
// destructor chain.
#include "game/cControllerStateSetsImpl.h"

cControllerStateSet1 gControllerStateSet1;
cControllerStateSet2 gControllerStateSet2;
cPointerControlStateSet gPointerControlStateSet;
cStickControlStateSet gStickControlStateSet;

extern "C" void* controllerStateSetGet1() {
    return &gControllerStateSet1;
}

extern "C" void* controllerStateSetGet2() {
    return &gControllerStateSet2;
}

extern "C" void* controllerStateSetGet3() {
    return &gPointerControlStateSet;
}

extern "C" void* controllerStateSetGet0() {
    return &gStickControlStateSet;
}
