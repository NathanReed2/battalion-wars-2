// Reflected class.
#ifndef GAME_CHUD_H
#define GAME_CHUD_H

#include "game/cEntity.h"
#include "game/cHandleBase.h"
#include "game/cObjectId.h"

struct sVec2;

class cUnit;

struct cObjectId;
struct sU8Color;

class cSprite;
class cHUDUnitSelector;
class cOrderUnit;
class cPlayerController;
class cHUDComponent;
class cHUDMessageBox;
class cHUDCursor;
class cHUDVoiceMessageBox;
class cHUDSkipPrompt;
class cHUDRadar;
class cHUDTimer;
class cHUDCapturePointList;
class cHUDPopupBox;
class cHUDModalList;
class cHUDInteractionPrompt;
class cHUDSoundBlock;
class cHUDTutorial;
class cHUDVariables;
class cPanelSprites;
struct cObjectCreateArgs;
class cTypeList;

// The HUD's menu, open while mOpen is set.
struct sHUDMenu {
  u8 pad_00[0x69];
  bool mOpen;
  u8 pad_6A[0x9D - 0x6A];
  u8 mbTutorialPause;                       // cGlobalScriptEntity tests it
  u8 pad_9E[0xB4 - 0x9E];
  u8 mBlipPending;                       // set to 1 when the cursor first touches a HUD item
};

// The HUD's handle member: a member struct derived from cHandleBase.
struct sHUDHandle : public cHandleBase {
};

// The HUD. The reflected members (mHUDNumber ... mVOMusicDuckerControl)
// carry the names of the property registration.
class cHUD : public cEntity {
public:
    REFLECT_DECLARE(cHUD)

    cHUD();
    virtual ~cHUD();
    virtual void onLevelLoaded();                      // makes the components when the level settings hold this HUD

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    cSprite* getWidget(int id);                 // layout element by id
    cHUDUnitSelector* getUnitSelector();                  // returns mpEntity
    int remapWidgetId(int);                     // (id)
    void releaseComponents();                   // calls the release function of every component
    void clearComponents();
    void attachPlayer();                        // takes the player's controller
    void update();                              // runs the components
    void render();                              // draws the components

    static cTypeList sBaseTypes;

  cHUDComponent* mpComponents[13];  // the components by slot; onLevelLoaded makes them. Slots 2, 6, 4, 1, 7, 5, 12, 3, 8, 9, 10, 0, 11 hold mpPanel ... mpTargetPrompt below
  cHUDMessageBox* mpPanel;           // sHud::mpPanel is the same field
  cHUDUnitSelector* mpEntity;
  cHUDCursor* mpCursor;          // the cursor (slot 4)
  cHUDVoiceMessageBox* mpMessageBox;
  cHUDRadar* mpMapView;
  void* mpReticule;                   // slot 12
  cHUDVariables* mVariables;       // property mVariables; made by onLevelLoaded
  cHUDTutorial* mpTutorial;         // the tutorial (the Lua names of its callers: SetTutorialItemSolid, ActivateTutorialWarning ...)
  sHUDMenu* mpMenu;                // cHUDPauseMenu, slot 1; partial view sHUDMenu
  cHUDTimer* mpTimer;
  cHUDCapturePointList* mpCapturePointList;           // update sets its mShown
  cHUDPopupBox* mpPopupBox;
  cHUDModalList* mpModalList;
  cHUDSkipPrompt* mpSkipPrompt;
  cHUDInteractionPrompt* mpTargetPrompt;
  cHUDSoundBlock* mSoundBlock;
  cPanelSprites* mPanelSprites;    // the layout: getWidget looks the elements up in it
  s32 mHUDNumber;                  // eHUDs; indexes gPlayerControllers->mpPlayer in single player; returns it; cHUDUnitMarkerGroup uses it, 0 in a network game
  u8 mbComponentsVisible;                       // 1 from the constructor; also sets every component's visible flag
  u8 mbPlayerAttached;                       // set once attachPlayer found the controller; update and render do nothing before
  u8 pad_92[2];
  cOrderUnit* mpOwnUnit;
  cPlayerController* mpController;
  bool mRenderOptional;            // RenderOptionalHUDComponent
  bool mMultiplePlayerArmies;      // SetHUDMultiplePlayerArmies
  u8 pad_9E[2];
  f32 mNotSpeechVolumeModifier;    // 1.0 from the constructor
  f32 mVOMusicDuckerControl;       // 0.75 from the constructor; the player's music volume: SetMusicVolume scales by it
    sHUDHandle mHandle;
    u8 mMissileLaunchKind;                       // three groups of timed values
    u8 pad_B1[3];
    f32 mMissileWarningFraction;                      // sets it, reads it
    u8 mMissileLaunchDodge;
    u8 pad_B9[3];
    f32 mMissileLaunchFlashTime;                      // game time of the last set (gGameTime)
    u8 mbMissileGoneLocked;
    u8 pad_C1[3];
    f32 mMissileGoneWarningFraction;
    f32 mMissileGoneFlashTime;                      // game time of the last set; 0 while the group is free
    u8 mbGuidedHitTorpedo;
    u8 pad_CD[3];
    f32 mGuidedHitFlashTime;                      // game time of the last set; 0 while the group is free
};

extern "C" {
cHUD* hudGetByPlayerIndex(int player);
void hudSetComponentsRenderEnabled(cHUD* hud, int visible, int only);
bool hudIsMapMenuOpen(cHUD* hud);
cHUDCursor* hudGetCursor(cHUD* hud);
cHUDRadar* hudGetMapView(cHUD* hud);
f32 hudGetGuidedHitFlash(cHUD* hud, u8* a);
f32 hudGetMissileGoneFlash(cHUD* hud, u8* a, f32* b);
f32 hudGetMissileLaunchFlash(cHUD* hud, u8* a, u8* b);
f32 hudGetMissileWarningFraction(cHUD* hud);  // cHUD
int hudIsAnyMenuOpen();
int hudSkipPromptGetShowCursor(cHUD* hud);
void hudAddRadarEdgeObject(cHUD* hud, cObjectId object, const sU8Color& colour, int a);
void hudClearGuidedHitFlash(cHUD* hud);
void hudClearMissileGoneFlash(cHUD* hud);
void hudClearMissileLaunchFlash(cHUD* hud);
void hudRemoveRadarEdgeObject(cHUD* hud, cObjectId object);
void hudSetComponentRenderEnabled(cHUD* hud, int component, bool on);
void hudSetMapPageSprite(cHUD* hud, cSprite* sprite, int a, int b);
void hudSetValueOfAllComponents(cHUD* hud, int value);
void hudSkipPromptSetShowSent(cHUD* hud, u32 value);
void hudSkipPromptSetShowSkip(cHUD* hud, u32 value);
void hudActivateSelection(cHUD* hud);
void hudDeactivateSelection(cHUD* hud);
void hudResetSelectionTimer(cHUD* hud);
void hudSetCommandIssued(cHUD* hud);
void hudSetMissileWarningFraction(cHUD* hud, f32 value);
void hudSkipPromptSetShowCursor(cHUD* hud, u32 value);
void hudSetStateOfMultiCountWidgets(cHUD* hud, cUnit* unit);
void hudSetStateOfWidgetsOfUnitGroup(cHUD* hud, cUnit* unit);
void hudSetMapZoom(cHUD* hud, f32 zoom);
void hudMenuForwardMessagePage(cHUD* hud, u16 text, u32 style, void* emitter, int a);
void hudRenderMapToTarget(cHUD* hud);
void hudUpdateLocalViews();
u8 hudGetMessageBoxFlag(int player);  // a HUD byte (0 for a missing HUD)
int hudPlaySoundAtCamera(cHUD* hud, int id, int a, int b);
bool hudIsMessageBoxActive(int player);
int hudGetItemState(cHUD* hud, int item);
u32 hudGetMessageBoxEntryCountWithActive(cHUD* hud);
u8 hudGetMessageBoxEntryCount(cHUD* hud);
void hudActivateTutorialWarning(cHUD* hud, bool on);
void hudClearMessageQueue(cHUD* hud);
void hudPostPauseMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, int b);
void hudPostPhoneMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter, bool b, int c);
void hudPostTriggerMessage(cHUD* hud, u16 text, u16 text2, cObjectId subject, u32 style, int a, u32 tenths, void* emitter);
void hudRepositionSkirmishScoreBoxes(cHUD* hud, bool on);
void hudSetItemState(cHUD* hud, int item, int state, f32 value, f32 x, f32 y, f32 scale);
void hudSetTargetPromptEnabled(cHUD* hud, u8 on);
void hudSetTargetPromptMode(cHUD* hud, u32 action);
void hudSetTutorialBButtonState(cHUD* hud, bool on, sVec2 position);
void hudSetTutorialItemSolid(cHUD* hud, int item, bool solid);
void hudSetupPauseTutorialStack(cHUD* hud, bool a, int b, bool c, const cObjectId* object);
bool hudIsPauseFrameActive(cHUD* hud);
void hudOnLevelStart();
void hudTableClear();
}

#endif
