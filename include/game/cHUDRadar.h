// A HUD component with a map view: it keeps up to 32
// object ids with a colour and a value each, draws them on the view object it owns and runs
// a timer that toggles a flag when it reaches its bound.
#ifndef GAME_CHUDRADAR_H
#define GAME_CHUDRADAR_H

#include "game/gtypes.h"
#include "game/net/cHUDComponent.h"
#include "game/cObjectId.h"
#include "game/net/sVec2.h"
#include "game/sU8Color.h"
#include "game/sMapView.h"

class cRadarBlip;

struct cObjectId;
class cSprite;
class cUnit;
struct sReticuleBar;
struct sU8Color;
struct sVec2;
struct sVector4;

class cHUD;
class cHUDVariables;
class cNetObject;

extern s32 gNoObject[2];

// a radar slot's object id, gNoObject word 0 while free
struct sRadarId {
    sRadarId() : mValue(gNoObject[0]) {}
    s32 mValue;
};

class cHUDRadar : public cHUDComponent {
public:
    cHUDRadar(cHUD* hud, cHUDVariables* variables);
    virtual ~cHUDRadar();
    virtual void render();
    virtual void update();
    virtual void renderToTarget();                            // redraws the view object inside a saved screen state
    virtual void drawView();                            // the view object's

  s32 mFanTargetId;                          // gNoObject word 0 from the constructor
  sVec2 mCentre;
  sVec2 mViewSize;
  f32 mRange;
  u8 mbZooming;
  u8 mbFanShown;
  sRadarId mIds[32];
  sU8Color mColours[32];
  s32 mValues[32];
  s32 mMaxMarkers;                        // 32 from the constructor
  void* mpWidget1D0;                  // cHUD::getWidget(0x9A)
  void* mpWidget1D4;                  // cHUD::getWidget(0x0B)
  cHUDVariables* mpVariables;         // the constructor's second argument
  sMapView* mpView;               // the map view object
  u8 mVisible;                        // 1 from the constructor; render draws only while set
  u8 pad_1E1[3];
  f32 mBeepInterval;                  // seconds between the lock beeps, shorter when nearer
  f32 mBeepTimer;
  f32 mLastBeep;                      // game time of the last lock beep
  u8 mbLocked;
  u8 pad_1F1[3];
  f32 mTimer;                         // seconds, from 0 to its bound
  bool mToggle;                        // flipped each time the timer reaches the bound
  cNetObject* mpPartner;              // update: the other co-op player's object, shown on the radar edge
  u8 mbPartnerInRange;
};

extern "C" {
cSprite* hudGetBuildingRadarIcon(cUnit* unit);
cSprite* hudGetUnitMapMarker(cUnit* unit, int index);  // the unit's map marker
void hudPlaceViewObject(cHUDRadar* self);
void hudRemoveObjectColour(cHUDRadar* self, const cObjectId* id);
void hudSetObjectColour(cHUDRadar* self, const cObjectId* id, const sU8Color* colour, int value);
void hudUpdateToggleTimer(cHUDRadar* self);
void mapComponentDrawBlips(cHUDRadar* self, const sVector4* pos, const sVec2* heading);
void mapComponentDrawFrame(cHUDRadar* self);
void mapComponentDrawObjectFan(cHUDRadar* self, const sVec2* heading);
void mapComponentDrawOwnMarker(cHUDRadar* self);
void mapComponentDrawSideBlips(cHUDRadar* self, const sVector4* pos, const sVec2* heading, u32 side);
void mapComponentUpdateLockBeep(cHUDRadar* self);
void reticuleDrawPowerBar(f32 percent, sReticuleBar* bar, const sVec2* pos, int state, int flag);  // cHUDRadar: draws the bar
void mapComponentDrawBlip(cHUDRadar* self, cRadarBlip* __restrict entry, const sVec2* heading, sVec2* delta);
}

#endif
