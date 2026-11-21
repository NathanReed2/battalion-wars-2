// The HUD's menu component: five
// pages (map, ...) of which one is shown, a message page, and a cGUIControllerBlip.
#ifndef GAME_CHUDPAUSEMENU_H
#define GAME_CHUDPAUSEMENU_H

#include "game/cGUIControllerBlip.h"
#include "game/net/cHUDComponent.h"
#include "game/sGUIState.h"

class cHUDPausePage;
class cItemListGroup;
class cHUDPauseMenuGroup;
struct sHUDMenu;
struct sHUDTextBar;
struct sVec2;

class cHUDMenuPage;
class cHUDVariables;
class cHUDMap;

class cHUDPauseMenu : public cHUDComponent {
public:
    cHUDPauseMenu(cHUD*, int);
    virtual ~cHUDPauseMenu();
    virtual void releaseTargets();
    virtual void render();
    virtual void update();

    cHUDVariables* variables() { return reinterpret_cast<cHUDVariables*>(mpVariables); }

  int mpVariables;                          // the HUD's cHUDVariables (the constructor's third argument)
  cHUDMenuPage* mpPages[5];            // indexed by mPage
  cHUDMap* mpMap;                 // the same object as mpPages[0]
  int mFrameState;                          // sets it
  u8 mbMenuOpen;
  s8 mPage;                            // the shown page, 2 from the constructor
  s8 mPageChange;
  s8 mNextPage;                        // -1 for none
  u8 mbClosing;
  u8 pad_55[3];
  f32 mFadeTimer;
  f32 mFrameFadeTimer;
  u8 mbLeaving;
  u8 pad_61[3];
  f32 mSavedSfxVolume;
  u8 mbOpenSoundPending;
  bool mOpen;                          // cHUD's menu is open while it is set
  u8 mbRequestPending;
  u8 mbRequestMap;
  sGUIBounds mBounds6C;                // (constructor) two areas, cleared
  sGUIBounds mBounds84;
  u8 mbOpenedOnMap;
  u8 mBlank;                           // ToggleBlankPauseScreen
  u8 pad_9E[2];
  cGUIControllerBlip mBlip;            // its mPending is set when the cursor first touches a HUD item
};

extern "C" {
void hudMenuSwitchToPage(cHUDPauseMenu*, int);
void hudMenuSetBlank(cHUDPauseMenu*, bool);
bool hudMenuActOnSelection(cHUDPausePage* self);
void hudMenuClose(sHUDMenu* menu, int flag, int);
void hudMenuDrawGroupDivider(cHUDPauseMenuGroup* self);
void hudMenuDrawText(cHUDPauseMenu* self, const sVec2* pos, u32 textId, int right, int);
void hudMenuOpen(cHUDPauseMenu* self, int flag, int);
void hudMenuUpdateControls(cHUDPauseMenu* self);
void hudMenuUpdateListSwitch(cHUDPausePage* self);
void hudPauseMenuSetFrameState(cHUDPauseMenu* self, int value);
void listGroupMoveToPos(cItemListGroup* self, const sVec2* pos);
void listGroupPutListAtOffset(cItemListGroup* self, u32 index, const sVec2* offset);
void listGroupSetPositionData(cItemListGroup* self, u32 index, f32 value, const sVec2* pos, int number);
void menuForwardToMapPage(cHUDPauseMenu* self, int a, int b, int c);
void menuForwardToMessagePage(cHUDPauseMenu* self, u16 text, u32 style, void* emitter, int a);
void menuGoToNextPage(cHUDPauseMenu* self);
void menuGoToPreviousPage(cHUDPauseMenu* self);
void menuWrapPageNumber(cHUDPauseMenu* self);
void pauseMenuRenderMapToTarget(cHUDPauseMenu* self);
void pauseMenuSetMapZoomFromLevel(cHUDPauseMenu* self);
void slotDrawThreeSpriteBarAndText(sHUDTextBar* slot);
void slotGroupMoveToPos(cHUDPauseMenuGroup* self, const sVec2* pos);
}

#endif
