// The HUD's target markers, the seat count, the army and relation colours and the target name.
#include "game/sU8ColorAligned.h"
#include "game/cHUDUnitMarkerManager.h"
#include "game/cHUDUncarriedMarkerGroup.h"
#include "game/cHUDPlayerUnitMarkerGroup.h"
#include "game/cUnit.h"
#include "game/cBuildingImp.h"
#include "game/cUnitBase.h"
#include "game/cHUD.h"
#include "game/cSprite.h"
#include "game/cUnitGroupSelector.h"
#include "game/sU8Color.h"
#include "game/frame_time.h"
#include "game/net/placement_new.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerController.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cMissionData.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cOrderUnit.h"
#include "game/net/lobby_calls.h"
#include "game/msl_math_calls.h"
#include "game/kuju_ps.h"
#include "game/sHeapArena.h"
#include "game/fastSqrt.h"
#include "game/startup_calls.h"
#include "game/cFontTable.h"
#include "game/engine_unit_calls.h"
#include "game/cCapturePoint.h"
#include "game/cHUDTutorial.h"
#include "game/cSeatList.h"
#include "game/cUnitHolder.h"
#include "game/gNoObject.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cBuildingImpBase.h"
#include "game/cDestroyableMaterial.h"
#include "game/net/cNetObject.h"
#include "game/cViewer.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cFont.h"
#include "game/hudTargetMarker.h"
#include "game/fxMath.h"
#include "game/cLog.h"
#include "game/drawState.h"
#include "game/cStrategicInstallation.h"
#if BUILD_VERSION >= BW2_EU
#include "MSL/internal/wstring.h"
#endif

class cStrategicInstallation;

extern "C" {
void hudDrawBar(const sVec2* pos, f32 percent, cSprite* bar, f32 scale, cSprite* back, const u8* barColour,
                const u8* backColour, int viewScaled, int squeezed);                    // (cHUDControllerScreenPage); kept here: cHUDControllerScreenPage.h brings another type of kColourByteBlack
int unitIsHostileTo(cUnit* unit, cUnit* other);                   // (cUnit)
void hudDrawBarInColour(const sVec2* pos, cSprite* bar, f32 percent, const u8* colour, int viewScaled, int squeezed, f32 scale);  // kept here: cHUDControllerScreenPage.h brings another type of kColourByteBlack
sU8Color unitComputeArmyColour(cUnit* unit);
}

extern s32 gDrawLayerCount;                                // number of draw layers

// gUnitMarkerFrameColour: the frame colour, word-aligned (read as a word below).
// the colour of the seat count (hudDrawSeatCount)
sU8Color gUnitMarkerNameColour;

// the health bar's and the frame's colours of the unit marker (hudDrawUnitTargetMarker)
sU8Color gUnitMarkerHealthColour;

sU8ColorAligned gUnitMarkerFrameColour;

// the name shown for the object under the cursor (hudUpdateTargetName)
const wchar_t* gTargetName;

// the blink of the markers
bool gMarkerBlinkOn;

f32 gMarkerBlinkPhase;

struct sHUDHolder {
  u8 pad_00[0x14];
  cHUD* mpHUD;
  u8 pad_18[0x38];
  u32 mBarColours[7];              // by army (armyGetBarColour; 5 for any other)
  u32 mTextColours[7];             // by style (hudGetMessageStyleColour)
  u32 mArmyColours[7];             // by army (armyGetColour)
};

sHUDHolder* gHUDVariables;

extern u8 gWideScreen;                 // the screen is wide

extern u8 kColourByteBlack[4];              // the clear colour (boot_screens_calls.h)

extern cViewer* gCurrentView;      // the view being drawn

f32 gTargetHostileFlagScale = 1.0f; // the hostile flag's scale (hudDrawUnitTargetMarker)

f32 gTargetAirBarOffsetX = -4.0f; // the air bar's offset (hudDrawUnitTargetMarker)

f32 gTargetAirBarOffsetY = 4.0f;                // the air bar's offset y (hudDrawUnitTargetMarker)

extern s8 gAlphaTestMode;                 // alpha test mode last set

extern u8 gAlphaCompareReference;                 // alpha compare function last set

extern u8 kColourByteCyan[4];              // the air bar colour

extern sU8Color gUnitMarkerHealthColour;

extern u32 gGameFrame;                // the frame counter

// an army's colour (armyGetColour returns it as a word)
static inline sU8Color colourOfWord(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

// the colour of a layout word (copied as a word first)
static inline sU8Color colourOf(sGUIColour colour) {
    return colour.rgba;
}

// the marker of a target at pos: a holder's (kind 0 to 6, hudDrawHolderTargetMarker), else the unit's (hudDrawUnitTargetMarker, 20 left
// and 10 up) and, for a carrier (group type 0x19), its seat count
extern "C" void hudDrawTargetMarker(cOrderUnit* target, sVec2 pos, f32 alpha, cHUD* hud) {
    int kind = 7;
    cUnitHolder* holder;
    if (target && (holder = ((cUnit*)target)->getUnitHolder()) != 0) {
        kind = holder->mType;
    }
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        hudDrawHolderTargetMarker(target, pos, hud, alpha);
        break;
    case 7:
    default:
        pos.x += -20.0f;
        pos.y += -10.0f;
        hudDrawUnitTargetMarker((cUnit*)target, pos, hud, alpha);
        if (((cUnit*)target)->getGroupType() == 0x19) {
            hudDrawSeatCount(target, pos, hud, alpha);
        }
        break;
    }
}

// the object's id (in its cEntity base, which declares no members)
static inline cObjectId objectIdOf(cUnit* unit) {
    return *(cObjectId*)((u8*)unit + 0xC);
}

// the flag's scale through setScale(const f32&)
// a unit's target marker at pos (scaled to the view): the frame (widget 0x3E, a capture point's 2) in the unit's
// army colour, the hostile flag (0xE6), the unit's name in white (blinking for a player's unit, pulsing while it flashes
// red and the controller shows it), and the bars (widget 0x9D): a diving boat's air and the health, faded with alpha
extern "C" void hudDrawUnitTargetMarker(cUnit* unit, sVec2 pos, cHUD* hud, f32 alpha) {
    cUnit* own = (cUnit*)hud->mpOwnUnit;
    sVec2 at;
    sVec2 frameScale = {1.0f, 1.0f};
    sVec2 namePos;
    unit->getEffectiveArmy();
    sVec2 viewScale;
    f32 width = gCurrentView->mSize.x;
    f32 height = gCurrentView->mSize.y;
    viewScale.x = width / 640.0f;
    viewScale.y = height / 480.0f;
    cSprite* frame;
    if (((cOrderUnit*)unit)->isKindOf(&cCapturePoint::sClass)) {
        frame = hud->getWidget(2);
    } else {
        frame = hud->getWidget(0x3E);
    }
    gUnitMarkerNameColour = colourOfWord(hudGetWhiteColour((cOrderUnit*)unit, (cOrderUnit*)own));
    if (unit->mRecentHitTimer > 0.0f && hud->mpController->mbTargetInReach) {
        f32 pulse = std::fabs((f32)cos(3.1415927f * (unit->mRecentHitTimer / 0.5f)));
        gUnitMarkerNameColour.g = (u8)(gUnitMarkerNameColour.g * pulse);
        gUnitMarkerNameColour.b = (u8)(gUnitMarkerNameColour.b * pulse);
    }
    if (gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)unit)) {
        gUnitMarkerNameColour.a = (u8)(255.0f * (f32)sin(3.1415927f * gMarkerBlinkPhase));
    }
    gUnitMarkerFrameColour = colourOfWord(unitGetArmyColour(unit));
    gUnitMarkerHealthColour = colourOfWord(((u32 (*)(cUnit*))unitComputeArmyColour)(unit));
    gUnitMarkerNameColour.a = (u8)(gUnitMarkerNameColour.a * alpha);
    gUnitMarkerFrameColour.a = (u8)(gUnitMarkerFrameColour.a * alpha);
    gUnitMarkerHealthColour.a = (u8)(gUnitMarkerHealthColour.a * alpha);
    drawStateSetBlendMode(1);
    s8 health = ((cNetObject*)unit)->part88().getHealthPercent();
    hudUpdateTargetName((cOrderUnit*)unit, objectIdOf(unit));
    if (gAlphaTestMode != 1 || gAlphaCompareReference) {
        gxSetAlphaCompareMode(1, 0);
    }
    at.x = 60.0f * viewScale.x + pos.x;
    at.y = -34.0f * viewScale.y + pos.y;
    if (frame) {
        frame->setColour(colourOfWord(*(u32*)&gUnitMarkerFrameColour));
        frame->setPos(at);
        frame->setScale(frameScale);
        frame->draw(0, 0, 0);
    }
    if (!unit->getInfo()->mAppearNeutral && unitIsHostileTo(unit, (cUnit*)hud->mpOwnUnit)) {
        cSprite* flag = hud->getWidget(0xE6);
        flag->mFlags &= ~0x40;
        sVec2 flagPos;
        flagPos.x = 20.0f * viewScale.x + pos.x;
        flagPos.y = -37.0f * viewScale.y + pos.y;
        flag->setScale(gTargetHostileFlagScale);
        flag->setPos(flagPos);
        flag->draw(0, 0, 0);
    }
    namePos.x = 45.0f + pos.x;
    namePos.y = -68.0f + pos.y;
    namePos.x = screenWidenX(namePos.x);
    if (gTargetName) {
#if BUILD_VERSION >= BW2_EU
        // EU: the name as the fonts can draw it: every character's low byte, at most 30, the rest zeroed
        // (JP: whole characters)
        wchar_t name[30];
        const wchar_t* target = gTargetName;
        int length = wcslen(target);
        for (int i = 0; i < 30; i++) {
#if BUILD_VERSION >= BW2_JP
            name[i] = i < length ? target[i] : 0;
#else
            name[i] = i < length ? (u8)target[i] : 0;
#endif
        }
        textDrawAligned(gFontTable.mpFonts[3], name, &namePos, &gUnitMarkerNameColour, (sU8Color*)kColourByteBlack, 0,
                        (u16)(gDrawLayerCount - 5));
#else
        textDrawAligned(gFontTable.mpFonts[3], gTargetName, &namePos, &gUnitMarkerNameColour, (sU8Color*)kColourByteBlack, 0,
                        (u16)(gDrawLayerCount - 5));
#endif
    }
    sVec2 shift = {0.0f, 0.0f};
    f32 dx = 5.0f * viewScale.x;
    if (gWideScreen) {
        dx = 0.75f * dx;
    }
    shift.x = dx;
    at.x += shift.x;
    at.y += shift.y;
    if (!((cOrderUnit*)unit)->isKindOf(&cBuildingImp::sClass) || !((cBuildingImp*)unit)->getBase()->mIndestructible) {
        if (((cOrderUnit*)unit)->isKindOf(&cWaterVehicle::sClass) && (((cWaterVehicle*)unit)->mBase->mWaterVehicleFlags & 1)) {
            sVec2 airPos = at;
            airPos.x = 0.85f * gTargetAirBarOffsetX + airPos.x;
            airPos.y = 0.85f * gTargetAirBarOffsetY + airPos.y;
            u8 airColour[4];
            airColour[0] = kColourByteCyan[0];
            airColour[1] = kColourByteCyan[1];
            airColour[2] = kColourByteCyan[2];
            airColour[3] = kColourByteCyan[3];
            airColour[3] = (u8)((cWaterVehicle*)unit)->getAirAlarmPulse();
            cSprite* bar = hud->getWidget(0x9D);
            hudDrawBarInColour(&airPos, bar, 100.0f * unit->getAir(), airColour, 0, 0, 0.85f);
        }
        u8 healthColour[4];
        healthColour[0] = gUnitMarkerHealthColour.r;
        healthColour[1] = gUnitMarkerHealthColour.g;
        healthColour[2] = gUnitMarkerHealthColour.b;
        healthColour[3] = gUnitMarkerHealthColour.a;
        if (((cOrderUnit*)unit)->isKindOf(&cWaterVehicle::sClass) && unit->isOutOfAir()) {
            healthColour[3] = (u8)((cWaterVehicle*)unit)->getAirAlarmPulse();
        }
        if (!(health <= 0.0f)) {
            hudDrawBarInColour(&at, hud->getWidget(0x9D), health, healthColour, 0, 0, 0.85f);
        }
    }
}

// a holder's target marker (kind 0 to 6) at pos: its name above, the building sprite in the holder army's colour
// (pulsing against the occupant's army badge while it is held), the installation's type icon beside it
extern "C" void hudDrawHolderTargetMarker(cOrderUnit* unit, sVec2 pos, cHUD* hud, f32 alpha) {
    sVec2 unused = {0.0f, 0.0f};
    sVec2 scale = {1.0f, 1.0f};
    sVec2 at;
    sVec2 namePos;
    cSprite* badge = 0;
    if (gAlphaTestMode != 1 || gAlphaCompareReference) {
        gxSetAlphaCompareMode(1, 0);
    }
    drawStateSetBlendMode(1);
    cUnitHolder* holder = ((cUnit*)unit)->getUnitHolder();
    int army = holder->mArmy;
    sVec2 viewScale;
    f32 viewWidth = gCurrentView->mSize.x;
    f32 viewHeight = gCurrentView->mSize.y;
    viewScale.x = viewWidth / 640.0f;
    viewScale.y = viewHeight / 480.0f;
    hud->getWidget(0xD9);
    gUnitMarkerNameColour = colourOfWord(hudGetWhiteColour(unit, hud->mpOwnUnit));
    gUnitMarkerFrameColour = colourOfWord(armyGetColour(army));
    gUnitMarkerNameColour.a = (u8)(gUnitMarkerNameColour.a * alpha);
    gUnitMarkerFrameColour.a = (u8)(gUnitMarkerFrameColour.a * alpha);
    if (gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)unit)) {
        gUnitMarkerNameColour.a = (u8)(255.0f * (f32)sin(3.1415927f * gMarkerBlinkPhase));
    }
    hudUpdateTargetName(unit, objectIdOf((cUnit*)unit));
    u32 width = textMeasureWidth(gFontTable.mpFonts[3], gTargetName);
    namePos.x = pos.x - 0.5f * (f32)width;
    namePos.y = -55.0f + pos.y;
    namePos.x = screenWidenX(namePos.x);
    if (gTargetName) {
        textDrawAligned(gFontTable.mpFonts[3], gTargetName, &namePos, &gUnitMarkerNameColour, (sU8Color*)kColourByteBlack, 0,
                        (u16)(gDrawLayerCount - 5));
    }
    at.x = pos.x;
    at.y = -83.0f * viewScale.y + pos.y;
    if (holder->mCapturePoint) {
        badge = hudGetMarkerSpriteOfHolder(capturePointGetOccupantArmy((cCapturePoint*)holder->mCapturePoint));
    }
    if (badge) {
        gUnitMarkerFrameColour.a = (u8)(255.0f * (0.5f * (f32)cos(0.017453292f * (f32)(gGameFrame << 4)) + 0.5f));
    }
    cSprite* building = ((cBuildingImp*)unit)->getBase()->mUnitSprite;
    if (building) {
        building->setColour(colourOfWord(*(u32*)&gUnitMarkerFrameColour));
        building->setPos(at);
        building->setScale(scale);
        building->draw(0, 0, 0);
    }
    cUnitHolder* installation = ((cUnit*)unit)->getUnitHolder();
    if (installation) {
        cSprite* icon = installationGetTypeIcon((cStrategicInstallation*)installation);
        if (icon) {
            sVec2 iconPos = at;
            iconPos.x += 16.0f;
            iconPos.y += 8.0f;
            icon->setColour(colourOfWord(*(u32*)gProbeColour));
            icon->setPos(iconPos);
            icon->setScale(scale);
            icon->draw(0, 0, 0);
        }
    }
    if (badge) {
        sGUIColour colour;
        colour.rgba.r = gProbeColour[0];
        colour.rgba.g = gProbeColour[1];
        colour.rgba.b = gProbeColour[2];
        colour.rgba.a = 0xFF - gUnitMarkerFrameColour.a;
        badge->setColour(colourOf(colour));
        badge->setPos(at);
        badge->setScale(scale);
        badge->draw(0, 0, 0);
    }
}

extern "C" cSprite* hudGetMarkerSpriteOfHolder(int index) {
    cSprite* sprite = 0;
    switch (index) {
    case -1:
        break;
    case 5:
        break;
    case 0:
        sprite = gHUDVariables->mpHUD->getWidget(0xda);
        break;
    case 1:
        sprite = gHUDVariables->mpHUD->getWidget(0xdb);
        break;
    case 2:
        sprite = gHUDVariables->mpHUD->getWidget(0xdc);
        break;
    case 3:
        sprite = gHUDVariables->mpHUD->getWidget(0xdd);
        break;
    case 4:
        sprite = gHUDVariables->mpHUD->getWidget(0xde);
        break;
    case 6:
        sprite = gHUDVariables->mpHUD->getWidget(0xdf);
        break;
    }
    return sprite;
}

// the seat count of a friendly unit with seats ("passengers/seats", 97 / -50 scaled to the view from pos),
// white faded with alpha
extern "C" void hudDrawSeatCount(cOrderUnit* unit, sVec2 pos, cHUD* hud, f32 alpha) {
    cOrderUnit* own = hud->mpOwnUnit;
    if (own && ((cUnit*)unit)->getSeats() && !unitOwnersAreHostile((cNetObject*)own, (cNetObject*)unit) &&
        ((cUnit*)unit)->getSeats()->getSeatCount()) {
        wchar_t separator[2] = {L'/', 0};
        sVec2 at;
        sVec2 scale;
        f32 width = gCurrentView->mSize.x;
        f32 height = gCurrentView->mSize.y;
        scale.x = width / 640.0f;
        scale.y = height / 480.0f;
        wchar_t buffer[16];
        wideStrFromUnsigned(((cUnit*)unit)->getSeats()->getPassengerCount(), buffer, 10);
        wideStrCat(buffer, separator);
        wchar_t* text = buffer;
        wideStrFromUnsigned(((cUnit*)unit)->getSeats()->getSeatCount(), text + wideStrlen(text), 10);
        sGUIColour white;
        white.packed = hudGetWhiteColour(unit, own);
        gUnitMarkerNameColour = white.rgba;
        gUnitMarkerNameColour.a = (u8)(gUnitMarkerNameColour.a * alpha);
        at.x = 97.0f * scale.x + pos.x;
        at.y = -50.0f * scale.y + pos.y;
        at.x = screenWidenX(at.x);
        textDrawAligned(gFontTable.mpFonts[3], text, &at, &gUnitMarkerNameColour, (sU8Color*)kColourByteBlack, 0, (u16)(gDrawLayerCount - 5));
    }
}

extern "C" sU8Color unitComputeArmyColour(cUnit* unit) {
    int army = unit->getEffectiveArmy();
    if (unit->getInfo()->mAppearNeutral != 0 || unit->mbPOW) {
        army = 5;
    }
    sGUIColour colour;
    colour.rgba = colourOfWord(armyGetBarColour(army));
    return unit->adjustArmyColour(colourOf(colour));
}

// an army's bar colour (the clear colour while there is no HUD)
extern "C" u32 armyGetBarColour(u32 army) {
    if (!gHUDVariables) {
        return *(u32*)kColourByteBlack;
    }
    sGUIColour colour;
    switch (army) {
    case 0:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[0]);
        break;
    case 1:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[1]);
        break;
    case 2:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[2]);
        break;
    case 3:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[3]);
        break;
    case 4:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[4]);
        break;
    case 6:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[6]);
        break;
    case 5:
    default:
        colour.rgba = colourOfWord(gHUDVariables->mBarColours[5]);
        break;
    }
    return colour.packed;
}

// the text colour of a message style
extern "C" sU8Color hudGetMessageStyleColour(u8 style) {
    if (!gHUDVariables) {
        return colourOfWord(*(u32*)kColourByteBlack);
    }
    sGUIColour colour;
    switch (style) {
    case 0:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[0]);
        break;
    case 1:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[1]);
        break;
    case 2:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[2]);
        break;
    case 3:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[3]);
        break;
    case 4:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[4]);
        break;
    case 6:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[6]);
        break;
    case 5:
    default:
        colour.rgba = colourOfWord(gHUDVariables->mTextColours[5]);
        break;
    }
    return colour.rgba;
}

extern "C" u32 unitGetArmyColour(cUnit* unit) {
    int army = unit->getEffectiveArmy();
    if (unit->getInfo()->mAppearNeutral != 0 || unit->mbPOW) {
        army = 5;
    }
    return armyGetColour(army);
}

// an army's colour
extern "C" u32 armyGetColour(u32 army) {
    if (!gHUDVariables) {
        return *(u32*)kColourByteBlack;
    }
    sGUIColour colour;
    switch (army) {
    case 0:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[0]);
        break;
    case 1:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[1]);
        break;
    case 2:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[2]);
        break;
    case 3:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[3]);
        break;
    case 4:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[4]);
        break;
    case 6:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[6]);
        break;
    case 5:
    default:
        colour.rgba = colourOfWord(gHUDVariables->mArmyColours[5]);
        break;
    }
    return colour.packed;
}

// the colour of target's marker as seen by unit: grey when it shows on no radar or is neutral (army 5), red
// when hostile, green when unit may act on it (unitArmiesAreEqualOrArmy5) or they are allied, else grey; white without both
extern "C" u32 hudGetRelationColour(cOrderUnit* target, cOrderUnit* unit) {
    sGUIColour colour;
    colour.rgba.r = 0xFF;
    colour.rgba.g = 0xFF;
    colour.rgba.b = 0xFF;
    colour.rgba.a = 0xFF;
    if (target && unit) {
        if (((cUnit*)target)->getInfo()->mNoRadar || ((cUnit*)target)->getEffectiveArmy() == 5) {
            colour.rgba = colourOfWord(hudGetGreyColour());
        } else if (unitOwnersAreHostile((cNetObject*)unit, (cNetObject*)target)) {
            colour.rgba = colourOfWord(hudGetRedColour());
        } else if (unitArmiesAreEqualOrArmy5(unit, target, 0) || unitOwnersAreAllied((cNetObject*)unit, (cNetObject*)target)) {
            colour.rgba = colourOfWord(hudGetGreenColour());
        } else {
            colour.rgba = colourOfWord(hudGetGreyColour());
        }
    }
    return colour.packed;
}

extern "C" u32 hudGetRedColour() {
    sGUIColour colour;
    colour.rgba.r = 0xce;
    colour.rgba.g = 0x3e;
    colour.rgba.b = 0x3c;
    colour.rgba.a = 0xff;
    return colour.packed;
}

extern "C" u32 hudGetGreenColour() {
    sGUIColour colour;
    colour.rgba.r = 0x7e;
    colour.rgba.g = 0xd2;
    colour.rgba.b = 0x78;
    colour.rgba.a = 0xff;
    return colour.packed;
}

extern "C" u32 hudGetGreyColour() {
    sGUIColour colour;
    colour.rgba.r = 0x90;
    colour.rgba.g = 0x90;
    colour.rgba.b = 0x90;
    colour.rgba.a = 0xff;
    return colour.packed;
}

// the name shown for object (gTargetName): a unit's full display name, else its display name; a player's
// unit in a network game shows the player's name while the marker blink is on
extern "C" void hudUpdateTargetName(cOrderUnit* object, cObjectId) {
    const wchar_t* name = 0;
    if (object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = (cUnit*)object;
        if (unit->getInfo()->mDisplayFullNameStringID != -1) {
            cMissionData* texts = gMissionData;
            name = texts->getTextAux(unit->getInfo()->mDisplayFullNameStringID)->mpText;
        } else if (unit->getInfo()->mDisplayNameStringID != -1) {
            cMissionData* texts = gMissionData;
            name = texts->getTextAux(unit->getInfo()->mDisplayNameStringID)->mpText;
        }
        if (gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)unit) && gMarkerBlinkOn) {
            int slot = gGame.mpSession->mpPlayerUnits->findSlot((cNetObject*)unit);
            bool own = gGame.mpSession->getLocalPlayer() == slot;
            name = gGame.mpSession->getPlayerName(!own);
        }
    }
    gTargetName = name;
}

extern "C" void markerBlinkUpdate() {
    f32 step = gFrameTime;
    gMarkerBlinkPhase += step;
    if (gMarkerBlinkPhase >= 1.0f) {
        gMarkerBlinkOn = !gMarkerBlinkOn;
        gMarkerBlinkPhase = 0.0f;
    }
}

extern "C" f32 screenWidenX(f32 x) {
    if (gWideScreen) {
        return 1.375f * (x - 320.0f) + 320.0f;
    }
    return x;
}

extern "C" u32 hudGetWhiteColour(cOrderUnit*, cOrderUnit*) {
    sGUIColour colour;
    colour.rgba.r = 0xff;
    colour.rgba.g = 0xff;
    colour.rgba.b = 0xff;
    colour.rgba.a = 0xff;
    return colour.packed;
}
