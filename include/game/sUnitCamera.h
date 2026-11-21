// The camera block of a unit's type data: a second, non-virtual base of cCharacterBase and cBuildingImpBase.
// The camera code reaches it by a pointer conversion with a null test (cameraUpdate's cameraSubjectOf; sCameraSubject is its
// view there). Names from cCharacterBase's registered
// properties; the building registers fewer of them.
#ifndef GAME_SUNITCAMERA_H
#define GAME_SUNITCAMERA_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/cSurfaceVehiclePhysics.h"                  // sVector4Copy

struct sUnitCamera {
    sUnitCamera() {
        mCamPos = gOrigin;
        mCamPos2.x = 0.0f;
        mCamPos2.y = 20.0f;
        mCamPos2.z = -30.0f;
        mCamPos2.w = 1.0f;
        mCamLookPos = gOrigin;
        mCamLookPos2 = gOrigin;
        mCamCloseUpPos.x = 0.5f;
        mCamCloseUpPos.y = 2.1f;
        mCamCloseUpPos.z = -1.0f;
        mCamCloseUpPos.w = 1.0f;
        mMultiplayerCamPos = gOrigin;
        mMultiplayerCamLookPos = gOrigin;
        mMeleeCamPos = gOrigin;
        mMeleeCamLookPos = gOrigin;
        mMeleeCamCloseUpPos = gOrigin;
        mPivotOffset = gOrigin;
        mMeleePivotOffset = gOrigin;
        mCamFocusOffset = gOrigin;
        mLagFactor = 0.1f;
        mMaximumCameraSpeed = 10.0f;
        mCameraRotateFactor = 1.0f;
        mMeleeCameraTimeout = 6.0f;
        mVerticalMovementPitchFactor = 1.0f;
    }

  sVector4Copy mCamPos;
  sVector4Copy mCamPos2;
  sVector4Copy mCamLookPos;
  sVector4Copy mCamLookPos2;
  sVector4Copy mCamCloseUpPos;
  sVector4Copy mMultiplayerCamPos;
  sVector4Copy mMultiplayerCamLookPos;
  sVector4Copy mMeleeCamPos;
  sVector4Copy mMeleeCamLookPos;
  sVector4Copy mMeleeCamCloseUpPos;
  sVector4Copy mPivotOffset;
  sVector4Copy mMeleePivotOffset;
  sVector4Copy mCamFocusOffset;             // not registered: y is set from the model when it is asked for
  f32 mLagFactor;
  f32 mMaximumCameraSpeed;
  f32 mCameraRotateFactor;
  f32 mMeleeCameraTimeout;
  f32 mVerticalMovementPitchFactor;                      // sAirVehicleBase's copy is mVerticalMovementPitchFactor
};

#endif
