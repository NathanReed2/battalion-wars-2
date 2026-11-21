// The joint descriptions the Np joints load and save (NxJointDesc, NxRevoluteJointDesc, NxD6JointDesc).
#ifndef PHYSX_NPJOINTDESC_H
#define PHYSX_NPJOINTDESC_H

#include "physx/px_types.h"
#include "physx/Joint.h"
#include "physx/NxQuat.h"
#include "physx/NxVec3.h"

class NxActor;

// One end of a limit (NxJointLimitDesc)
struct NxJointLimitDesc {
    NxJointLimitDesc()
        : value(0.0f), restitution(0.0f), hardness(1.0f)
    {
    }
  f32 value;
  f32 restitution;
  f32 hardness;
};

// The limits (NxJointLimitPairDesc)
struct NxJointLimitPairDesc {
  NxJointLimitDesc low;
  NxJointLimitDesc high;
};

// The motor (NxMotorDesc)
struct NxMotorDesc {
    NxMotorDesc()
        : velTarget(3.402823466e+38f), maxForce(0.0f), freeSpin(0)
    {
    }
  f32 velTarget;
  f32 maxForce;
  int freeSpin;
};

// The spring (NxSpringDesc)
struct NxSpringDesc {
    NxSpringDesc()
        : spring(0.0f), damper(0.0f), targetValue(0.0f)
    {
    }
  f32 spring;
  f32 damper;
  f32 targetValue;
};

// The joint description's common part
class NpJointDesc {
public:
  int type;                // the joint type (1 revolute)
  NxActor* actor[2];  // the actors
  NxVec3 localNormal[2];
  NxVec3 localAxis[2];
  NxVec3 localAnchor[2];
  f32 maxForce;
  f32 maxTorque;
  u32 userData;                // the user word (loadFromDesc stores it as the joint's userData)
  u32 name;
  u32 jointFlags;
    virtual ~NpJointDesc();
};

// The revolute joint's description (type 1)
class NpRevoluteJointDesc : public NpJointDesc {
public:
  NxJointLimitPairDesc limit;
  NxMotorDesc motor;
  NxSpringDesc spring;
  f32 projectionDistance;
    f32 projectionAngle;
    int flags;
    int projectionMode;
};

// The D6 joint's description (type 9, NxD6JointDesc).
class NpD6JointDesc : public NpJointDesc {
public:
  int xMotion;
  int yMotion;
  int zMotion;
  int swing1Motion;
  int swing2Motion;
  int twistMotion;
  NxJointLimitSoftDesc linearLimit;
  NxJointLimitSoftDesc swing1Limit;
  NxJointLimitSoftDesc swing2Limit;
  NxJointLimitSoftPairDesc twistLimit;      // the low and the high limit
  NxJointDriveDesc xDrive;
  NxJointDriveDesc yDrive;
  NxJointDriveDesc zDrive;
  NxJointDriveDesc swingDrive;
  NxJointDriveDesc twistDrive;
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
