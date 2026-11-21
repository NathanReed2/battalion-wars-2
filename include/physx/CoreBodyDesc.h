// The record the core scene makes a body from. The actor fills it on its stack
// from the actor's pose and the body descriptor (NxActorDesc.h).
#ifndef PHYSX_COREBODYDESC_H
#define PHYSX_COREBODYDESC_H

#include "physx/px_types.h"
#include "physx/NxVec3.h"
#include "physx/NxQuat.h"

struct CoreBodyDesc {
  NxQuat orientation;    // the actor's orientation
  NxVec3 position;    // the actor's position
  NxQuat massOrientation;    // the mass frame's orientation (identity without a mass frame)
  NxVec3 massPosition;    // the mass frame's position
  NxVec3 linearVelocity;
  NxVec3 angularVelocity;
  f32 wakeUpCounter;
  f32 linearDamping;
  f32 angularDamping;
  f32 inverseMass;       // 1 / mass (1 without a mass frame)
  NxVec3 inverseInertia;    // the reciprocal of the inertia tensor (1, 1, 1 without a mass frame)
  f32 sleepLinVelSq;       // squared
  f32 sleepAngVelSq;       // squared
  f32 maxAngVelSq;       // squared
  f32 CCDMotionThreshold;
  u32 flags;
  u32 solverIterationCount;
};

#endif
