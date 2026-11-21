// Aiming helpers: turning a rotation toward a pitch or a yaw, and angle wrapping.
#ifndef GAME_AIM_MATH_H
#define GAME_AIM_MATH_H

#include "game/gtypes.h"

struct sQuaternion;

f32 turnPitchToward(sQuaternion*, f32, f32);                    // (rotation, target pitch, largest step) -> the new pitch
f32 turnYawToward(sQuaternion*, f32, f32, f32, f32);            // (rotation, target yaw, lowest yaw, highest yaw, largest step) -> the new yaw
f32 wrapAngle(f32);                                             // into [0, 2 pi)
f32 wrapAngleSigned(f32);                                       // into (-pi, pi]

#endif
