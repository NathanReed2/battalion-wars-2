// Base of the HUD widgets that mark a group of units (subclasses in
// cHUDUncarriedMarkerGroup.h / cHUDPlayerUnitMarkerGroup.h); a HUD component (cHUDComponent) whose virtuals the HUD entity
// calls. The widget takes a pool list of markers (cHUDUnitMarker) from the manager (cHUDUnitMarkerManager).
#ifndef GAME_CHUDUNITMARKERGROUP_H
#define GAME_CHUDUNITMARKERGROUP_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"
#include "game/sGUIState.h"

struct sVector4;

class cHUDPlayerUnitMarkerGroup;
struct sVec2;

class cHUDUnitMarkerPoolList;
class cHUDUnitMarker;
class cHUDUnitSelector;
class cUnit;
class cSprite;
struct sSpriteBounds;

// The layout record the widgets are made with: positions and sizes of the markers.
struct sWidgetLayout {
  u8 pad_000[0xD0];
  f32 mHoldTime;                  // the widget's timer after it was shown
  sVec2 mPos;
  u8 pad_0DC[0xE4 - 0xDC];
  sVec2 mOwnSpriteScale;           // the own unit's sprite
  u8 pad_0EC[0x104 - 0xEC];
  sVec2 mCBStackPos;
  sVec2 mCBStackSpacing;
  sVec2 mCBPlayerStackPos;
  sVec2 mCBPlayerStackSpacing;
  sVec2 mHealthPos;               // the own unit's health bar, from the widget's position
  sVec2 mHealthScale;             // and its scale (x)
  sVec2 mBoxSize;                  // the box sprite's scale while the widget is not shown
  sVec2 mBoxSizeShown;             // and while it is (mbSelected)
  sVec2 mFrameSize;                // the frame sprite's scale (times mScaleFactor)
  sVec2 mIconScale;                // the army's icon
  sGUIColour mBoxColourShown;
  sGUIColour mBoxColour;
  sGUIColour mColourEmpty;           // without a marker of the shown army
  sGUIColour mFrameColourShown;
  sGUIColour mFrameColour;
  u8 pad_168[4];
  sVec2 mMarkerPairs[8];          // copied into every marker
  sGUIColour mMarkerBarColour;       // markerDrawHealthBar: a marker's health bar (its alpha always)
  sGUIColour mMarkerBarColourSelected; // and the bar's colour while the unit is selected
  sVec2 mPlayerMarkerPairs[8];          // copied instead in some layouts
};

class cHUDUnitMarkerGroup : public cHUDComponent {
public:
    cHUDUnitMarkerGroup(sWidgetLayout* layout, cHUD* hud, int a, int b);
    virtual ~cHUDUnitMarkerGroup();
    virtual void render();
    virtual void update();
    virtual int moveSelection(int, s8, s8);
    virtual void show();
    virtual void hide();
    virtual void layoutMarkers(int);
    virtual int isSelectable();                       // (cHUDUnitSelector: mCount != 0)
    virtual s8 getGroupType();                        // the kind id
    virtual void startPulse();                      // tail-calls it
    virtual void startFlash(int);                   // called with 1 on the widgets it hides
    virtual int areUnitsFollowing();                       // returns it
    virtual int areUnitsInactive();                       // tests it
    virtual int areUnitsAttacking();
    virtual int needsLeftArrow();
    virtual int needsRightArrow();
    virtual cUnit* getUnitOfArmy(int army);              // the unit of the first marker of that army
    virtual int isSelectFadeActive();
    virtual void updateMarkers();
    virtual void updateAnimations();
    virtual void updateShake();
    virtual void updatePulse();
    virtual void slidePosition();
    virtual void updateFlash();
    virtual void updateSelectTimer();
    virtual void updateFrameScale();
    virtual void renderMarkers();
    virtual void drawBox();
    virtual void drawSharedStateIcon();
    virtual void drawName();
    virtual void drawBlink();
    // draws sprite at pos with scale and colour (copies), tinted by mState with mBlinkBrightness (2: red, 1: faded, 3: blue)
    virtual void drawSprite(cSprite* sprite, sVec2 pos, sVec2 scale, sGUIColour colour, sSpriteBounds* bounds);
    virtual void updateHideTimer();
    virtual void clampToLimit(sVec2* pos, const sVec2* limit, const sVec2* dir);
    virtual void copyMarkerLayout();
    virtual sVec2 getMarkerStep();
    virtual sVec2 getMarkerStartOffset();
    virtual void selectPromptedMarker();
    virtual void drawFrame();
    virtual void drawLeftArrow();
    virtual void drawRightArrow();
    virtual void getFrameColour(sU8Color* colour);      // the colour of the widget's frame
    virtual int areUnitsInSameState();
    virtual const wchar_t* getUnitName(cUnit* unit);
    virtual int getArmyWidgetId(int base);

  cHUDUnitMarkerPoolList* mpList;            // taken from the manager by the constructor, given back by the destructor
  cHUDUnitMarker* mpSelected;        // a marker of the list
  u8 mbHidden;
  u8 mFlag39;
  u8 mbKeepOnScreen;
  u8 mbSelected;
  sWidgetLayout* mpLayout;
  cHUDUnitSelector* mpEntity;          // cHUD::getUnitSelector()
  f32 mTimer;
  int mCount;                      // markers made
  int mKind;
  int mpBoxSprite;
  int mWidgetKind;                      // 1 for the widgets the entity renders
  f32 mShakeTimer;
  f32 mShakeOffsetY;
  f32 mPulseTimer;
  f32 mPulseScale;
  int mState;
  f32 mBlinkTimer;
  f32 mBlinkFraction;
  f32 mBlinkBrightness;
  u8 mbFlashAttackOrder;
  u8 mbFlashCallOrder;
  u8 mbFlashMoveOrder;
  u8 pad_7B;
  u8 mFrameBounds;                       // the sprite bounds the frame is drawn with
  u8 pad_7D[3];
  sVec2 mFrameBoundsMin;
  sVec2 mFrameBoundsMax;
  u8 mbFrameHovered;
  u8 pad_91[3];
  f32 mSelectFade;
  f32 mArrowScale;
  f32 mFrameAlpha;
  int mColumn;
  int mPrevColumn;
  f32 mScaleFactor;
  cSprite* mpSkipSprite;            // the arrows are not drawn when it is this sprite
  void* mpOwnUnit;
};

extern "C" {
int hudOwnArmyWidgetId(int base);
int markerWidgetHasMixedUnitState(cHUDUnitMarkerGroup* widget, int wanted);
int markerWidgetIsUnitOfShownArmy(cHUDUnitMarkerGroup* widget, cUnit* unit);
int markerWidgetSelectNext(cHUDUnitMarkerGroup* widget, int wrap);
int markerWidgetSelectPrevious(cHUDUnitMarkerGroup* widget, int wrap);
u8 markerWidgetHasNoMarkerOfArmy(cHUDUnitMarkerGroup* widget, int army);
void markerGroupPostUpdate(cHUDUnitMarkerGroup*);
void hudDrawPlayerHealthBar(cHUDPlayerUnitMarkerGroup* widget);
void hudDrawPlayerPanel();
void hudDrawPlayerPanelFlashes(cHUDPlayerUnitMarkerGroup* widget);
void hudDrawPlayerUnitElement(cHUDPlayerUnitMarkerGroup* widget);
void hudDrawPlayerUnitName(cHUDPlayerUnitMarkerGroup* widget);
void hudDrawSharedStateMarker(cHUDUnitMarkerGroup* widget);
void hudMarkerGroupSyncShown(cHUDUnitMarkerGroup* widget);
void hudUnitMarkerGroupStartShake(cHUDUnitMarkerGroup* widget);
void hudUnitMarkerGroupUpdateKind(cHUDUnitMarkerGroup* widget);
void markerDrawHealthBar(cHUDUnitMarker* marker);
void markerDrawUnitIcon(cHUDUnitMarker* marker);
void markerWidgetSelectFirstOfShownArmy(cHUDUnitMarkerGroup* widget);
void markerWidgetStartFade(cHUDUnitMarkerGroup* widget, f32 time, int mode, int reset);
void vec2ClampToLimit(void*, sVec2* pos, const sVec2* limit, const sVec2* dir);
void* markerWidgetFindFirstUnitElement(cHUDUnitMarkerGroup* widget);
cUnit* widgetFindNearestUnit(cHUDUnitMarkerGroup* widget, const sVector4* position);  // the unit of the widget nearest to the position
int widgetCountMarkers(cHUDUnitMarkerGroup* widget);  // the markers of the widget that are of the shown army
void markerWidgetSetSelected(cHUDUnitMarkerGroup* widget, u8 on);
}

#endif
