// The tuning of the player controls; gPlayerSettings points at the one object.
// The members onLevelLoaded computes from the registered properties are named after them.
#ifndef GAME_CPLAYERSETTINGS_H
#define GAME_CPLAYERSETTINGS_H

#include "game/cEntity.h"
#include "game/sVector4.h"
#include "game/sPlayerSettingsValues.h"

class cPlayerController;

class cPlayerControllers;
class cOrderUnit;

class cTypeList;
struct cObjectCreateArgs;

// The base that keeps gPlayerSettings pointing at the settings: the
// settings hand their address to its constructor; its destructor clears the pointer.
class cPlayerSettingsSingleton {
public:
    cPlayerSettingsSingleton(void* settings) { gPlayerSettings = static_cast<sPlayerSettingsValues*>(settings); }
    virtual ~cPlayerSettingsSingleton();
};

class cPlayerSettings : public cEntity, public cPlayerSettingsSingleton {
public:
    REFLECT_DECLARE(cPlayerSettings)

    cPlayerSettings();
    virtual ~cPlayerSettings();
    virtual void onLevelLoaded();                                                  // the copies for the player count and the frame time

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

    // the global mode data in use: onLevelLoaded copies the _SinglePlayer set for one player, else the _MultiPlayer set
  sVector4 mvGlobalModePositionOffset;
  sVector4 mvGlobalModeLookAtOffset;
  f32 mfGlobalLookModeLimitRotX;
  u32 mfGlobalLookModeLimitRotY;
  sVector4 mvGlobalModePositionOffset_SinglePlayer;
  sVector4 mvGlobalModeLookAtOffset_SinglePlayer;
  f32 mfGlobalLookModeLimitRotX_SinglePlayer;
  u32 mfGlobalLookModeLimitRotY_SinglePlayer;
  sVector4 mvGlobalModePositionOffset_MultiPlayer;
  sVector4 mvGlobalModeLookAtOffset_MultiPlayer;
  f32 mfGlobalLookModeLimitRotX_MultiPlayer;
  f32 FIND_TARGET_VIEW_ANGLE;
  f32 FIND_SECONDARY_TARGET_VIEW_ANGLE;
  f32 reflectMAX_AIM_TURN_ANGLE_PER_FRAME;
  f32 MAX_AIM_TURN_ANGLE_PER_FRAME;            // 30 * the reflected value * the frame time
  f32 reflectLOOK_FACTOR_PER_FRAME;
    f32 LOOK_FACTOR_PER_FRAME;                   // 30 * the reflected value * the frame time
    f32 mFollowerStepFraction;                                  // 30 * 0.2 * the frame time
    f32 MIN_CAM_X;
    f32 MAX_CAM_X;
    f32 reflectADD_LIMIT_PER_FRAME_LRUD;
    f32 ADD_LIMIT_PER_FRAME_LRUD;                // the reflected value * the frame time
    f32 CRUISE_MIN;
    f32 reflectNUM_CRUISE_DRIFT_SECONDS;
    u32 NUM_CRUISE_DRIFT_SECONDS;                // the reflected seconds in frames
    f32 mMinPitchStep;
    f32 mMinTurnStep;
    f32 mMinRollStep;
    f32 MIN_VALUE_ROLL_STRAFE_LR;
    f32 mMinStrafeStep;
    f32 TOO_MUCH_WALK_FOR_STRAFE;
    f32 DECAL_START_RADIUS;
    f32 DECAL_MAX_RADIUS;
    f32 reflectDECAL_RADIUS_FRAME_INCREMENT;
    f32 DECAL_RADIUS_FRAME_INCREMENT;            // the reflected value * the frame time
    f32 reflectDECAL_RADIUS_FRAME_DECREMENT;
    f32 DECAL_RADIUS_FRAME_DECREMENT;            // the reflected value * the frame time
    f32 DOUBLE_TAP_MAX_TIME;
    f32 mDoubleTapWindow;                                  // DOUBLE_TAP_MAX_TIME
    f32 DELAYED_RELEASE_FROM_HUD_STREAMED;
  f32 mHeldTimeLimit;                                // DOUBLE_TAP_MAX_TIME
  f32 reflectDECAL_FLASH_NUM_SECONDS;
  u32 DECAL_FLASH_NUM_SECONDS;                // the reflected seconds in frames
  f32 SEND_UNIT_RELEASE_DELAY;                                // DELAYED_RELEASE_FROM_HUD_STREAMED
  f32 SEND_UNIT_BUTTON_HELD_MIN_TIME;         // set to DOUBLE_TAP_MAX_TIME
  f32 CALL_UNIT_RELEASE_DELAY;                                // DELAYED_RELEASE_FROM_HUD_STREAMED
  f32 reflectLOCAL_CALL_EXPAND_SECONDS;
  u32 LOCAL_CALL_EXPAND_SECONDS;              // the reflected seconds in frames
  f32 SEND_PULSE_TIME;
  f32 mfCoverPointRadius;
};

extern "C" {
int unitIsCommandedByLocalPlayer(cPlayerControllers*, cOrderUnit* unit);
cPlayerController* unitFindLocalPlayer(const cOrderUnit* unit);
void controllersCreate(cPlayerControllers* self, u32 count, u32);
void controllersUpdateFreeLookAndRespawn(cPlayerControllers* self);
}

#endif
