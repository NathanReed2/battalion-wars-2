// The cursor state of a local player's controller: up to 36 slots, each an item id the HUD offers with the widget
// made for it. A page (cPage) built from
// the player's army lists the items; the slots are sorted by id and the HUD entity gets one widget per slot.
// The rest answers the HUD entity's queries (kind, mode, the selected unit) and sends its prompts.
#ifndef GAME_CUNITGROUPSELECTOR_H
#define GAME_CUNITGROUPSELECTOR_H

#include "game/cObjectIdRef.h"
#include "game/sBindingSlot.h"
#include "game/cPage.h"
#include "game/cPlayerCarrierPageSource.h"
#include "game/cUncarriedPageSource.h"

class cHUD;
class cUnit;
class cHUDUnitSelector;
class cPlayerController;
class cHUDWidgetItem;

class cUnitGroupSelector {
public:
    cUnitGroupSelector(cPlayerController* controller);
    void reset();
    void build();
    void createSlotItems();
    void createItem2();
    void createItem1();
    void collectSlots();
    void hideUnusedSlots();
    bool hasId(u8 id);
    s8 findSlot(u8 id);
    bool hasSlot(u8 id) { return findSlot(id) >= 0; }
    void update();
    void disable();
    void enable();
    void updateItems();
    void updateSlotItems();
    void updateItem2();
    void updateItem1();
    void refreshIds();                          // copies the slots' ids, rebuilds the widgets when they changed
    void shutdown();
    cObjectIdRef getSelectedId() const;
    cUnit* queryTarget(const void* position);
    int findPrompt(int id);                     // how many units the widget for a control id marks (widgetCountMarkers)
    void setSelected(cUnit* unit, bool notify);
    void clearSelected();
    s8 getKind();
    s8 getMode();
    s8 getTargetFlag();
    void startFeedback(int mode);
    int sendKind3(s8 a, s8 b, s8 c, s8 d, bool feedback);
    int sendKind4(s8 a, s8 b, s8 c, s8 d, bool feedback);
    int getZeroA(bool);
    int getZeroB(bool);
    void sendKind1(s8 a, s8 b);
    void sendKind2(s8 a, s8 b);
    void sendKind0(s8 a, s8 b);
    void showCurrent();
    void setFlag276(bool on);
    void setFlag277(bool on);
    void setFlag278(bool on);
    void startIfEnabled();
    cPageRef createPage(cPageSource* source, cPageRef* parent);

  sBindingSlot mSlots[36];
  cHUDWidgetItem* mpItem1;              // made by createItem1 (widget mode 1, id -3)
  cPlayerCarrierPageSource mSource1;
  cHUDWidgetItem* mpItem2;              // made by createItem2 (widget mode 2, id -2)
  cUncarriedPageSource mSource2;
  s8 mIds[36];                        // the slots' ids as refreshIds copies them
  bool mBuilt;                        // the widgets exist
  bool mEnabled;
  bool mFlag276;                      // cleared by update, set by setFlag276
  bool mFlag277;
  bool mFlag278;
  u8 pad_279[3];
  int mCount;                         // slots in use
  int mScrollOffset;
  int mPageCount;                     // the page's slot count
  bool mDirty;
  u8 pad_289[3];
  cUnit* mpSelected;                  // the unit the prompts show (setSelected)
  cHUD* mpHUD;
  cHUDUnitSelector* mpEntity;             // the HUD's unit selector
  cPlayerController* mpController;
  cPageRef mPage;              // built from the army (update); the parent of the other pages
  cPageRef mPage2;             // built from mSource2
  u32 mSelectedSlot;
};

#endif
