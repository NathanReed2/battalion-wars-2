// The wheel data of a moving unit: one record per wheel, interpolator
// and further node of the vehicle's model, filled by cSurfaceVehicle::onModelSet; the movement code walks them.
#ifndef GAME_SVEHICLEATTACHPOINTS_H
#define GAME_SVEHICLEATTACHPOINTS_H

#include "game/sVector4.h"

struct sContactNode;
struct cModelNode;

struct sAttachPoint {
  sVector4 mPosition;               // the node's local position, kept twice
  sVector4 mLocalPosition;
  sContactNode* mpNode;             // the model's node (found by its tag)
  f32 mRadius;                      // |half of the height of the node's box|
  f32 mSpinAngle;                       // cleared by the filler
  f32 mHeight;                      // the node's local y
  f32 mSpinSpeed;
  f32 mSuspensionOffset;
  u8 pad_38[4];
  u8 mAlternate;                    // wheel: the node is the replacement tag's ('b' for 'a', 'i' for 'h')
  u8 pad_3D[3];
};

// bit 2 of mFlags684 selects the blend of the two floats.
struct sVehicleAttachPoints {
  sAttachPoint mWheels[12];        // 12 wheels, then the extra nodes
  sAttachPoint mInterpolators[10];
  sAttachPoint mExtra[4];          // the nodes tagged 0x79-0x7C
  cModelNode* mpTreadModelRoot;            // the root of the tread model (surfaceVehicleCreateTreadModels stores it, only its being set is read)
  u32 mFlags684;                   // bit 0: set when the lowest wheel is below the model origin; bit 1: and the span is above 50
  f32 mFrontWheelZ;                     // the highest wheel node's z
  f32 mRearWheelZ;                     // the lowest
  f32 mFrontProbeOffsetY;                     // radius - height of the highest wheel (+ 0.2 when mpTreadModelRoot)
  f32 mRearProbeOffsetY;                     // the same for the lowest
  u8 mWheelCount;
  u8 mInterpolatorCount;
  u8 mExtraCount;
  u8 mAlternateWheels;             // wheels found under the replacement tag
  f32 mSteerAngle;                     // updateDying clears it with the counts
  f32 mLeftTreadUvOffset;                     // surfaceVehicleUpdateTreadUvOffsets: the left tread texture offset, kept in [0, 1) by fmod; drawTreads hands it to the tread model
  f32 mRightTreadUvOffset;                     // the right tread
};

#endif
