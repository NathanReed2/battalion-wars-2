// One sample of the Wii Remote library (KPADStatus of revolution/KPAD/KPAD.h, 0x84 bytes) with the game's vector types.
// Layout and names follow the SDK's; cHardwarePad reads the 17 samples kept per channel.
#ifndef GAME_SKPADSAMPLE_H
#define GAME_SKPADSAMPLE_H

#include "game/gtypes.h"
#include "game/sVector2Pod.h"
#include "game/sVector3.h"

struct sKpadSample {
  u32 hold;
  u32 trig;
  u32 release;
  sVector3 acc;
  f32 acc_value;
  f32 acc_speed;
  sVector2Pod pos;
  sVector2Pod vec;
  f32 speed;
  sVector2Pod horizon;
  sVector2Pod hori_vec;
  f32 hori_speed;
  f32 dist;
  f32 dist_vec;
  f32 dist_speed;
  sVector2Pod acc_vertical;
  u8 dev_type;             // 1 Nunchuk, 2 Classic Controller
  s8 wpad_err;
  s8 dpd_valid_fg;
  u8 data_format;
    union {                             // KPADEXStatus
        struct {                        // fs: Nunchuk
  f32 stick[2];
  sVector3 acc;
  f32 acc_value;
  f32 acc_speed;
        } fs;
        struct {                        // cl: Classic Controller
  u32 hold;
  u32 trig;
  u32 release;
  f32 lstick[2];
  f32 rstick[2];
  f32 ltrigger;
  f32 rtrigger;
        } cl;
    } ex;
};

#endif
