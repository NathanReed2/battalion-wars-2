// HUD components: the capture panel (cHUDCapturePointList) and the map (cHUDMap). The controller screen page and the
// list component before them are their own file.
#include "game/cHUDCursor.h"
#include "game/cHUDControllerScreenPage.h"
#include "game/cHUDPopupBox.h"
#include "game/cLevelSettings.h"
#include "game/net/cGame.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/cSprite.h"
#include "game/cCapturePoint.h"
#include "game/cHUDMapObjectCollector.h"
#include "game/cHUDMap.h"
#include "game/cHUDCapturePointList.h"
#include "game/sMapView.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/net/cControllerWatcher.h"
#include "game/startup_calls.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetObject.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/net/cObjectPoolList.h"
#include "game/sGUIState.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/net/cPlayerInput.h"
#include "game/net/cControlBindingList.h"
#include "game/gameLoop_calls.h"
#include "game/msl_math_calls.h"
#include "MSL/cmath"
#include "game/cViewer.h"
#include "game/gNoObject.h"
#include "game/cAirVehicle.h"
#include "game/cGroundVehicle.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cHUDPauseMenu.h"
#include "game/cFontTable.h"
#include "game/cSceneRenderer.h"
#include "game/cArmyPageSource.h"
#include "game/cPage.h"
#include "game/sPageEntry.h"
#include "game/cSizeClassPool.h"
#include "game/cMemTag.h"
#include "game/net/cPageManager.h"
#include "game/findObject.h"
#include "game/cGridBlockerPoolEntry.h"
#include "game/cGridBlockerPool.h"
#include "game/cBuildingImp.h"
#include "game/net/sProbe.h"
#include "game/cHUDFramedText.h"
#include "game/engine_unit_calls.h"
#include "game/net/cMissionData.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cViewControls.h"
#include "game/hudTargetMarker.h"
#include "game/drawState.h"

extern "C" {
extern f32 gFrameTime;
extern u8 gWideScreen;                         // wide screen
extern u32 gNumLocalViews;                        // number of local views
extern u8 kColourByteCyan[4];                      // the air bar colour
extern u8 kColourByteYellow[4];                      // the highlight colour of the control texts
extern const s32 gPanelItemTextId[1];               // text id of the clickable item (defined in cHUDObjectivesPage)
extern cViewer* gLocalViews[];            // the views of the local players
extern s32 gDrawLayerCount;                        // number of draw layers
extern const f32 kProjectileReachFactor;
u32 installationGetMainBuildingSprite(u32 id);
u32 installationGetTypeIcon(u32 id);
int unitCanDetectInvisOf(cOrderUnit* a, cOrderUnit* b);
int unitIsHostileTo(cOrderUnit* a, cOrderUnit* b);
sVec2 controllerReadPointer(cPlayerController* controller);
void controllerSuppressFire(cPlayerControllerView* player);
u32 unitComputeArmyColour(cUnit* unit);                                       // (returns an sU8Color)
}

static inline f32 lowClamp(f32 value, f32 lo) {
    if (value < lo) {
        value = lo;
    }
    return value;
}

static inline f32 highClamp(f32 value, f32 hi) {
    if (value > hi) {
        value = hi;
    }
    return value;
}

extern cMemTag gLevelTag;                    // memory tag of the HUD
extern cSizeClassPool gHUDPool;                 // the pool of the HUD items
extern u8 kColourByteRed[4];                      // the colour of the capture marker
extern f32 gVideoFrameSeconds;                        // seconds per frame
extern u32 gRetracesPerFrame;                        // frames per update

// the time of one game update (cRenderParams has the same inline)
static inline f32 updateTime() {
    return gVideoFrameSeconds * (f32)gRetracesPerFrame;
}
extern sVec2 gPanelLeftItemOffset;                      // cHUDObjectivesPage
extern const sVec2 gPanelRightItemOffset;

static inline void* operator new(unsigned long size, cSizeClassPool& pool) {
    return pool.alloc(size);
}

#include "game/sVec2Ops.h"
#include "game/cHardwarePad.h"
#include "game/cFont.h"

static inline sGUIColour colourOf(const u8* bytes) {
    sGUIColour colour;
    colour.packed = *(const u32*)bytes;
    return colour;
}

// a colour returned by value (the word through a stack copy)
static inline sU8Color wordColour(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

cHUDCapturePointList::cHUDCapturePointList(cHUD* hud, cHUDVariables* variables) {
    mpHUD = hud;
    mVariables = variables;
    mFade = 1.0f;
}

cHUDCapturePointList::~cHUDCapturePointList() {}

// a capture point event in the point's slot (a free one for a new point; slot 0 is cleared when none is free):
// mode 0 fills it when the HUD player's army took the point or held it before, mode 1 clears it
extern "C" void capturePanelOnPointEvent(cHUDCapturePointList* self, int mode, sHUDCapturePointUnit* unit) {
    cPlayerController* controller = self->mpHUD->mpController;
    sHUDCapturePointSlot* slot = capturePanelFindSlot(self, unit);
    bool lost = false;
    bool taken = false;
    int isNew = 0;
    if (unit->mpPoint && controller) {
        s32 army = controller->mArmy;
        s32 occupant = capturePointGetOccupantArmy(unit->mpPoint);
        taken = occupant == army;
        lost = unit->mHeldByArmy == controller->mArmy;
    }
    if (!slot) {
        int index = 4;
        if (!capturePanelFindFreeSlot(self, &index)) {
            self->mSlots[0].reset();
            capturePanelCompactSlots(self);
        }
        isNew = 1;
        slot = &self->mSlots[index];
    }
    if (mode == 0) {
        if (!taken) {
            if (lost) {
                capturePanelFillSlot(self, slot, 0, unit, isNew);
            }
        } else {
            capturePanelFillSlot(self, slot, 1, unit, isNew);
        }
        slot->mLimit38 = 1.0f;
    } else if (mode == 1) {
        slot->reset();
        capturePanelCompactSlots(self);
    }
}

extern "C" sHUDCapturePointSlot* capturePanelFindSlot(cHUDCapturePointList* self, void* unit) {
    for (int i = 0; i < 5; i++) {
        if (self->mSlots[i].mpUnit == unit) {
            return &self->mSlots[i];
        }
    }
    return 0;
}

// fills a slot for the point: its colours (green when the point's occupant is the HUD unit's army), the unit's
// two values and army widget; a new slot starts at the building screen position, 480 higher
extern "C" void capturePanelFillSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot, int taken, sHUDCapturePointUnit* unit, int isNew) {
    slot->mpUnit = unit;
    slot->mTimer14 = 0.0f;
    slot->mTimer44 = 0.0f;
    slot->mActive = 1;
    slot->mTakenMode = taken;
    sGUIColour colour;
    colour.packed = capturePanelGetSlotColour(self, slot);
    slot->mColour18.rgba = colour.rgba;
    slot->mpBuildingSprite = capturePanelGetSlotBuildingSprite(self, (u32*)slot);
    slot->mpTypeIcon = capturePanelGetSlotTypeIcon(self, (u32*)slot);
    slot->mpArmyWidget = (s32)capturePanelGetArmyWidget(self, slot->mpUnit);
    slot->mArmy = capturePointGetOccupantArmy(unit->mpPoint);
    s32 army = self->mpHUD->mpOwnUnit->mArmy;
    s32 occupant = capturePointGetOccupantArmy(unit->mpPoint);
    if (occupant != army) {
        sGUIColour red;
        red.packed = hudGetRedColour();
        slot->mColour1C.rgba = red.rgba;
    } else {
        sGUIColour green;
        green.packed = hudGetGreenColour();
        slot->mColour1C.rgba = green.rgba;
    }
    if (isNew) {
        slot->mPos24.x = copyOf(self->mVariables->mCBBuildingScreenPos).x;
        slot->mPos24.y = copyOf(self->mVariables->mCBBuildingScreenPos).y - 480.0f;
    }
}

extern "C" u32 capturePanelGetSlotBuildingSprite(void*, u32* id) {
    return installationGetMainBuildingSprite(*id);
}

extern "C" u32 capturePanelGetSlotTypeIcon(void*, u32* id) {
    return installationGetTypeIcon(*id);
}

extern "C" u32 capturePanelGetSlotColour(void*, sHUDCapturePointSlot* slot) {
    int mode = slot->mTakenMode;
    sGUIColour colour;
    colour.rgba.r = gProbeColour[0];
    colour.rgba.g = gProbeColour[1];
    colour.rgba.b = gProbeColour[2];
    colour.rgba.a = gProbeColour[3];
    if (mode == 0) {
        colour.rgba.r = 0x73;
        colour.rgba.g = 0x1E;
        colour.rgba.b = 0x0F;
    } else if (mode == 1) {
        colour.rgba.r = 0x11;
        colour.rgba.g = 0x2C;
        colour.rgba.b = 0x77;
    } else if (mode == 2) {
        colour.rgba.r = 0x79;
        colour.rgba.g = 0x6F;
        colour.rgba.b = 0x14;
    }
    return colour.packed;
}

extern "C" void capturePanelCompactSlots(cHUDCapturePointList* self) {
    for (int i = 0; i < 4; i++) {
        if (!self->mSlots[i].mActive) {
            for (int j = i + 1; j < 5; j++) {
                if (self->mSlots[j].mActive) {
                    self->mSlots[i] = self->mSlots[j];
                    self->mSlots[j].mActive = 0;
                    break;
                }
            }
        }
    }
}

extern "C" bool capturePanelFindFreeSlot(cHUDCapturePointList* self, int* index) {
    for (int i = 0; i < 5; i++) {
        if (!self->mSlots[i].mActive) {
            *index = i;
            return true;
        }
    }
    return false;
}

// One slot's turn in update.
static inline void capturePanelUpdateSlot(cHUDCapturePointList* self, int i) {
    sHUDCapturePointSlot* slot = &self->mSlots[i];
    if (slot->mActive) {
        cCapturePoint* point = self->mSlots[i].mpUnit->mpPoint;
        capturePanelSlideSlot(self, slot, i);
        capturePanelUpdateSlotWave(self, slot);
        capturePanelUpdateSlotColours(self, slot);
        capturePanelPlaySlotSounds(self, slot);
        capturePanelUpdateSlotTimers(self, slot);
        if (slot->mArmy == ((cHUD*)self->mpHUD)->mpController->getArmy() || point->mActive || slot->mTimer44 > 3.0f) {
            capturePanelResetSlot(self, slot);
        }
    }
}

void cHUDCapturePointList::update() {
    capturePanelUpdateFade(this);
    for (int i = 0; i < 5; i++) {
        capturePanelUpdateSlot(this, i);
    }
}

extern "C" void capturePanelResetSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot) {
    if (!capturePanelSlotHasPassengersOrNoPoint(self, slot)) {
        slot->reset();
        capturePanelCompactSlots(self);
    }
}

extern "C" bool capturePanelSlotHasPassengersOrNoPoint(void*, sHUDCapturePointSlot* slot) {
    cCapturePoint* point = slot->mpUnit->mpPoint;
    if (point && point->getPassengerCount() < 1) {
        return false;
    }
    return true;
}

extern "C" void capturePanelUpdateSlotTimers(cHUDCapturePointList* self, sHUDCapturePointSlot* slot) {
    f32 dt = gFrameTime;
    slot->mTimer14 += dt;
    if (slot->mTimer14 > slot->mLimit38) {
        if (capturePanelSlotHasPassengersOrNoPoint(self, slot)) {
            slot->mTimer14 = 0.0f;
        } else {
            slot->mTimer14 = slot->mLimit38;
        }
    }
    dt = gFrameTime;
    slot->mTimer40 += dt;
    if (slot->mTimer40 > slot->mLimit3C) {
        if (capturePanelSlotHasPassengersOrNoPoint(self, slot)) {
            slot->mTimer40 = 0.0f;
        } else {
            slot->mTimer40 = slot->mLimit3C;
        }
    }
    if (capturePanelSlotHasPassengersOrNoPoint(self, slot)) {
        f32 step = gFrameTime;
        slot->mTimer44 = slot->mTimer44 - 6.0f * step;
        slot->mTimer44 = maxByDifference(slot->mTimer44, 0.0f);
    } else {
        f32 step = gFrameTime;
        slot->mTimer44 = slot->mTimer44 + step;
    }
}

// slides the slot toward its place in the list (the building screen position plus index steps of the
// spacing), not past it; there it starts its 0.3 second wave once
extern "C" void capturePanelSlideSlot(cHUDCapturePointList* self, sHUDCapturePointSlot* slot, int index) {
    sVec2 dir = copyOf(self->mVariables->mCBBuildingScreenPos) - slot->mPos24;
    f32 dt = gFrameTime;
    f32 step = 1000.0f * dt;
    if (0.0f != lengthOf(dir)) {
        normalise(dir);
        dir = dir * step;
        slot->mPos24.x = slot->mPos24.x + dir.x;
        slot->mPos24.y = slot->mPos24.y + dir.y;
        sVec2 limit;
        limit.x = copyOf(self->mVariables->mCBBuildingScreenPos).x + (f32)index * copyOf(self->mVariables->mCBBuildingSpacing).x;
        limit.y = copyOf(self->mVariables->mCBBuildingScreenPos).y + (f32)index * copyOf(self->mVariables->mCBBuildingSpacing).y;
        vec2KeepOnSideOfLimit(self, &slot->mPos24, &limit, &dir);
    } else if (!slot->mbArrived) {
        slot->mbArrived = 1;
        slot->mTimer2C = 0.3f;
    }
}

// the slot unit's capture point
static inline cCapturePoint* pointOf(sHUDCapturePointUnit* unit) { return unit->mpPoint; }

// the HUD's own army (its own unit's)
static inline s32 ownArmyOf(const cHUD* hud) { return hud->mpOwnUnit->mArmy; }

// the slot's colours: the frame blinks between the point's occupant army and the army that held it (each
// half of the blink period mLimit3C, set from the flag height while the timer is at 0), faded by the panel; the
// second colour green when the occupant is the HUD unit's army, else red
extern "C" void capturePanelUpdateSlotColours(cHUDCapturePointList* self, sHUDCapturePointSlot* slot) {
    sHUDCapturePointUnit* unit;
    if (!slot || !(unit = slot->mpUnit)) {
        return;
    }
    cCapturePoint* point = pointOf(unit);
    f32 ratio = slot->mTimer40 / slot->mLimit3C;
    f32 phase = ratio - (f32)(int)ratio;
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    if (phase < 0.5f && point) {
        colour = wordColour(armyGetColour(capturePointGetOccupantArmy(point)));
        slot->mbFlashing = 1;
    } else if (phase >= 0.5f && point) {
        colour = wordColour(armyGetColour(unit->mHeldByArmy));
        slot->mbFlashing = 0;
    }
    if (point && 0.0f == slot->mTimer40) {
        if (point->mFlagState == 1) {
            slot->mLimit3C = 0.5f * (1.5f * capturePointGetFlagHeightFraction(point) + 1.5f);
        } else if (point->mFlagState == 0) {
            slot->mLimit3C = 0.5f * (1.5f - 1.5f * capturePointGetFlagHeightFraction(point));
        }
        f32 limit, dt, minimum, d;
        dt = gFrameTime;
        minimum = 10.0f * dt;
        limit = slot->mLimit3C;
        d = limit - minimum;
        slot->mLimit3C = d >= 0.0f ? limit : minimum;
    }
    colour.a = (u8)(colour.a * self->mFade);
    slot->mColour18.rgba.r = colour.r;
    slot->mColour18.rgba.g = colour.g;
    slot->mColour18.rgba.b = colour.b;
    slot->mColour18.rgba.a = colour.a;
    s32 army = ownArmyOf(self->mpHUD);
    s32 occupant = capturePointGetOccupantArmy(unit->mpPoint);
    if (occupant != army) {
        slot->mColour1C.rgba = wordColour(hudGetRedColour());
    } else {
        slot->mColour1C.rgba = wordColour(hudGetGreenColour());
    }
}

// the capture sounds of a shown slot, once per event (unless paused outside a network game): 0x19 when
// the HUD player's army held the point and another army occupies it, 0x18 when the player's army took it
extern "C" void capturePanelPlaySlotSounds(cHUDCapturePointList* self, sHUDCapturePointSlot* slot) {
    if (hudIsPauseFrameActive(self->mpHUD)) {
        return;
    }
    if (cControllerWatcher::get().mPaused && !gGame.mIsNetworkGame) {
        return;
    }
    f32 ratio = slot->mTimer40 / slot->mLimit3C;
    cHUD* hud = self->mpHUD;
    cCapturePoint* point = slot->mpUnit->mpPoint;
    f32 phase = ratio - (f32)(int)ratio;
    if (slot->mpBuildingSprite && hud->getWidget(0x49) && self->mpHUD->getWidget(0xD7) &&
        capturePanelGetArmyWidget(self, slot->mpUnit) && phase >= 0.9f && point) {
        cPlayerController* controller = self->mpHUD->mpController;
        sControllerCameraView* view = controller->mpCamera;
        if (view && !(view->mFlags2B0 & 4)) {
            if (slot->mSoundState == 0 && !point->mActive) {
                s32 army = controller->mArmy;
                if (army == slot->mpUnit->mHeldByArmy && army != (s32)capturePointGetOccupantArmy(point)) {
                    hudPlaySoundAtCamera(self->mpHUD, 0x19, 0, 0);
                    slot->mSoundState = 1;
                } else if (army != slot->mpUnit->mHeldByArmy && army == (s32)capturePointGetOccupantArmy(point)) {
                    hudPlaySoundAtCamera(self->mpHUD, 0x18, 0, 0);
                    slot->mSoundState = 2;
                }
            }
            return;
        }
    }
    slot->mSoundState = 0;
}

extern "C" void vec2KeepOnSideOfLimit(void*, sVec2* pos, const sVec2* limit, const sVec2* dir) {
    if (dir->x > 0.0f) {
        if (pos->x > limit->x) {
            pos->x = limit->x;
        }
    } else if (pos->x < limit->x) {
        pos->x = limit->x;
    }
    if (dir->y > 0.0f) {
        if (pos->y > limit->y) {
            pos->y = limit->y;
        }
    } else if (pos->y < limit->y) {
        pos->y = limit->y;
    }
}

// each shown slot: the frame widget (0x49) placed, the flash (0xD7) while the slot blinks, the slot's two
// sprites, the marker (0xE5) over a point another army occupies, the army widget bobbing on the slot's timer, and the
// point's name under it; all faded by the panel and by the slot's leaving timer
static f32 sFrameScale = 0.75f;
static f32 sFlashScale = 1.0f;
static f32 sSlotIconScale = 0.75f;
static f32 sBadgeScale = 0.75f;
static sVec2 sMarkerScale = {1.35f, 0.0f};
// each colour goes through the one sU8Color c (alpha scaled in place, then setColour by value); the bob's fraction
// is computed before the copy of pos
void cHUDCapturePointList::render() {
    sHUDCapturePointSlot* slot;
    cSprite* icon;
    cSprite* badge;
    cSprite* frame = mpHUD->getWidget(0x49);
    cSprite* flash = mpHUD->getWidget(0xD7);
    cSprite* army;
    cSprite* marker = mpHUD->getWidget(0xE5);
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    u8 alpha = (u8)(255.0f * mFade);
    sU8Color c;
    int i;
    slot = mSlots;
    for (i = 0; i < 5; i++, slot++) {
        if (!slot->mActive || !slot->mpUnit) {
            continue;
        }
        icon = (cSprite*)slot->mpBuildingSprite;
        badge = (cSprite*)slot->mpTypeIcon;
        army = (cSprite*)slot->mpArmyWidget;
        f32 remaining = 1.0f - slot->mTimer44 / 3.0f;
        f32 fade = clampInPlace(remaining, 0.0f, 1.0f);
        sVec2 pos;
        if (icon && frame && flash && army) {
            pos.x = slot->mPos24.x;
            pos.y = slot->mPos24.y;
            pos.y += slot->mWave30;
            c.r = colour.r;
            c.g = colour.g;
            c.b = colour.b;
            c.a = alpha;
            c.a = (u8)(c.a * fade);
            frame->setColour(c);
            frame->setPos(pos);
            frame->setScale(sFrameScale);
            if (flash && slot->mbFlashing) {
                c.r = slot->mColour1C.rgba.r;
                c.g = slot->mColour1C.rgba.g;
                c.b = slot->mColour1C.rgba.b;
                c.a = slot->mColour1C.rgba.a;
                c.a = (u8)(c.a * fade);
                flash->setColour(c);
                flash->mFlags |= 0x40;
                flash->setPos(pos);
                flash->setScale(sFlashScale);
                flash->draw(1, 1, 0);
            }
            c.r = slot->mColour18.rgba.r;
            c.g = slot->mColour18.rgba.g;
            c.b = slot->mColour18.rgba.b;
            c.a = slot->mColour18.rgba.a;
            c.a = (u8)(c.a * fade);
            icon->setColour(c);
            icon->setPos(pos);
            icon->setScale(sSlotIconScale);
            icon->draw(1, 1, 0);
            if (badge) {
                sVec2 at = pos;
                at.x += 16.0f;
                at.y += 8.0f;
                c.r = gProbeColour[0];
                c.g = gProbeColour[1];
                c.b = gProbeColour[2];
                c.a = gProbeColour[3];
                c.a = (u8)(c.a * fade);
                badge->setColour(c);
                badge->setPos(at);
                badge->setScale(sBadgeScale);
                badge->draw(1, 1, 0);
            }
            if (slot->mbFlashing) {
                s32 own = mpHUD->mpOwnUnit->mArmy;
                s32 occupant = (s32)capturePointGetOccupantArmy(slot->mpUnit->mpPoint);
                if (occupant != own) {
                    c.r = kColourByteRed[0];
                    c.g = kColourByteRed[1];
                    c.b = kColourByteRed[2];
                    c.a = kColourByteRed[3];
                    c.a = (u8)(c.a * fade);
                    marker->setScale(sMarkerScale.x);
                    marker->setColour(c);
                    marker->setPos(pos);
                    marker->draw(1, 1, 0);
                }
            }
            f32 frac = slot->mTimer14 - (f32)(int)slot->mTimer14;
            sVec2 bob = pos;
            f32 wave = 0.5f * (f32)sin(6.2831855f * frac) + 0.5f;
            bob.y = bob.y - 30.0f * wave;
            f32 scale = 0.75f;
            scale -= 0.35f * (1.0f - wave);
            c.r = gProbeColour[0];
            c.g = gProbeColour[1];
            c.b = gProbeColour[2];
            c.a = gProbeColour[3];
            c.a = (u8)(c.a * fade);
            army->setColour(c);
            army->mOrder = gDrawLayerCount - 5;
            army->setPos(bob);
            army->setScale(scale);
            army->draw(1, 1, 0);
        }
        if (slot->mpUnit->mpPoint) {
            const wchar_t* name = gMissionData->getTextAux(slot->mpUnit->mpPoint->getInfo()->mDisplayNameStringID)->mpText;
            u32 width = textMeasureWidth(gFontTable.mpFonts[3], name);
            pos.x = pos.x - 0.5f * (f32)width;
            pos.y += 20.0f;
            c.r = gProbeColour[0];
            c.g = gProbeColour[1];
            c.b = gProbeColour[2];
            c.a = gProbeColour[3];
            c.a = (u8)(c.a * fade);
            textDrawWide(gFontTable.mpFonts[3], name, &pos, &c, 0, (u16)(gDrawLayerCount - 5), 0);
        }
    }
}

extern "C" cSprite* capturePanelGetArmyWidget(cHUDCapturePointList* self, sHUDCapturePointUnit* unit) {
    if (unit->mpPoint) {
        switch (capturePointGetOccupantArmy(unit->mpPoint)) {
        case 0:
            return ((cHUD*)self->mpHUD)->getWidget(0xDA);
        case 1:
            return ((cHUD*)self->mpHUD)->getWidget(0xDB);
        case 2:
            return ((cHUD*)self->mpHUD)->getWidget(0xDC);
        case 3:
            return ((cHUD*)self->mpHUD)->getWidget(0xDD);
        case 4:
            return ((cHUD*)self->mpHUD)->getWidget(0xDE);
        case 6:
            return ((cHUD*)self->mpHUD)->getWidget(0xDF);
        default:
            return 0;
        }
    }
    return 0;
}

extern "C" void capturePanelUpdateSlotWave(cHUDCapturePointList*, sHUDCapturePointSlot* slot) {
    f32 dt = gFrameTime;
    slot->mTimer2C -= dt;
    if (slot->mTimer2C < 0.0f) {
        slot->mTimer2C = 0.0f;
    }
    slot->mWave30 = 10.0f * (f32)sin(kProjectileReachFactor * (9.424778f * slot->mTimer2C));
}

static const sVec2 sScreenCentre = {320.0f, 240.0f};
static const sVec2 sScreenSize = {640.0f, 480.0f};
static const sVec2 sMapViewSize = {640.0f, 480.0f};
// two offsets set by the static initialiser (109, 112 and 134, 136)
static const sVec2 sSecondMapViewOffsetInit = {109.0f, 112.0f};
static const sVec2 sSpareMapViewOffsetInit = {134.0f, 136.0f};
// the map component's mStartFactor (the second float is not read)
static const sVec2 sMapHudStartFactor = {0.938f, 0.0f};
// where the two entries of a level of type 4 slide from and to
static const sVec2 sEntryFrom = {-1000.0f, 100.0f};
static const sVec2 sEntryTo = {60.0f, 100.0f};
extern const f32 sEntryFromRight[1];
extern const f32 sEntryToRight[1];
static sVec2 sSecondMapViewOffset = sSecondMapViewOffsetInit;
static sVec2 sSpareMapViewOffset = sSpareMapViewOffsetInit;
cHUDVariables* gHUDVariablesInstance;    // cHUDVariables::onLevelLoaded stores itself here; not read here

extern "C" void capturePanelUpdateFade(cHUDCapturePointList* self) {
    f32 dt = gFrameTime;
    f32 step = 1.0f / (0.15f / dt);
    f32 one = 1.0f;
    if (self->mShown) {
        f32 value = self->mFade + step;
        f32 d = one - value;
        self->mFade = d >= 0.0f ? value : one;
    } else {
        self->mFade = self->mFade - step;
        self->mFade = maxByDifference(self->mFade, 0.0f);
    }
}

sCrosshairLines::sCrosshairLines() {
    mVisible = 0;
}

extern "C" void crosshairLinesSetPosition(sCrosshairLines* self, const sVec2* pos) {
    self->mPos.x = pos->x;
    self->mPos.y = pos->y;
    self->mOffsetX = 0;
    self->mOffsetY = 0;
}

extern "C" void crosshairLinesSetPositionAndWindow(sCrosshairLines* self, const sVec2* pos, const sShort2* from, const sShort2* to, int a, int b) {
    self->mPos.x = pos->x;
    self->mPos.y = pos->y;
    self->mOffsetX = 0;
    self->mOffsetY = 0;
    self->mFrom.x = from->x;
    self->mFrom.y = from->y;
    self->mTo.x = to->x;
    self->mTo.y = to->y;
    self->mGapX = a;
    self->mGapY = b;
}

extern "C" void crosshairLinesRefresh(sCrosshairLines*) {}

// the x of a screen point in the wide screen's mapping
static inline s16 wideScreenX(f32 value) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        value = scale * value + offset;
    }
    return (s16)value;
}

// while shown, four white lines from beside the record's point out to its two corners
extern "C" void hudDrawRecordLines(sCrosshairLines* self) {
    if (self->mVisible) {
        sShort2 from;
        sShort2 to;
        sU8Color white;
        u16 depth = gDrawLayerCount - 5;
        white.r = 0xFF;
        white.g = 0xFF;
        white.b = 0xFF;
        white.a = 0xFF;
        drawStateSetDepthTest(0);
        from.x = (s16)(self->mPos.x - 1.0f);
        from.y = (s16)self->mPos.y;
        to.x = self->mFrom.x;
        to.y = (s16)self->mPos.y;
        from.x = wideScreenX(from.x);
        draw2dLineShorts(&from.x, &to.x, depth, &white.r);
        from.x = (s16)(1.0f + self->mPos.x);
        from.y = (s16)self->mPos.y;
        to.x = self->mTo.x;
        to.y = (s16)self->mPos.y;
        from.x = wideScreenX(from.x);
        draw2dLineShorts(&from.x, &to.x, depth, &white.r);
        from.x = (s16)self->mPos.x;
        from.y = (s16)(self->mPos.y - 1.0f);
        to.x = (s16)self->mPos.x;
        to.y = self->mFrom.y;
        from.x = wideScreenX(from.x);
        to.x = wideScreenX(to.x);
        draw2dLineShorts(&from.x, &to.x, depth, &white.r);
        from.x = (s16)self->mPos.x;
        from.y = (s16)(1.0f + self->mPos.y);
        to.x = (s16)self->mPos.x;
        to.y = self->mTo.y;
        from.x = wideScreenX(from.x);
        to.x = wideScreenX(to.x);
        draw2dLineShorts(&from.x, &to.x, depth, &white.r);
        drawStateSetDepthTest(1);
    }
}

cHUDMap::cHUDMap(int value, cHUD* hud, cHUDVariables* variables)
    : cHUDMenuPage(value, hud), mFlags40(1), mCount44(0), mpSelected(0), mpLocalUnit(0), mViewTurn(0.0f), mpCycled(0) {
    mpHUD = hud;
    mpMapView = hudGetMapView(hud);
    mpCursor = hudGetCursor(mpHUD);
    mVariables = variables;
    mFlags40 = 0;
    mFlags40 |= 1;
    mPos468.y = 0.0f;
    mPos468.x = 0.0f;
    mViewOpenTime = 0.0f;
    mOpenTimerB = 0.0f;
    mOpenTimerC = 0.0f;
    mOpenTimerD = 0.0f;
    mOpenElapsed = 0.0f;
    mpSprites[0] = mpHUD->getWidget(0xC);
    mpSprites[0]->mOrder = gDrawLayerCount - 5;
    mpSprites[1] = mpHUD->getWidget(0xD);
    mpSprites[1]->mOrder = gDrawLayerCount - 5;
    mpSprites[2] = mpHUD->getWidget(3);
    mpSprites[2]->mOrder = gDrawLayerCount - 5;
    mpSprites[3] = mpHUD->getWidget(0xD3);
    mpSprites[3]->mOrder = gDrawLayerCount - 5;
    mbClosing = 0;
    mColour4AC.r = 0xFF;
    mColour4AC.g = 0xFF;
    mColour4AC.b = 0xFF;
    mColour4AC.a = 0xFF;
    mpCycled = 0;
    mZoomSpeed = 6.0f;
    mPos4A4.x = 0.0f;
    mPos4A4.y = 0.0f;
    mPointerDistance = 0.0f;
    psCopyVec4(&mSelectedPos, &gOrigin);
    mbViewsRendering = 0;
    mStartFactor = sMapHudStartFactor.x;
    mStartOffsetX = 0.0f;
    mStartOffsetY = 0.0f;
    mapHudCreateView(this, 0);
    mapHudCreateView(this, 1);
}

sHUDMapArmyEntry::sHUDMapArmyEntry() {
    mPosCC = kVec2Zero;
    mPosD4 = kVec2Zero;
    mPosDC = kVec2Zero;
    mArmy = -1;
    mpSprite = 0;
}

inline sHUDMapGroupIcon::~sHUDMapGroupIcon() {}

inline sHUDMapArmyEntry::~sHUDMapArmyEntry() {}

// makes map view index at the screen's centre, full size, with the level's zoom
// and its four map sprites
extern "C" void mapHudCreateView(cHUDMap* self, int index) {
    sMapView* view = new (gLevelTag, 0) sMapView(self->mpHUD, (s8)index);
    self->mpViews[index] = view;
    view->mCentre = sMapViewSize * 0.5f;
    mapViewComputeCorners(view);
    view->mDrawCentre = sScreenCentre;
    view->mSize = sScreenSize;
    mapViewSetRenderTargetSize(view, &sMapViewSize);
    view->mShowMarkedUnit = 1;
    view->mRecordLines.mVisible = 1;
    view->mZoom = gLevelSettings->mMapScreenMainMapZoom;
    view->mpMarkedUnit = 0;
    view->mRotation = 1.5707964f;
    mapViewSetMode(view, 0);
    mapViewSetSprite(view, (int)gLevelSettings->mpMapSpriteTL, 0, 0);
    mapViewSetSprite(view, (int)gLevelSettings->mpMapSpriteTR, 0, 1);
    mapViewSetSprite(view, (int)gLevelSettings->mpMapSpriteTR, 1, 0);
    mapViewSetSprite(view, (int)gLevelSettings->mpMapSpriteBL, 1, 1);
}

cHUDMap::~cHUDMap() {
    for (int i = 0; i < 2; i++) {
        delete mpViews[i];
    }
    mbViewsRendering = 0;
}

// the list ends reloaded from gUnitPoolList
template <class L> static inline bool listIsEmpty(const L& l) { return l.mpFirst == l.mpEnd; }

extern "C" void hudCollectWorldObjects(cHUDMap* self) {
    cHUDMapObjectCollector visitor(self);
    cListedObject* end;
    cListedObject* object = gUnitPoolList.mpFirst;
    end = gUnitPoolList.mpEnd;
    if (!listIsEmpty(gUnitPoolList)) {
        do {
            cListedObject* current = object;
            object = linkOf(object)->mNext->object();
            current->accept(&visitor);
        } while (object != end);
    }
}

// the collected object nearest to the cursor on map view 0 (closer than 16 pixels), 0 when none; objects whose
// flags 0-1 are 1 are skipped
extern "C" cUnit* mapHudFindObjectNearCursor(cHUDMap* self) {
    cUnit* object;
    f32 limit = 256.0f;
    f32 best = 9999999.0f;
    cUnit* nearest = 0;
    for (u32 i = 0; i < self->mCount44; i++) {
        object = (cUnit*)self->mpCollected[i];
        if ((object->mFlags2E8 & 3) != 1) {
            sVec2 pos;
            sVec2 cursor = controllerReadPointer(self->mpHUD->mpController);
            screenMapXToWideScreen(self, &cursor.x);
            mapViewWorldToScreen(self->mpViews[0], object->getBody()->mTransform[3][0], object->getBody()->mTransform[3][2], &pos);
            f32 dx = cursor.x - pos.x;
            f32 dy = cursor.y - pos.y;
            f32 distance = dx * dx + dy * dy;
            if (distance < best && distance < limit) {
                best = distance;
                nearest = object;
            }
        }
    }
    return nearest;
}

// a pair set from its two values (both read before the stores)
static inline void pairSet(sVec2* pair, f32 x, f32 y) {
    pair->x = x;
    pair->y = y;
}

// shown, the views centre on the local unit, turned a quarter, and the entries of a level of type 4 start off
// the screen's sides
// the HUD's player's local unit
static inline cUnit* localUnitOf(cHUDMap* self) {
    return (cUnit*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : ((cHUD*)self->mpHUD)->mHUDNumber]->mpLocalUnit;
}

// the local unit through localUnitOf; the view's centre through pairSet
void cHUDMap::show(s8 flag, bool feedback) {
    if (!isHidden()) {
        return;
    }
    cHUDMenuPage::show(flag, feedback);
    cUnit* unit = localUnitOf(this);
    if (!unit) {
        return;
    }
    mpSelected = (sHUDMapSelection*)unit;
    mpLocalUnit = (u32)unit;
    mPos468.x = unit->getBody()->mTransform[3][0];
    mPos468.y = unit->getBody()->mTransform[3][2];
    mViewTurn = 1.5707964f;
    for (int i = 0; i < 2; i++) {
        mpViews[i]->mRotation = mViewTurn;
        mapViewUpdateScaleOnShow(mpViews[i]);
        pairSet(&mpViews[i]->mRecordWorldPos, mPos468.x, mPos468.y);
        mapViewSetCentre(mpViews[i], &mPos468);
        mapViewSetRecordWindow(mpViews[i]);
        mpViews[i]->mPanRamp = 0.0f;
        mpViews[i]->mMessageFade = 3.5f;
    }
    mSelectionState = 0;
    mFlags40 &= ~1;
    mapHudStartOpenTimers(this);
    if (reinterpret_cast<cPlayerControllerView*>(unit->mpPlayer)->mbCanUseCursor) {
        mPointerDistance = padReadInput(gPlayerViews[0]->mpHandle, 0xD);
    }
    if (gLevelSettings->mLevelType == 4) {
        sVec2 from = sEntryFrom;
        sVec2 to = sEntryTo;
        if (gWideScreen) {
            from.x -= 105.0f;
            to.x -= 105.0f;
        }
        mEntries[0].mPosCC = copyOf(from);
        mEntries[0].mPosDC = copyOf(from);
        mEntries[0].mPosD4 = copyOf(to);
        from.x = sEntryFromRight[0];
        to.x = sEntryToRight[0];
        if (gWideScreen) {
            from.x += 105.0f;
            to.x += 105.0f;
        }
        mEntries[1].mPosCC = copyOf(from);
        mEntries[1].mPosDC = copyOf(from);
        mEntries[1].mPosD4 = copyOf(to);
    }
}

// the right entry's slide
extern const f32 sEntryFromRight[1] = {1640.0f};
extern const f32 sEntryToRight[1] = {580.0f};
void cHUDMap::hide(s8 flag, bool feedback) {
    if (isShown()) {
        cHUDMenuPage::hide(flag, feedback);
        mapHudStartCloseTimers(this);
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : ((cHUD*)mpHUD)->mHUDNumber];
        controllerSuppressFire(player);
        mpViews[0]->mpMarkedUnit = 0;
        mpViews[1]->mpMarkedUnit = 0;
    }
}

extern "C" void mapHudUpdateViewPosition(cHUDMap* self) {
    if (!((cHUD*)self->mpHUD)->mpController->interaction().mbCanUseCursor) {
        mapHudPan(self);
    } else {
        mapHudFollowCursor(self);
    }
    self->mpViews[0]->mRecordWorldPos = self->mPos468;
    self->mpViews[1]->mRecordWorldPos = self->mPos468;
    mapViewSetCentre(self->mpViews[1], &self->mPos468);
    mapHudUpdateSelectedPos(self);
}

// pans the map with the controller's map axes (0x6D - 0x70), turned with the views; the speed falls with the
// zoom, at least a tenth of the full speed; panning starts the selection (mSelectionState 1), which follows the object nearest
// to the cursor until the axes are let go
// `<=`: a NaN speed is kept, not set to the minimum
extern "C" void mapHudPan(cHUDMap* self) {
    bool moved = false;
    f32 zoom = self->mpViews[0]->mWorldSize.x;
    f32 fullSpeed = zoom / 4.0f * updateTime();
    static f32 sSpeed = fullSpeed;
    f32 dx = 0.0f;
    f32 dy = dx;
    f32 axis = hudGetControllerAxis(self, 0x6D);
    f32 speed = fullSpeed * (1.0f - self->mpViews[1]->mZoom / 10.0f);
    sSpeed = (speed - fullSpeed) >= 0.0f ? fullSpeed : speed;
    if (sSpeed <= 0.1f * fullSpeed) {
        sSpeed = 0.1f * fullSpeed;
    }
    if (axis > 0.05f) {
        moved = true;
        dx = axis * sSpeed;
    } else {
        axis = hudGetControllerAxis(self, 0x6E);
        if (axis > 0.05f) {
            moved = true;
            dx = -axis * sSpeed;
        }
    }
    axis = hudGetControllerAxis(self, 0x6F);
    if (axis > 0.05f) {
        moved = true;
        dy = -axis * sSpeed;
    } else {
        axis = hudGetControllerAxis(self, 0x70);
        if (axis > 0.05f) {
            moved = true;
            dy = axis * sSpeed;
        }
    }
    switch (self->mSelectionState) {
    case 0:
        if (moved) {
            self->mSelectionState = 1;
        }
        break;
    case 1:
        if (moved) {
            cUnit* nearest = mapHudFindObjectNearCursor(self);
            if (nearest) {
                self->mpSelected = (sHUDMapSelection*)nearest;
                self->mpViews[0]->mpMarkedUnit = (u32)nearest;
                self->mpViews[1]->mpMarkedUnit = (u32)nearest;
            }
        } else {
            self->mSelectionState = 0;
        }
        break;
    case 2:
        break;
    }
    f32 s = sin(1.5707964f + -self->mViewTurn);
    f32 c = cos(1.5707964f + -self->mViewTurn);
    f32 across = c * dy + s * dx;
    f32 along = -s * dy + c * dx;
    self->mPos468.x = self->mPos468.x + across;
    self->mPos468.y = self->mPos468.y + along;
}

extern "C" void screenMapXToWideScreen(void*, f32* value) {
    if (gWideScreen) {
        *value = 853.33325f * (*value / 640.0f) + -106.666626f;
    }
}

// the cursor's right and lower limit on the map
static const f32 sCursorMaxX[1] = {630.0f};
static const f32 sCursorMaxY[1] = {470.0f};
// the pointer's world point, the vector passed by value
static inline void setPointerPlace(cPlayerController* controller, sVector4 place) {
    psCopyVec4(&controller->mDecalPos, &place);
}

// one cursor coordinate kept 10 pixels inside the screen
static inline f32 keepOnScreen(f32 v, f32 max) {
    f32 margin = 10.0f;
    return clampInPlace(v, margin, max);
}

static inline void cursorOnScreen(sVec2* out, const sVec2& cursor) {
    f32 x = cursor.x;
    f32 y = cursor.y;
    f32 maxX = sCursorMaxX[0];
    f32 maxY = sCursorMaxY[0];
    out->x = keepOnScreen(x, maxX);
    out->y = keepOnScreen(y, maxY);
}

// the map follows the cursor (kept 10 pixels inside the screen) and selects the object nearest to it; while
// the controller is not active, the cursor's world point becomes its mStepAheadDistance point; the object becomes its target
// (unless the target is locked), picked and lock target
extern "C" void mapHudFollowCursor(cHUDMap* self) {
    sVec2 world;
    sVec2 clamped;
    cursorOnScreen(&clamped, controllerReadPointer(self->mpHUD->mpController));
    screenMapXToWideScreen(self, &clamped.x);
    mapViewScreenToWorld(self->mpViews[0], clamped.x, clamped.y, &world);
    self->mPos468.x = world.x;
    self->mPos468.y = world.y;
    cUnit* nearest = mapHudFindObjectNearCursor(self);
    if (!self->mpHUD->mpController->mActive) {
        self->mpSelected = (sHUDMapSelection*)nearest;
        self->mpViews[0]->mpMarkedUnit = (u32)nearest;
        self->mpViews[1]->mpMarkedUnit = (u32)nearest;
        sVec2 point = controllerReadPointer(self->mpHUD->mpController);
        sVec2 target;
        screenMapXToWideScreen(self, &point.x);
        mapViewScreenToWorld(self->mpViews[0], point.x, point.y, &target);
        sVector4 place(target.x, 0.0f, target.y, 1.0f);
        setPointerPlace(self->mpHUD->mpController, place);
    }
    cPlayerController* controller = self->mpHUD->mpController;
    cOrderUnit* object = (cOrderUnit*)self->mpSelected;
    if (!controller->mTimer.mFlag) {
        controller->mTimer.mpPreviousTarget = controller->mTimer.mpTarget;
        controller->mTimer.mpTarget = object;
    }
    self->mpHUD->mpController->mpPicked = (cOrderUnit*)self->mpSelected;
    self->mpHUD->mpController->mpLockTarget = (cOrderUnit*)self->mpSelected;
}

extern "C" void mapHudUpdateSelectedPos(cHUDMap* self) {
    if (self->mpSelected) {
        psCopyVec4(&self->mSelectedPos, self->mpSelected->mPosition);
    } else {
        psCopyVec4(&self->mSelectedPos, &((cHUD*)self->mpHUD)->mpController->mDecalPos);
    }
}

// a controller item of the HUD's player pressed this frame (bit 1), unless the item is disabled
static inline bool mapItemPressed(cHUDMap* self, int item) {
    cPlayerController* player =
        (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : ((cHUD*)self->mpHUD)->mHUDNumber];
    return player->mItemDisabled[item] ? false : (player->mItemStateBits[item] >> 1) & 1;
}

// the element after / before one in the ring of the building elements
static inline cGridBlockerPoolEntry* cycleNext(cGridBlockerPoolEntry* element) {
    return (cGridBlockerPoolEntry*)(sPoolRing::nodeOf(element)->mpNext + 1);
}

static inline cGridBlockerPoolEntry* cyclePrev(cGridBlockerPoolEntry* element) {
    return (cGridBlockerPoolEntry*)(sPoolRing::nodeOf(element)->mpPrev + 1);
}

// x kept within [lo, hi], the upper bound first
static inline f32 clampHighThenLow(f32 x, f32 lo, f32 hi) {
    f32 e;
    f32 d = hi - x;
    double m = d >= 0.0f ? x : hi;
    f32 y = m;
    e = y - lo;
    return e >= 0.0f ? y : lo;
}

// clampLowThenHigh with both differences left in the caller's locals
static inline f32 clampLowThenHighWithDifferences(f32 x, f32 lo, f32 hi, f32& d, f32& e) {
    d = x - lo;
    double m = d >= 0.0f ? x : lo;
    f32 y = m;
    e = hi - y;
    return e >= 0.0f ? y : hi;
}

// items 0x74 / 0x75 step the map to the next / previous capture point among the buildings and centre both
// views on it (kept within 2048 of the origin)
extern "C" void mapHudCycleCapturePoints(cHUDMap* self) {
    void* end = gGridBlockerPoolList.mRing.mpEnd;
    bool found = false;
    cGridBlockerPoolEntry* element;
    int forward;
    if (mapItemPressed(self, 0x74)) {
        forward = 1;
    } else if (mapItemPressed(self, 0x75)) {
        forward = 0;
    } else {
        return;
    }
    if (!self->mpCycled) {
        self->mpCycled = (cGridBlockerPoolEntry*)gGridBlockerPoolList.mRing.mpBegin;
    }
    element = self->mpCycled;
    do {
        if (forward == 1) {
            element = cycleNext(element);
            if (element == end) {
                element = cycleNext(element);
            }
        } else {
            element = cyclePrev(element);
            if (element == end) {
                element = cyclePrev(element);
            }
        }
        cBuildingImp* building;
        if (element->mpOwner && element->mpOwner->isKindOf(&cBuildingImp::sClass) &&
            (building = (cBuildingImp*)element->mpOwner) != 0 && building->isKindOf(&cCapturePoint::sClass) &&
            building->getUnitHolder()) {
            self->mpCycled = element;
            found = true;
            self->mPos468.x = building->mPosition.x;
            self->mPos468.y = building->mPosition.z;
            break;
        }
    } while (element != self->mpCycled);
    if (found) {
        f32 dx, ex, dy, ey;
        self->mPos468.x = clampLowThenHighWithDifferences(self->mPos468.x, -2048.0f, 2048.0f, dx, ex);
        self->mPos468.y = clampLowThenHighWithDifferences(self->mPos468.y, -2048.0f, 2048.0f, dy, ey);
        self->mpViews[0]->mRecordWorldPos = self->mPos468;
        self->mpViews[1]->mRecordWorldPos = self->mPos468;
        mapViewSetCentre(self->mpViews[1], &self->mPos468);
    }
}

void cHUDMap::updatePage() {
    mapHudCheckSelectButton(this);
    if (mapViewHasSprite(mpViews[0]) && !(mFlags40 & 1)) {
        mpViews[0]->mbClosing = mbClosing;
        mpViews[1]->mbClosing = mbClosing;
        mapHudUpdateOpenTimers(this);
        mapHudUpdateViewScale(this);
        mapHudUpdateViewPosition(this);
        if (isShown()) {
            hudCollectWorldObjects(this);
            mapHudApplyZoomState(this);
            mapHudCycleCapturePoints(this);
            mapHudUpdateCursor(this);
            hudCopyFirstViewPairToSecondView(this);
        }
        for (int i = 0; i < 2; i++) {
            mapViewUpdate(mpViews[i]);
        }
        hudInitLocalAndPeerEntries(this);
        mbViewsRendering = 1;
    }
}

extern "C" void mapHudUpdateCursor(cHUDMap*) {}

extern "C" void hudCopyFirstViewPairToSecondView(cHUDMap* self) {
    sVec2 moved;
    sVec2 pos = copyOf(self->mpViews[0]->mRecordLines.mPos);
    moved.y = pos.y;
    moved.x = pos.x + sSecondMapViewOffset.x;
    moved.y += sSecondMapViewOffset.y;
    sMapView* view = self->mpViews[1];
    view->mCentre = moved;
    mapViewComputeCorners(view);
    mapViewSetRecordWindow(self->mpViews[1]);
}

// hands the component to an object two lookups away from controllerStateSetGetCurrent's
#include "game/sControllerStateSet.h"
extern "C" void mapHudApplyZoomState(cHUDMap* self) {
    controllerStateSetGetCurrent()->inner()->take(self);
}

extern "C" void mapHudCheckSelectButton(cHUDMap* self) {
    if (hudIsSlotButtonDownOnLocalPlayer(self, 0x1D)) {
        cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : ((cHUD*)self->mpHUD)->mHUDNumber];
        player->mActive = 0;
    }
    if (!self->isShown()) {
        return;
    }
}

extern "C" void mapHudDrawOverlay(cHUDMap*) {}

void cHUDMap::render() {
    if (!(mFlags40 & 1)) {
        mapViewDraw(mpViews[0]);
        mapViewDrawContents(mpViews[0]);
        mapHudDrawCursor(this);
        if (mViewOpenTime >= 0.025f) {
            mapViewDrawMarkedUnit(mpViews[0]);
        }
        mapHudDrawOverlay(this);
        mapHudDrawViewExtras(this);
        hudDrawLocalAndPeerEntries(this);
    }
}

extern "C" void mapHudDrawCursor(cHUDMap*) {}

extern "C" bool hudIsSlotButtonDownOnLocalPlayer(cHUDMap* self, int index) {
    cPlayerControllerView* player = gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : ((cHUD*)self->mpHUD)->mHUDNumber];
    return player->mItemDisabled[index] ? 0 : ((player->mItemStateBits[index] >> 2) & 1);
}

extern "C" f32 hudGetControllerAxis(cHUDMap* self, int index) {
    u8 axis = index;
    cPlayerController* controller = ((cHUD*)self->mpHUD)->mpController;
    if (controller->mAxisDisabled[axis]) {
        return 0.0f;
    }
    return controller->mAxes[axis].mValue;
}

extern "C" void mapHudSetViewSprites(cHUDMap* self, int a, int b, int c) {
    if (a) {
        for (int i = 0; i < 2; i++) {
            mapViewSetSprite(self->mpViews[i], a, b, c);
        }
    }
}

extern "C" void mapHudStartOpenTimers(cHUDMap* self) {
    self->mOpenTimerC = -0.3f;
    self->mOpenTimerB = 0.0f;
    self->mViewOpenTime = -0.3f;
    self->mOpenTimerD = 0.0f;
    self->mOpenElapsed = 0.0f;
    self->mbClosing = 0;
    self->mPos4A4 = copyOf(sScreenCentre + sSecondMapViewOffset);
}

extern "C" void mapHudStartCloseTimers(cHUDMap* self) {
    if (self->mpViews[0]->mpSprite) {
        self->mbClosing = 1;
        self->mOpenTimerC = 0.0f;
        self->mViewOpenTime = 0.0f;
        self->mOpenTimerB = 0.0f;
        self->mOpenTimerD = 0.0f;
        self->mPos4A4.x = self->mpViews[1]->mCentre.x;
        self->mPos4A4.y = self->mpViews[1]->mCentre.y;
    } else {
        self->mOpenTimerC = 0.0f;
        self->mViewOpenTime = 0.0f;
        self->mOpenTimerB = 0.0f;
        self->mOpenTimerD = 0.0f;
    }
}

// x raised to lo / lowered to hi in place
static inline f32 atLeast(f32 x, f32 lo) {
    clampMinInPlace(x, lo);
    return x;
}

static inline f32 atMost(f32 x, f32 hi) {
    clampMaxInPlace(x, hi);
    return x;
}

// the open and close timers: closing (mViewOpenTime), the four fall to 0 and the component turns off once hidden;
// opening, they rise to 0.1, 0.3, 0.2 and 0.3, and the fifth counts on
extern "C" void mapHudUpdateOpenTimers(cHUDMap* self) {
    if (self->mbClosing) {
        f32 dt = gFrameTime;
        f32 a = self->mViewOpenTime -= dt;
        dt = gFrameTime;
        f32 b = self->mOpenTimerB -= dt;
        dt = gFrameTime;
        f32 c = self->mOpenTimerC -= dt;
        dt = gFrameTime;
        f32 d = self->mOpenTimerD -= dt;
        a = atLeast(a, 0.0f);
        b = atLeast(b, 0.0f);
        c = atLeast(c, 0.0f);
        d = atLeast(d, 0.0f);
        self->mViewOpenTime = a;
        self->mOpenTimerB = b;
        self->mOpenTimerC = c;
        self->mOpenTimerD = d;
        if (self->isHidden()) {
            self->mFlags40 |= 1;
        }
    } else {
        f32 dt = gFrameTime;
        f32 a = self->mViewOpenTime += dt;
        dt = gFrameTime;
        f32 b = self->mOpenTimerB += dt;
        dt = gFrameTime;
        f32 c = self->mOpenTimerC += dt;
        dt = gFrameTime;
        f32 d = self->mOpenTimerD += dt;
        dt = gFrameTime;
        self->mOpenElapsed += dt;
        a = atMost(a, 0.1f);
        b = atMost(b, 0.3f);
        c = atMost(c, 0.2f);
        d = atMost(d, 0.3f);
        self->mViewOpenTime = a;
        self->mOpenTimerB = b;
        self->mOpenTimerC = c;
        self->mOpenTimerD = d;
    }
}

extern "C" void mapHudUpdateViewScale(cHUDMap* self) {
    mapHudScaleViewByZoom(self);
    mapHudScaleViewByCloseTimer(self);
    mapHudScaleViewByOpenTimer(self);
}

extern "C" void mapHudScaleViewByOpenTimer(cHUDMap* self) {
    f32 progress = self->mViewOpenTime / 0.1f;
    valueClamp01(self, &progress);
    sVec2 size;
    size.x = sMapViewSize.x;
    size.y = maxByDifference(sMapViewSize.y * progress, (1.0f));
    mapViewSetRenderTargetSize(self->mpViews[0], &size);
}

extern "C" void mapHudScaleViewByZoom(cHUDMap*) {}

extern "C" void mapHudScaleViewByCloseTimer(cHUDMap*) {}

extern "C" void valueClamp01(void*, f32* value) {
    *value = clampHighThenLow(*value, 0.0f, 1.0f);
}

cHUDMapObjectCollector::cHUDMapObjectCollector(cHUDMap* owner) {
    mpOwner = owner;
    owner->mCount44 = 0;
}

void cHUDMapObjectCollector::visit(void* part) {
    if (mapHudShowsUnit(this, part)) {
        cHUDMap* owner = mpOwner;
        if (owner->mCount44 < 0x100) {
            owner->mpCollected[owner->mCount44++] = part;
        }
    }
}

// whether the map shows a unit: targetable, not an invisible hostile the own unit cannot detect, alive, with a state
// or kept on the map, not skipped (flags 0-1 1) and not the unit that carries the own unit
extern "C" bool mapHudShowsUnit(cHUDMapObjectCollector* self, void* part) {
    cOrderUnit* own;
    cUnit* unit = (cUnit*)part;
    own = self->mpOwner->mpHUD->mpController->mpOwnUnit;
    if (unit->getInfo()->mNonTargetable) {
        return false;
    }
    if (unit->mbInvisible && !unitCanDetectInvisOf(own, (cOrderUnit*)unit) && unitIsHostileTo(own, (cOrderUnit*)unit)) {
        return false;
    }
    if (!objectIsLive(unit)) {
        return false;
    }
    if (!unit->State && !unit->mbKeepOnMap) {
        return false;
    }
    if ((unit->mFlags2E8 & 3) == 1) {
        return false;
    }
    cObjectId id;
    id.mValue = own->mContainerId;
    if (unit == findObject(id)) {
        return false;
    }
    return true;
}

bool cHUDMap::isHidden() {
    if (!mShow && mViewOpenTime <= 0.0f && mOpenTimerB <= 0.0f && mOpenTimerC <= 0.0f && mOpenTimerD <= 0.0f) {
        return true;
    }
    return false;
}

// slot 0 of the four map states of cControllerStateSets: zooms map view 0 with the axes 0x71 /
// 0x72 (faster when far out; zoom 2 to 10) about the cursor's world point, which stays under the cursor
void cMapZoomState::take(cHUDMap* self) {
    f32 zoom = self->mpViews[0]->mZoom;
    f32 zoomSq = zoom * zoom;
    f32 dt = gFrameTime;
    f32 step = zoomSq * dt;
    f32 axis = hudGetControllerAxis(self, 0x71);
    if (axis) {
        axis = axis * step;
    } else {
        axis = hudGetControllerAxis(self, 0x72);
        if (axis) {
            axis = -axis * step;
        }
    }
    zoom = 0.25f * axis + zoom;
    zoom = clampByOd(zoom, 2.0f, 10.0f);
    sVec2 before;
    sVec2 after;
    sVec2 centre;
    sVec2 cursor = controllerReadPointer(self->mpHUD->mpController);
    screenMapXToWideScreen(self, &cursor.x);
    mapViewScreenToWorld(self->mpViews[0], cursor.x, cursor.y, &before);
    self->mpViews[0]->mZoom = zoom;
    mapViewUpdateScale(self->mpViews[0]);
    mapViewScreenToWorld(self->mpViews[0], cursor.x, cursor.y, &after);
    centre = after - before;
    centre = *mapViewGetCentre(self->mpViews[0]) - centre;
    mapViewSetCentre(self->mpViews[0], &centre);
}

extern "C" void hudSetMapViewZoomFromLevel(cHUDMap* self) {
    sMapView* view = self->mpViews[0];
    if (view) {
        view->mZoom = gLevelSettings->mMapScreenMainMapZoom;
    }
}

extern "C" void mapHudRenderViewsToTarget(cHUDMap* self) {
    if (self->mbViewsRendering) {
        for (int i = 0; i < 2; i++) {
            mapViewRenderToTarget(self->mpViews[i]);
        }
    }
}

void cHUDMap::releaseTargets() {
    for (int i = 0; i < 2; i++) {
        mapViewReleaseTarget(mpViews[i]);
    }
}

extern "C" void hudInitLocalAndPeerEntries(cHUDMap* self) {
    if (gLevelSettings->mLevelType == 4) {
        cNetObject* other = gGame.mpSession->mpPlayerUnits->getSlotObject(1 - gGame.mpSession->getLocalPlayer());
        cHUD* hud = (cHUD*)self->mpHUD;
        self->mEntries[0].mArmy = hud->mpController->mArmy;
        self->mEntries[0].mpSprite = hud->getWidget(0x15);
        if (other) {
            self->mEntries[1].mArmy = other->mOwner;
        }
        self->mEntries[1].mpSprite = ((cHUD*)self->mpHUD)->getWidget(0x16);
        for (int i = 0; i < 2; i++) {
            mapEntryUpdate(&self->mEntries[i]);
        }
    }
}

extern "C" void hudDrawLocalAndPeerEntries(cHUDMap* self) {
    if (gLevelSettings->mLevelType == 4) {
        for (int i = 0; i < 2; i++) {
            mapEntryDraw(&self->mEntries[i]);
        }
    }
}

int sHUDMapArmyEntry::findElement(int id) {
    for (int i = 0; i < 5; i++) {
        if (id == mElems[i].mId) {
            return i;
        }
    }
    return -1;
}

// (a, b) scaled to length 1, to 0 when shorter than 1e-6
static inline void normalize2(sVec2& v) {
    f32 length = squareRoot(v.x * v.x + v.y * v.y);
    if (length > 1e-6f) {
        f32 scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
    } else {
        v.y = 0.0f;
        v.x = 0.0f;
    }
}

// the entry slides from mPosCC toward mPosDC at 1500 per second, kept between mPosD4 and mPosDC; then
// its elements are rebuilt
extern "C" void mapEntryUpdate(sHUDMapArmyEntry* entry) {
    sVec2 dir = entry->mPosD4 - entry->mPosDC;
    sVec2 travelled = entry->mPosD4 - entry->mPosCC;
    f32 dt = gFrameTime;
    f32 toX, fromX, toY, fromY;
    f32 xsum, ysum;
    f32 loX, hiX, x, loY, hiY, y;
    f32 maxDX, minDX, minDY, maxDY, d1X, d2X, d1Y, d2Y;
    f32 speed = 1500.0f * dt;
    normalize2(dir);
    fromX = entry->mPosD4.x;
    toX = entry->mPosDC.x;
    xsum = speed * dir.x + entry->mPosCC.x;
    minDX = fromX - toX;
    if (minDX >= 0.0f) {
        loX = toX;
    } else {
        loX = fromX;
    }
    maxDX = toX - fromX;
    if (maxDX >= 0.0f) {
        hiX = toX;
    } else {
        hiX = fromX;
    }
    d1X = hiX - xsum;
    if (d1X >= 0.0f) {
        x = xsum;
    } else {
        x = hiX;
    }
    d2X = x - loX;
    if (d2X < 0.0f) {
        x = loX;
    }
    entry->mPosCC.x = x;
    fromY = entry->mPosD4.y;
    toY = entry->mPosDC.y;
    ysum = speed * dir.y + entry->mPosCC.y;
    minDY = fromY - toY;
    if (minDY >= 0.0f) {
        loY = toY;
    } else {
        loY = fromY;
    }
    maxDY = toY - fromY;
    if (maxDY >= 0.0f) {
        hiY = toY;
    } else {
        hiY = fromY;
    }
    d1Y = hiY - ysum;
    if (d1Y >= 0.0f) {
        y = ysum;
    } else {
        y = hiY;
    }
    d2Y = y - loY;
    if (d2Y < 0.0f) {
        y = loY;
    }
    entry->mPosCC.y = y;
    gGame.mpPageManager->collect();
    entry->resetElements();
    mapEntryCountGroups(entry);
    mapEntryPlaceElements(entry);
}

void sHUDMapArmyEntry::resetElements() {
    for (int i = 0; i < 5; i++) {
        mElems[i].reset();
    }
}

// counts the entry army's units by their group: each unit without mbRemovedFromPage adds one to its group's element (a new
// element for a new group)
static inline bool validElement(int i) {
    return i > -1 && i < 5;
}
extern "C" void mapEntryCountGroups(sHUDMapArmyEntry* entry) {
    cArmyPageSource source(entry->mArmy);
    cPageRef page = gGame.mpPageManager->createPage(&source, 0);
    for (sPageEntry* item = page.mp->mSecondary.mpFirst; item != page.mp->mSecondary.mpEnd;
         item = (sPageEntry*)(sPoolRing::nodeOf(item)->mpNext + 1)) {
        cUnit* unit = (cUnit*)item->mpItem;
        if (!unit->mbRemovedFromPage) {
            int index = entry->findElement(unit->getGroupType());
            if (!validElement(index)) {
                index = mapEntryAddGroup(entry, unit);
            }
            if (validElement(index)) {
                entry->mElems[index].mUnitCount++;
            }
        }
    }
}

extern "C" void mapEntryPlaceElements(sHUDMapArmyEntry* self) {
    for (int i = 0; i < 5; i++) {
        sHUDMapGroupIcon* elem = &self->mElems[i];
        mapEntryPrepareElement(elem);
        elem->mPos14 = copyOf(self->mPosD4);
        elem->mPos1C = copyOf(self->mPosDC);
    }
}

extern "C" void mapEntryDraw(sHUDMapArmyEntry* self) {
    hudDrawEntryFrame(self);
    for (int i = 0; i < 5; i++) {
        mapEntryDrawElement(&self->mElems[i]);
    }
    hudDrawEntrySprite(self);
}

static f32 sEntrySpriteScale = 1.0f;
extern "C" void hudDrawEntrySprite(sHUDMapArmyEntry* self) {
    sVec2 pos = self->mPosCC;
    sVec2 scale;
    sGUIColour colour;
    pos.y = 55.0f;
    self->mpSprite->mOrder = gDrawLayerCount - 5;
    colour.packed = *(u32*)gProbeColour;
    self->mpSprite->setColour(colour.rgba);
    scale.x = sEntrySpriteScale;
    scale.y = sEntrySpriteScale;
    self->mpSprite->setScale(scale);
    self->mpSprite->setPos(pos);
    self->mpSprite->draw(1, 1, 0);
}

extern "C" void hudDrawEntryFrame(sHUDMapArmyEntry* self) {
    sVec2 at;
    sVec2 size = {110.0f, 390.0f};
    cHUD* hud = hudGetByPlayerIndex(0);
    at.x = self->mPosCC.x;
    at.y = 235.0f;
    hudDrawNineSpriteFrame(hud, &at, &size, 0);
}

// a free element for the unit's group: its sprite, group and name, at the entry's three positions 70 lower per
// element; its index, -1 when none is free
static inline void fillElement(sHUDMapGroupIcon* elem, cSprite* sprite, s32 id, sVec2 pos, sVec2 from, sVec2 to, s32 name) {
    elem->mpSprite = sprite;
    elem->mId = id;
    elem->mUnitCount = 0;
    elem->mPosC = pos;
    elem->mPos14 = from;
    elem->mPos1C = to;
    elem->mNameTextId = name;
}
extern "C" int mapEntryAddGroup(sHUDMapArmyEntry* entry, cUnit* unit) {
    int index = entry->firstFreeElement();
    sVec2 pos = entry->mPosCC;
    sVec2 from = entry->mPosD4;
    sVec2 to = entry->mPosDC;
    if (validElement(index)) {
        pos.y = 70.0f * (f32)index + pos.y;
        from.y = pos.y;
        to.y = pos.y;
        fillElement(&entry->mElems[index], unit->getInfo()->mUnitSprite, unit->getGroupType(), pos, from, to,
                    unit->getInfo()->mDisplayNameStringID);
        return index;
    }
    return -1;
}

int sHUDMapArmyEntry::firstFreeElement() {
    for (int i = 0; i < 5; i++) {
        if (mElems[i].mId == -1) {
            return i;
        }
    }
    return -1;
}

extern "C" void mapEntryPrepareElement(sHUDMapGroupIcon*) {}

extern "C" int sprintf(char* buffer, const char* format, ...);

// a used element: its sprite at its position, its count ("x3") beside it (faint when 0) and its name under it
static f32 sElementScale = 0.8f;
extern "C" void mapEntryDrawElement(sHUDMapGroupIcon* elem) {
    if (elem->mId == -1) {
        return;
    }
    sGUIColour white;
    white.packed = *(u32*)gProbeColour;
    elem->mpSprite->setColour(white.rgba);
    elem->mpSprite->setScale(sElementScale);
    elem->mpSprite->setPos(elem->mPosC);
    elem->mpSprite->draw(1, 1, 0);
    char text[8];
    sVec2 pos = elem->mPosC;
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    sprintf(text, "x%d", elem->mUnitCount);
    pos.x += 30.0f;
    pos.y = pos.y - 5.0f;
    if (elem->mUnitCount == 0) {
        colour.a = 90;
    }
    textDrawNarrow(gFontTable.mpFonts[3], text, &pos, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
    if (elem->mNameTextId >= 0) {
        const wchar_t* name = gMissionData->getTextAux(elem->mNameTextId)->mpText;
        u32 width = textMeasureWidth(gFontTable.mpFonts[3], name);
        pos.x = elem->mPosC.x - 0.5f * (f32)width;
        pos.y = 20.0f + elem->mPosC.y;
        textDrawWide(gFontTable.mpFonts[3], name, &pos, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
    }
}

