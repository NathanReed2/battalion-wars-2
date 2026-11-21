// An object with a handle whose target answers the kind / flag queries below; what
// cHUD's unit selector getter returns
#ifndef GAME_CHUDUNITSELECTOR_H
#define GAME_CHUDUNITSELECTOR_H

#include "game/cHUDVariables.h"
#include "game/cHUDSelectorMessageBox.h"
#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/net/sVec2.h"
#include "game/cHUDUnitSelectorLists.h"

class cHUDWidgetItem;
class cPageRef;

class cHUDUnitSelector;
class cHUD;
class cUnit;

extern "C" {
s8 hudEntityGetSelectedWidgetGroupType(cHUDUnitSelector* object);
s8 hudGetSelectedWidgetFlag(cHUDUnitSelector* object);
int hudEntityIsSelectedGroupFollowing(cHUDUnitSelector* object);
void hudEntityResetTimerFromConfig(cHUDUnitSelector* entity);
void hudEntitySetList3Mode(cHUDUnitSelector* entity, f32 time, int a, int b);
void hudEntitySetStateOfMultiCountWidgets(cHUDUnitSelector* entity, cUnit* unit);
void hudEntitySetStateOfWidgetsOfUnitGroup(cHUDUnitSelector* entity, cUnit* unit);
}

struct sTargetHandle {
  u8 pad_0[4];
  cHUDUnitMarkerGroup* mpTarget;          // the widget of the selected group
};

// The HUD entity of the command icons (base cHUDComponent), with four
// fixed pool lists of widgets.
class cHUDUnitSelector : public cHUDComponent {
public:
    cHUDUnitSelector(cHUD*, cHUDVariables*);
    virtual ~cHUDUnitSelector();
    virtual void render();
    virtual void update();
    virtual void init();
    virtual int onButton(int, s8, s8, s8, s8);    // cUnitGroupSelector calls it with (kind, a, b, c, d)

  u8 mbInitialised;                           // set by the derived constructors
  u8 mActive;
  u8 pad_31[3];
  cHUDVariables* mpVariables;
  cHUDWidgetItemPoolList mItemList;          // cFixedPoolList of cHUDWidgetItem: the constructor builds the four lists as members
  sTargetHandle* mpHandle;
  cHUDUnitMarkerGroupPoolList mWidgetList;
    cHUDPlayerUnitMarkerGroupPoolList mList3;
    cHUDUncarriedMarkerGroupPoolList mList4;
  u32 mSelectedIndex;                    // 0 from the constructor
  cHUDSelectorMessageBox mMessageBox;            // the message box
  s8 mWidgetCount;                      // the selector handles input only above 3
  s8 mColumnCount;                      // compared with a widget's column minus 1
  u8 pad_15A[2];
  f32 mSelectionTimer;
  s32 mArmy;                       // the army the HUD shows (0: all)
  u8 mbHasTarget;
  u8 mbShown;
  u8 pad_166[2];
  sVec2 mScreenPos;
  sVec2 mIconStartPos;                  // where the icons start (from the layout; another position while the entity is off)
  f32 mTotalWidth;
  u8 mbCommandIssued;
  u8 mbCyclingWidgets;
};

extern "C" {
bool hudEntityHasSelectionElseActivate(cHUDUnitSelector* self);
bool hudEntityIsSecondListReady(cHUDUnitSelector* self);
f32 hudEntityGetTotalWidth(cHUDUnitSelector* self);
s32 hudEntityGetList3Mode(cHUDUnitSelector* self);
void hudEntityAssignArmyToSelectedUnit(cHUDUnitSelector* self);
void hudEntityClampX(cHUDUnitSelector* self);
void hudEntityClearKeepOnScreen(cHUDUnitSelector* self);
void hudEntityCountDownTimer(cHUDUnitSelector* self);
void hudEntityFollowSelection(cHUDUnitSelector* self);
void hudEntityPlaceWidgets(cHUDUnitSelector* self);
void hudEntityStepWidgetFrames(cHUDUnitSelector* self);
void hudEntityStepWidgetFramesBackwards(cHUDUnitSelector* self);
void hudEntityUpdateSelectedWidgets(cHUDUnitSelector* self);
void hudUnitSelectorStartPulse(cHUDUnitSelector* self);
int hudGetPlayerIndex(cHUDUnitSelector* self);
s8 hudGetSelectedWidgetType(cHUDUnitSelector* self);
void hudEntityFlashAttackOrder(cHUDUnitSelector* self);
void hudEntityFlashCallOrder(cHUDUnitSelector* self);
void hudEntityFlashMoveOrder(cHUDUnitSelector* self);
void hudClearWidgets(cHUDUnitSelector* self);
void hudEntityFillItemFromUnitSet(cHUDUnitSelector*, cHUDWidgetItem* item, cPageRef page);
void hudEntitySelectFirstOfShownArmy(cHUDUnitSelector* self);
void hudSelectItemByCursor(cHUDUnitSelector* self);
void hudSelectLastWidgetOfKind(cHUDUnitSelector* self, int kind);
void hudSelectWidgetOfUnitKind(cHUDUnitSelector* self, cUnit* unit);
void hudSetSelectionActive(cHUDUnitSelector* self, int on);
int hudEntityHandleItemButton(cHUDUnitSelector* self, cHUDWidgetItem** __restrict pItem, cHUDWidgetItem**, int button);
}

#endif
