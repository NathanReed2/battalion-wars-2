// The map HUD component with two views
// and its two entries of five elements.
#ifndef GAME_CHUDMAP_H
#define GAME_CHUDMAP_H

#include "game/cHUDMenuPage.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"

class cHUDCapturePointList;
class cHUDMapObjectCollector;
class cUnit;
struct sCrosshairLines;
struct sShort2;
struct sHUDCapturePointSlot;
struct sHUDCapturePointUnit;
struct sVec2;

struct sMapView;
class cSprite;
class cHUD;
class cHUDVariables;
class cHUDRadar;
class cHUDCursor;
class cGridBlockerPoolEntry;

extern const sVec2 kVec2Zero;

// One element of an entry.
struct sHUDMapGroupIcon {
    sHUDMapGroupIcon() {
        reset();
    }
    void reset() {
        mpSprite = 0;
        mId = -1;
        mUnitCount = 0;
        mPosC = kVec2Zero;
        mPos14 = kVec2Zero;
        mPos1C = kVec2Zero;
        mNameTextId = -1;
    }
    ~sHUDMapGroupIcon();                            // inline, defined in cHUDMap.cpp

  cSprite* mpSprite;                    // the sprite of the unit
  s32 mId;                             // -1: free
  s32 mUnitCount;                           // the count of units of the group
  sVec2 mPosC;
  sVec2 mPos14;                        // copies the entry's first position
  sVec2 mPos1C;                        // copies the entry's second position
  s32 mNameTextId;                           // the group's name text id
};

// Five elements, three positions and a sprite.
struct sHUDMapArmyEntry {
    sHUDMapArmyEntry();
    ~sHUDMapArmyEntry();                           // inline, defined in cHUDMap.cpp

    int findElement(int id);                        // its index, -1 when none
    void resetElements();
    int firstFreeElement();                         // the index of the first element with no id, -1 when none

  sHUDMapGroupIcon mElems[5];
  s32 mArmy;                           // -1 from the constructor; stores the army
    sVec2 mPosCC;
    sVec2 mPosD4;
    sVec2 mPosDC;
    cSprite* mpSprite;
};

// The object that mpStepper points to: only its 16-byte block is known.
struct sHUDMapSelection {
  u8 pad_00[0x60];
  sVec2 mPosition[2];
};

class cHUDMap : public cHUDMenuPage {
public:
    cHUDMap(int value, cHUD* hud, cHUDVariables* variables);
    virtual ~cHUDMap();
    virtual void releaseTargets();                            // updates both views
    virtual void render();
    virtual void show(s8 flag, bool feedback);
    virtual void hide(s8 flag, bool feedback);
    virtual bool isHidden();
    virtual void updatePage();

  u32 mFlags40;                        // bit 0 set: render and update do nothing (set by the constructor)
  u32 mCount44;                        // how many objects the visitor has collected
  void* mpCollected[0x100];
  sHUDMapSelection* mpSelected;       // copies its 16-byte block
  u32 mpLocalUnit;                        // the local unit too
  u8 pad_450[8];
  u32 mSelectionState;
  f32 mViewTurn;                        // the views' turn
  sMapView* mpViews[2];
  sVec2 mPos468;
  cHUDRadar* mpMapView;            // hudGetMapView of the HUD
  cHUDCursor* mpCursor;             // hudGetCursor of the HUD
  cHUDVariables* mVariables;
  f32 mViewOpenTime;
  f32 mOpenTimerB;
  f32 mOpenTimerC;
  f32 mOpenTimerD;
  f32 mOpenElapsed;
  cSprite* mpSprites[4];              // HUD widgets 0xC, 0xD, 3 and 0xD3
  u8 mbClosing;
  sVec2 mPos4A4;
  sU8Color mColour4AC;                // white from the constructor
  cGridBlockerPoolEntry* mpCycled;             // the building element stepped to last
  f32 mPointerDistance;
  sVec2 mSelectedPos[2];                   // gOrigin from the constructor
  f32 mZoomSpeed;
  u8 mbViewsRendering;
  f32 mStartFactor;
  f32 mStartOffsetX;
  f32 mStartOffsetY;
  sHUDMapArmyEntry mEntries[2];
  u8 pad_6AC[4];
};

extern "C" {
bool capturePanelFindFreeSlot(cHUDCapturePointList* self, int* index);
bool capturePanelSlotHasPassengersOrNoPoint(void*, sHUDCapturePointSlot* slot);
bool hudIsSlotButtonDownOnLocalPlayer(cHUDMap* self, int index);
bool mapHudShowsUnit(cHUDMapObjectCollector* self, void* part);
cSprite* capturePanelGetArmyWidget(cHUDCapturePointList* self, sHUDCapturePointUnit* unit);
cUnit* mapHudFindObjectNearCursor(cHUDMap* self);
f32 hudGetControllerAxis(cHUDMap* self, int index);
int mapEntryAddGroup(sHUDMapArmyEntry* entry, cUnit* unit);
sHUDCapturePointSlot* capturePanelFindSlot(cHUDCapturePointList* self, void* unit);
u32 capturePanelGetSlotBuildingSprite(void*, u32* id);
u32 capturePanelGetSlotColour(void*, sHUDCapturePointSlot* slot);
u32 capturePanelGetSlotTypeIcon(void*, u32* id);
void capturePanelCompactSlots(cHUDCapturePointList* self);
void capturePanelFillSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot, int taken, sHUDCapturePointUnit* unit, int isNew);
void capturePanelPlaySlotSounds(cHUDCapturePointList* self, sHUDCapturePointSlot* slot);
void capturePanelResetSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot);
void capturePanelSlideSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot, int index);
void capturePanelUpdateFade(cHUDCapturePointList* self);
void capturePanelUpdateSlotColours(cHUDCapturePointList* self, sHUDCapturePointSlot* slot);
void capturePanelUpdateSlotTimers(cHUDCapturePointList* self, sHUDCapturePointSlot* slot);
void capturePanelUpdateSlotWave(cHUDCapturePointList*, sHUDCapturePointSlot* slot);
void crosshairLinesSetPosition(sCrosshairLines* self, const sVec2* pos);
void crosshairLinesSetPositionAndWindow(sCrosshairLines* self, const sVec2* pos, const sShort2* from, const sShort2* to, int a, int b);
void crosshairLinesRefresh(sCrosshairLines*);
void mapHudUpdateCursor(cHUDMap*);
void mapHudApplyZoomState(cHUDMap* self);
void mapHudCheckSelectButton(cHUDMap* self);
void mapHudDrawOverlay(cHUDMap*);
void mapHudDrawCursor(cHUDMap*);
void mapHudScaleViewByZoom(cHUDMap*);
void mapHudScaleViewByCloseTimer(cHUDMap*);
void mapEntryPrepareElement(sHUDMapGroupIcon*);
void hudCollectWorldObjects(cHUDMap* self);
void hudCopyFirstViewPairToSecondView(cHUDMap* self);
void hudDrawEntryFrame(sHUDMapArmyEntry* self);
void hudDrawEntrySprite(sHUDMapArmyEntry* self);
void hudDrawLocalAndPeerEntries(cHUDMap* self);
void hudDrawRecordLines(sCrosshairLines* self);  // cHUDMap
void hudInitLocalAndPeerEntries(cHUDMap* self);
void hudSetMapViewZoomFromLevel(cHUDMap* self);
void mapEntryCountGroups(sHUDMapArmyEntry* entry);
void mapEntryDraw(sHUDMapArmyEntry* self);
void mapEntryDrawElement(sHUDMapGroupIcon* elem);
void mapEntryPlaceElements(sHUDMapArmyEntry* self);
void mapEntryUpdate(sHUDMapArmyEntry* entry);
void mapHudCreateView(cHUDMap* self, int index);
void mapHudCycleCapturePoints(cHUDMap* self);
void mapHudFollowCursor(cHUDMap* self);
void mapHudPan(cHUDMap* self);
void mapHudRenderViewsToTarget(cHUDMap* self);
void mapHudScaleViewByOpenTimer(cHUDMap* self);
void mapHudSetViewSprites(cHUDMap* self, int a, int b, int c);
void mapHudStartCloseTimers(cHUDMap* self);
void mapHudStartOpenTimers(cHUDMap* self);
void mapHudUpdateOpenTimers(cHUDMap* self);
void mapHudUpdateSelectedPos(cHUDMap* self);
void mapHudUpdateViewPosition(cHUDMap* self);
void mapHudUpdateViewScale(cHUDMap* self);
void screenMapXToWideScreen(void*, f32* value);
void valueClamp01(void*, f32* value);
void vec2KeepOnSideOfLimit(void*, sVec2* pos, const sVec2* limit, const sVec2* dir);
}

#endif
