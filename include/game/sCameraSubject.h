// The part of the camera target's data that the camera reads.
#ifndef GAME_SCAMERASUBJECT_H
#define GAME_SCAMERASUBJECT_H

#include "game/sVector4.h"

struct sCameraSubject {
  u8 pad_00[0x40];
  sVector4 mCamCloseUpPos;                   // the point the three results lie on the way
  u8 pad_50[0x80];
  f32 mLagFactor;
  f32 mMaximumCameraSpeed;                        // copied to cCamera::mMaximumCameraSpeed
  u8 pad_D8[8];
  f32 mVerticalMovementPitchFactor;                        // scales the air vehicle's pitch (sAirVehicleBase::mVerticalMovementPitchFactor)
};

#endif
