// The units' HUD icons: a unit's sprite or HUD element, its marker swing,
// and the eCommandIconType registration.
#include "game/cObject.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/cHUDUnitSelectorLists.h"
#include "game/startup_calls.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerController.h"
#include "game/net/cGame.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/sVec2.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cSprite.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/sControllerStateSet.h"
#include "game/cEnumDescriptor.h"
#include "game/net/placement_new.h"
#include "game/cMemTag.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/msl_math_calls.h"
#include "game/sHeapArena.h"
#include "game/hudUnitIcons.h"

extern "C" {
int unitFindFirstActionAnswer(cUnit* unit, cUnit** other, int);
}

extern u32 gGameFrame;                // frame counter

cSprite* unitGetSprite(cUnit* unit) {
    return unit->getInfo()->mUnitSprite;
}

// the widget id per unit kind, for the own army and the others
u32 sActionKindWidgetIds[19] = {0xE5, 0x14, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x22, 0x23, 0x27, 0x26, 0x25, 0x21, 0x24};
u32 sActionKindWidgetIdsSelected[19] = {0xE5, 0x28, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x36, 0x37, 0x3B, 0x3A, 0x39, 0x35, 0x38};

cSprite* hudGetUnitElement(cUnit* unit, cHUD* hud) {
    cSprite* found = 0;
    cUnit* other = 0;
    if (gGame.mIsNetworkGame) {
        int local = gGame.mpSession->getLocalPlayer();
        cNetObject* own = gGame.mpSession->mpPlayerUnits->getSlotObject(local);
        if (own == (cNetObject*)unit) {
            return hud->getWidget(0x15);
        }
        if (local >= 0) {
            cUnit* peer = (cUnit*)gGame.mpSession->mpPlayerUnits->getSlotObject(1 - local);
            if (peer && objectIsLive(peer) && peer == unit) {
                return hud->getWidget(0x16);
            }
        }
    } else if (unit->mpPlayer) {
        return hud->getWidget(0x14);
    }
    int kind = unitFindFirstActionAnswer(unit, &other, 0);
    if (kind) {
        if (other && kind == 6) {
            if (other->isKindOf(&cUnit::sClass)) {
                found = unitGetSprite(other);
            }
        } else {
            found = hud->getWidget(unitIsSelectedByLocalPlayer(unit) ? sActionKindWidgetIdsSelected[kind] : sActionKindWidgetIds[kind]);
        }
    }
    return found;
}

f32 hudCalcUnitSwing(cUnit* unit, f32 amplitude) {
    if (unitIsSelectedByLocalPlayer(unit)) {
        f32 angle = 0.017453292f * (15.0f * (gGameFrame % 24));
        return amplitude * (f32)sin(angle);
    }
    return 0.0f;
}

// The static initialiser
#define ENUM_VALUE(name, value) cEnumValue(name, value)

static cEnumDescriptor sCommandIconType("eCommandIconType",
    ENUM_VALUE("ICON_NO_ICON", 0) | ENUM_VALUE("ICON_COMMANDER", 1) | ENUM_VALUE("ICON_FOLLOWING", 2) | ENUM_VALUE("ICON_EMPTY", 3)
    | ENUM_VALUE("ICON_MOVE_TO_POSITION", 4) | ENUM_VALUE("ICON_MOVE_TO_HEALTH_PICKUP", 5)
    | ENUM_VALUE("ICON_MOVE_TO_ENTER_VEHICLE", 6) | ENUM_VALUE("ICON_SEEN_ENEMY", 7) | ENUM_VALUE("ICON_RADIO_MESSAGE", 8)
    | ENUM_VALUE("ICON_ATTACK", 9) | ENUM_VALUE("ICON_DEAD", 10) | ENUM_VALUE("ICON_WAIT", 11) | ENUM_VALUE("ICON_GUARD", 0x11)
    | ENUM_VALUE("ICON_MOVE_TO_REPAIR_PICKUP", 12) | ENUM_VALUE("ICON_INACTIVE", 13));

// a dark translucent colour (alpha 110) the HUD draws with, stored by the static initialiser
struct sHudColour {
    u8 r, g, b, a;
    u8 pad_4[4];                                // nothing sets or reads the second word
    sHudColour(u8 red, u8 green, u8 blue, u8 alpha) : r(red), g(green), b(blue), a(alpha) {}
};
sHudColour gHudShadowColour(0, 0, 0, 0x6E);

// an unreferenced zero
extern const f32 gUnitIconsZero = 0.0f;
