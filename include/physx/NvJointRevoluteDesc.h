// The revolute part of the core joint's description (the last argument of the joint base's load, which hands it
// to the core's loadFromDesc with the common part; NpRevoluteJoint's loadFromDesc and NpScene's createJoint build it).
#ifndef PHYSX_NVJOINTREVOLUTEDESC_H
#define PHYSX_NVJOINTREVOLUTEDESC_H

#include "physx/NpJointDesc.h"

struct NvJointRevoluteDesc {
  NxJointLimitPairDesc limit;
  NxMotorDesc motor;
  NxSpringDesc spring;
  int projectionMode;
  f32 projectionDistance;
  f32 projectionAngle;
  int flags;
};

#endif
