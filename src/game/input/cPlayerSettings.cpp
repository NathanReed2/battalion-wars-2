// The HUD feedback calls, cPlayerSettings and the local player singleton's functions.
#include "game/cPlayerSettings.h"
#include "game/ReflectClass.h"
#include "game/net/cPlayerController.h"
#include "game/cAirVehicle.h"
#include "game/frame_time.h"
#include "game/cControllerSet1ItemGate.h"
#include "game/cControllerSet2ItemGate.h"
#include "game/cPointerItemGate.h"
#include "game/cStickItemGate.h"
#include "game/cPlayerAim.h"
#include "game/cUnitGroupSelector.h"
#include "game/cUnit.h"
#include "game/net/cAttachedWeapon.h"
#include "game/net/cOrderUnit.h"
#include "game/net/sVec2.h"
#include "game/cLevelSettings.h"
#include "game/cSKUSpecificData.h"
#include "game/kuju_ps.h"
#include "game/cHUD.h"
#include "game/cHUDSoundBlock.h"
#include "game/cCamera.h"
#include "game/camera_fade_calls.h"
#include "game/cReflectionManager.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSVector4PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cMemTag.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"

class cHUD;
class cUnit;

extern cMemTag gLevelTag;

extern "C" {
void hudReticuleHide(cHUD* hud, int hidden);         // cHUD defines these five with the HUD alone (each
void hudReticuleSetLocked(cHUD* hud, cOrderUnit* target);  // passes the arguments on to the reticule
void hudReticuleSetTarget(cHUD* hud, cOrderUnit* target, s32 distance);
void hudReticuleSetLockTarget(cHUD* hud, cOrderUnit* target, s32 distance);
void hudReticuleSetStateOverride(cHUD* hud, int flag);
}

// ---- sAirVehicleInput: the air vehicle inputs of the controller ----

sHUDFeedback::sHUDFeedback() {
}

sHUDFeedback::~sHUDFeedback() {
}

// the current camera as a cCamera (null for none; cCameraFade)
static inline cCamera* asCamera(cObjectHeader* object) {
    return object ? static_cast<cCamera*>(object) : 0;
}

// the HUD sound block's sound of a controller event, played at the current camera; 0 for an event without one
extern "C" int hudPlayEventSound(sHUDFeedback* self, int event) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        int sound;
        switch (event) {
        case 1:
            sound = 5;
            break;
        case 2:
            sound = 6;
            break;
        case 3:
            sound = 0;
            break;
        case 4:
            sound = 1;
            break;
        case 5:
            sound = 2;
            break;
        case 6:
            sound = 2;
            break;
        case 7:
            sound = 7;
            break;
        case 8:
            sound = 8;
            break;
        case 9:
            sound = 9;
            break;
        case 10:
            sound = 10;
            break;
        case 11:
            sound = 12;
            break;
        case 23:
            sound = 42;
            break;
        case 12:
            sound = 13;
            break;
        case 13:
            sound = 29;
            break;
        case 14:
            sound = 30;
            break;
        case 15:
            sound = 32;
            break;
        case 16:
            sound = 33;
            break;
        case 17:
            sound = 11;
            break;
        case 18:
            sound = 34;
            break;
        case 19:
            sound = 40;
            break;
        case 20:
            sound = 41;
            break;
        case 21:
            sound = 14;
            break;
        case 22:
            sound = 15;
            break;
        default:
            return 0;
        }
        cObjectId id = gCurrentCameraIds[0];
        cCamera* camera = asCamera(cReflectionManager::get().findObject(id));
        if (camera) {
            soundBlockPlay(hud->mSoundBlock, sound, &camera->mPosition);
        }
    }
    return 1;
}

extern "C" void hudSetReticuleHidden(sHUDFeedback* self, int hidden) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        hudReticuleHide(hud, hidden);
    }
}

extern "C" void hudSetReticuleLocked(sHUDFeedback* self, cOrderUnit* target) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        hudReticuleSetLocked(hud, target);
    }
}

extern "C" void hudSetReticuleTarget(sHUDFeedback* self, cOrderUnit* target, s32 distance) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        hudReticuleSetTarget(hud, target, distance);
    }
}

extern "C" void hudSetReticuleLockTarget(sHUDFeedback* self, cOrderUnit* target, s32 distance) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        hudReticuleSetLockTarget(hud, target, distance);
    }
}

extern "C" void hudSetReticuleStateOverride(sHUDFeedback* self, int flag) {
    cHUD* hud = self->mpController->mpHUD;
    if (hud) {
        hudReticuleSetStateOverride(hud, flag);
    }
}

// ---- cPlayerSettings ----

// the frame rate, read at each use
static inline f32 frameRate() {
    return gFrameRate;
}

REFLECT_REGISTER_PROPERTY(cPlayerSettings)

REFLECT_SAVE(cPlayerSettings)

REFLECT_CREATE(cPlayerSettings)

REFLECT_ISKINDOF(cPlayerSettings, cEntity)

REFLECT_RESOLVE(cPlayerSettings, cEntity)

REFLECT_GET_CLASS(cPlayerSettings)

REFLECT_PROPERTIES(cPlayerSettings, cEntity)

// the defaults; the global mode data in use starts as the single player set
cPlayerSettings::cPlayerSettings()
    : cPlayerSettingsSingleton(this),
      mvGlobalModePositionOffset_SinglePlayer(0.0f, 30.0f, -45.0f, 1.0f),
      mvGlobalModeLookAtOffset_SinglePlayer(0.0f, 0.0f, 35.0f, 1.0f),
      mfGlobalLookModeLimitRotX_SinglePlayer(0.5235988f),
      mvGlobalModePositionOffset_MultiPlayer(0.0f, 30.0f, -70.0f, 1.0f),
      mvGlobalModeLookAtOffset_MultiPlayer(0.0f, 0.0f, 30.0f, 1.0f),
      mfGlobalLookModeLimitRotX_MultiPlayer(0.5235988f) {
    psCopyVec4(&mvGlobalModePositionOffset, &mvGlobalModePositionOffset_SinglePlayer);
    psCopyVec4(&mvGlobalModeLookAtOffset, &mvGlobalModeLookAtOffset_SinglePlayer);
    mfGlobalLookModeLimitRotX = mfGlobalLookModeLimitRotX_SinglePlayer;

    FIND_TARGET_VIEW_ANGLE = 0.02617994f;
    FIND_SECONDARY_TARGET_VIEW_ANGLE = 0.27925268f;
    reflectMAX_AIM_TURN_ANGLE_PER_FRAME = 0.06981317f;
    MAX_AIM_TURN_ANGLE_PER_FRAME = 30.0f * (reflectMAX_AIM_TURN_ANGLE_PER_FRAME * frameTime());
    reflectLOOK_FACTOR_PER_FRAME = 0.05f;
    LOOK_FACTOR_PER_FRAME = 30.0f * (reflectLOOK_FACTOR_PER_FRAME * frameTime());
    mFollowerStepFraction = 30.0f * (0.2f * frameTime());

    reflectADD_LIMIT_PER_FRAME_LRUD = 1.0f;
    ADD_LIMIT_PER_FRAME_LRUD = reflectADD_LIMIT_PER_FRAME_LRUD * frameTime();
    CRUISE_MIN = 0.25f;
    reflectNUM_CRUISE_DRIFT_SECONDS = 2.0f;
    NUM_CRUISE_DRIFT_SECONDS = reflectNUM_CRUISE_DRIFT_SECONDS * frameRate();

    mMinPitchStep = 1e-5f;
    mMinTurnStep = 1e-5f;
    mMinRollStep = 0.01f;
    mMinStrafeStep = 0.01f;
    MIN_VALUE_ROLL_STRAFE_LR = 0.3f;
    TOO_MUCH_WALK_FOR_STRAFE = 0.3f;
    MIN_CAM_X = -1.0471976f;
    MAX_CAM_X = 1.0471976f;

    DECAL_START_RADIUS = 3.0f;
    DECAL_MAX_RADIUS = 15.0f;
    reflectDECAL_RADIUS_FRAME_INCREMENT = 40.0f;
    DECAL_RADIUS_FRAME_INCREMENT = reflectDECAL_RADIUS_FRAME_INCREMENT * frameTime();
    reflectDECAL_RADIUS_FRAME_DECREMENT = 60.0f;
    DECAL_RADIUS_FRAME_DECREMENT = reflectDECAL_RADIUS_FRAME_DECREMENT * frameTime();

    DOUBLE_TAP_MAX_TIME = 0.005f;
    mDoubleTapWindow = DOUBLE_TAP_MAX_TIME;
    DELAYED_RELEASE_FROM_HUD_STREAMED = 0.25f;
    mHeldTimeLimit = DOUBLE_TAP_MAX_TIME;
    reflectDECAL_FLASH_NUM_SECONDS = 1.0f;
    DECAL_FLASH_NUM_SECONDS = reflectDECAL_FLASH_NUM_SECONDS * frameRate();
    SEND_UNIT_RELEASE_DELAY = DELAYED_RELEASE_FROM_HUD_STREAMED;
    SEND_UNIT_BUTTON_HELD_MIN_TIME = 0.25f;
    CALL_UNIT_RELEASE_DELAY = DELAYED_RELEASE_FROM_HUD_STREAMED;
    reflectLOCAL_CALL_EXPAND_SECONDS = 0.6666f;
    LOCAL_CALL_EXPAND_SECONDS = reflectLOCAL_CALL_EXPAND_SECONDS * frameRate();
    SEND_PULSE_TIME = 0.25f;
    mfCoverPointRadius = 1.25f;
}

cPlayerSettings::~cPlayerSettings() {
}

int cPlayerSettings::getPool() {
    return 0;
}

void cPlayerSettings::endCreate() {
}

// the global mode data for the number of players, and the values per frame
void cPlayerSettings::onLevelLoaded() {
    if (gPlayerControllers->mCount == 1) {
        psCopyVec4(&mvGlobalModePositionOffset, &mvGlobalModePositionOffset_SinglePlayer);
        psCopyVec4(&mvGlobalModeLookAtOffset, &mvGlobalModeLookAtOffset_SinglePlayer);
        mfGlobalLookModeLimitRotX = mfGlobalLookModeLimitRotX_SinglePlayer;
    } else {
        psCopyVec4(&mvGlobalModePositionOffset, &mvGlobalModePositionOffset_MultiPlayer);
        psCopyVec4(&mvGlobalModeLookAtOffset, &mvGlobalModeLookAtOffset_MultiPlayer);
        mfGlobalLookModeLimitRotX = mfGlobalLookModeLimitRotX_MultiPlayer;
    }
    MAX_AIM_TURN_ANGLE_PER_FRAME = 30.0f * (reflectMAX_AIM_TURN_ANGLE_PER_FRAME * frameTime());
    LOOK_FACTOR_PER_FRAME = 30.0f * (reflectLOOK_FACTOR_PER_FRAME * frameTime());
    ADD_LIMIT_PER_FRAME_LRUD = reflectADD_LIMIT_PER_FRAME_LRUD * frameTime();
    NUM_CRUISE_DRIFT_SECONDS = reflectNUM_CRUISE_DRIFT_SECONDS * frameRate();
    DECAL_RADIUS_FRAME_INCREMENT = reflectDECAL_RADIUS_FRAME_INCREMENT * frameTime();
    DECAL_RADIUS_FRAME_DECREMENT = reflectDECAL_RADIUS_FRAME_DECREMENT * frameTime();
    DECAL_FLASH_NUM_SECONDS = reflectDECAL_FLASH_NUM_SECONDS * frameRate();
    LOCAL_CALL_EXPAND_SECONDS = reflectLOCAL_CALL_EXPAND_SECONDS * frameRate();
    mDoubleTapWindow = DOUBLE_TAP_MAX_TIME;
    mHeldTimeLimit = DOUBLE_TAP_MAX_TIME;
    SEND_UNIT_BUTTON_HELD_MIN_TIME = DOUBLE_TAP_MAX_TIME;
    CALL_UNIT_RELEASE_DELAY = DELAYED_RELEASE_FROM_HUD_STREAMED;
    SEND_UNIT_RELEASE_DELAY = DELAYED_RELEASE_FROM_HUD_STREAMED;
}

// ---- cPlayerControllers: the local players' controllers (gPlayerControllers) ----

// the controller of a player
static inline cPlayerController* controllerAt(cPlayerControllers* self, u32 i) {
    return reinterpret_cast<cPlayerController*>(self->mpPlayer[i]);
}

cPlayerControllers::cPlayerControllers() {
    mCount = 0;
    mpPlayer[0] = 0;
    mpPlayer[1] = 0;
}

// empty; called with 1 after the constructor
extern "C" void controllersConfigure(cPlayerControllers*, int) {
}

cPlayerControllers::~cPlayerControllers() {
}

// a controller for each of count players, then their reset
extern "C" void controllersCreate(cPlayerControllers* self, u32 count, u32) {
    self->mCount = count;
    for (u32 i = 0; i < self->mCount; i++) {
        self->mpPlayer[i] = reinterpret_cast<cPlayerControllerView*>(new cPlayerController(i));
    }
    for (u32 i = 0; i < self->mCount; i++) {
        controllerReset(controllerAt(self, i));
    }
}

extern "C" void controllersInitWidgetSprites(cPlayerControllers* self) {
    for (u32 i = 0; i < self->mCount; i++) {
        controllerInitWidgetSprites(controllerAt(self, i));
    }
}

// the player settings when there are none yet, then on each controller
extern "C" void controllersResetForMission(cPlayerControllers* self) {
    if (!gPlayerSettings) {
        new (gLevelTag, 0) cPlayerSettings;
    }
    for (u32 i = 0; i < self->mCount; i++) {
        controllerResetForMission(controllerAt(self, i));
    }
}

// frees each controller's widget sprites and deletes it; the player settings pointer is cleared
extern "C" void controllersDestroy(cPlayerControllers* self) {
    for (u32 i = 0; i < self->mCount; i++) {
        if (controllerAt(self, i)) {
            controllerFreeWidgetSprites(controllerAt(self, i));
            delete controllerAt(self, i);
            self->mpPlayer[i] = 0;
        }
    }
    if (gPlayerSettings) {
        gPlayerSettings = 0;
    }
}

// whether the object is the own unit of a local player (player 0's in a network game)
extern "C" int unitIsCommandedByLocalPlayer(cPlayerControllers*, cOrderUnit* unit) {
    for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
        if (unit == controllerAt(gPlayerControllers, gGame.mIsNetworkGame ? 0 : i)->mpOwnUnit) {
            return 1;
        }
    }
    return 0;
}

extern "C" int unitHasLocalPlayer(cOrderUnit* unit) {
    return unitFindLocalPlayer(unit) != 0;
}

// the local player of the unit's army (player 0's in a network game), else 0
extern "C" cPlayerController* unitFindLocalPlayer(const cOrderUnit* unit) {
    s32 army = unit->mArmy;
    for (u32 i = 0; i < gGame.getLocalPlayerCount(); i++) {
        if (army == controllerAt(gPlayerControllers, gGame.mIsNetworkGame ? 0 : i)->mArmy) {
            return controllerAt(gPlayerControllers, gGame.mIsNetworkGame ? 0 : i);
        }
    }
    return 0;
}

// on each controller
extern "C" void controllersUpdateFreeLookAndRespawn(cPlayerControllers* self) {
    u32 i;
    cPlayerControllers* players = gPlayerControllers;
    for (i = 0; i < players->mCount; i++) {
        controllerUpdateFreeLookAndRespawn(controllerAt(self, i));
    }
}

cPlayerControllersSingleton::~cPlayerControllersSingleton() {
    gPlayerControllers = 0;
}

cPlayerSettingsSingleton::~cPlayerSettingsSingleton() {
    gPlayerSettings = 0;
}

// --- static initialiser: the class's name, type list, descriptor and "Default" group, then its properties ---

REFLECT_STATICS(cPlayerSettings, cEntity, cPlayerSettings::create, cTypeLink(0))

REFLECT_REGISTRAR(cPlayerSettingsRegistrar, sPlayerSettingsRegistrar)

inline cPlayerSettingsRegistrar::cPlayerSettingsRegistrar() {
    static cPropertyGroup sGlobalMode(cFxString("Global_Mode"), cFxStringBuf("Global Mode Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSVector4PropertyDef, cPlayerSettings, "sVector4", mvGlobalModePositionOffset_SinglePlayer, 1, 0x10);
    REFLECT_PROPERTY(cSVector4PropertyDef, cPlayerSettings, "sVector4", mvGlobalModeLookAtOffset_SinglePlayer, 1, 0x10);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", mfGlobalLookModeLimitRotX_SinglePlayer, 1, 4);
    REFLECT_PROPERTY(cSVector4PropertyDef, cPlayerSettings, "sVector4", mvGlobalModePositionOffset_MultiPlayer, 1, 0x10);
    REFLECT_PROPERTY(cSVector4PropertyDef, cPlayerSettings, "sVector4", mvGlobalModeLookAtOffset_MultiPlayer, 1, 0x10);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", mfGlobalLookModeLimitRotX_MultiPlayer, 1, 4);
    static cPropertyGroupEnd sGlobalModeEnd;
    static cPropertyGroup sTargeting(cFxString("Targeting"), cFxStringBuf("Targeting Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", FIND_TARGET_VIEW_ANGLE, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", FIND_SECONDARY_TARGET_VIEW_ANGLE, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectLOOK_FACTOR_PER_FRAME, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectMAX_AIM_TURN_ANGLE_PER_FRAME, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", MIN_CAM_X, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", MAX_CAM_X, 1, 4);
    static cPropertyGroupEnd sTargetingEnd;
    static cPropertyGroup sLookTransition(cFxString("Look_Transition"), cFxStringBuf("Look Transition Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectADD_LIMIT_PER_FRAME_LRUD, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", CRUISE_MIN, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectNUM_CRUISE_DRIFT_SECONDS, 1, 4);
    static cPropertyGroupEnd sLookTransitionEnd;
    static cPropertyGroup sMovement(cFxString("Movement"), cFxStringBuf("Movement Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", MIN_VALUE_ROLL_STRAFE_LR, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", TOO_MUCH_WALK_FOR_STRAFE, 1, 4);
    static cPropertyGroupEnd sMovementEnd;
    static cPropertyGroup sGroundDecal(cFxString("Ground_Decal"), cFxStringBuf("Ground Decal Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", DECAL_START_RADIUS, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", DECAL_MAX_RADIUS, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectDECAL_RADIUS_FRAME_INCREMENT, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectDECAL_RADIUS_FRAME_DECREMENT, 1, 4);
    static cPropertyGroupEnd sGroundDecalEnd;
    static cPropertyGroup sCallAndSend(cFxString("Call_And_Send"), cFxStringBuf("Call and Send Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", DOUBLE_TAP_MAX_TIME, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", SEND_UNIT_BUTTON_HELD_MIN_TIME, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", DELAYED_RELEASE_FROM_HUD_STREAMED, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectDECAL_FLASH_NUM_SECONDS, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", reflectLOCAL_CALL_EXPAND_SECONDS, 1, 4);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", SEND_PULSE_TIME, 1, 4);
    static cPropertyGroupEnd sCallAndSendEnd;
    static cPropertyGroup sCover(cFxString("Cover"), cFxStringBuf("Cover Point Data"), &cPlayerSettings::sClass);
    REFLECT_PROPERTY(cSFloatPropertyDef, cPlayerSettings, "sFloat", mfCoverPointRadius, 1, 4);
    static cPropertyGroupEnd sCoverEnd;
}
