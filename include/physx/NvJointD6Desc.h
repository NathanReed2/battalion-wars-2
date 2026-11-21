// The D6 part of the core joint's description (NpD6Joint's loadFromDesc and NpScene's createJoint build it;
// the core's loadFromDesc and the scene's D6 joint creator take it with the common part).
#ifndef PHYSX_NVJOINTD6DESC_H
#define PHYSX_NVJOINTD6DESC_H

#include "physx/Joint.h"
#include "physx/NxQuat.h"
#include "physx/NxVec3.h"

// Its records construct the core's defaults (NxD6JointDesc's members).
struct NvJointD6Desc {
  int xMotion;
  int yMotion;
  int zMotion;
  int twistMotion;
  int swing1Motion;
  int swing2Motion;
  NxJointLimitSoftDesc linearLimit;
  NxJointLimitSoftDesc swing1Limit;
  NxJointLimitSoftDesc swing2Limit;
  NxJointLimitSoftPairDesc twistLimit;
  NxJointDriveDesc linearDrive[3];
  NxJointDriveDesc twistDrive;
  NxJointDriveDesc swingDrive;
  NxJointDriveDesc slerpDrive;
  NxVec3 drivePosition;
  NxQuat driveOrientation;
  NxVec3 driveLinearVelocity;
  NxVec3 driveAngularVelocity;
  int projectionMode;
  f32 projectionDistance;
  f32 projectionAngle;
  f32 gearRatio;
  u32 flags;
};

#endif
