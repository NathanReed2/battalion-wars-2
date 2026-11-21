// The object gPlayerSettings points to (set by cPlayerSettings): the tuning values of the local player's controls.
#ifndef GAME_SPLAYERSETTINGSVALUES_H
#define GAME_SPLAYERSETTINGSVALUES_H

#include "game/gtypes.h"

struct sPlayerSettingsValues {
  u8 pad_00[0x8C];
  f32 FIND_TARGET_VIEW_ANGLE;
  f32 FIND_SECONDARY_TARGET_VIEW_ANGLE;
  u8 pad_94[4];
  f32 MAX_AIM_TURN_ANGLE_PER_FRAME;                      // passed to the controller aim ramp
  u8 pad_9C[4];
  f32 LOOK_FACTOR_PER_FRAME;
  f32 mAimFollowStep;                      // the follower's step while the aim has no point
  f32 MIN_CAM_X;                      // the barrel limits when the unit has no weapon record
  f32 MAX_CAM_X;
  u8 pad_B0[4];
  f32 ADD_LIMIT_PER_FRAME_LRUD;                      // the step of the controller's input ramp per update
  f32 CRUISE_MIN;                      // inputs below it start the ramp at 0
  u8 pad_BC[4];
  u32 NUM_CRUISE_DRIFT_SECONDS;                      // the number of updates the ramp takes
  f32 mMinBarrelInput;                      // the smallest barrel input that counts
  f32 mMinTurretInput;                      // the smallest turret input that counts
  u8 pad_CC[0xD0 - 0xCC];
  f32 MIN_VALUE_ROLL_STRAFE_LR;                      // the smallest side input that starts a roll or a turn
  u8 pad_D4[0xDC - 0xD4];
  f32 DECAL_START_RADIUS;
  u8 pad_E0[0xF0 - 0xE0];
  f32 DECAL_RADIUS_FRAME_DECREMENT;
  f32 DOUBLE_TAP_MAX_TIME;                      // the time a second press of an item counts as a double press
  u8 pad_F8[0x100 - 0xF8];
  f32 mMinItemHoldTime;
};

extern sPlayerSettingsValues* gPlayerSettings;

#endif
