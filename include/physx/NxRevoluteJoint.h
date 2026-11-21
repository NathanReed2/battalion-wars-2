// The revolute joint interface: limits, motor, spring and angle.
#ifndef PHYSX_NXREVOLUTEJOINT_H
#define PHYSX_NXREVOLUTEJOINT_H

#include "physx/NxJoint.h"

class NpRevoluteJointDesc;
struct NxJointLimitPairDesc;
struct NxMotorDesc;
struct NxSpringDesc;

class NxRevoluteJoint : public NxJoint {
public:
    virtual ~NxRevoluteJoint() {}
    virtual void loadFromDesc(const NpRevoluteJointDesc&) = 0;
    virtual void saveToDesc(NpRevoluteJointDesc&) = 0;
    virtual void setLimits(const NxJointLimitPairDesc&) = 0;
    virtual bool getLimits(NxJointLimitPairDesc&) = 0;
    virtual void setMotor(const NxMotorDesc&) = 0;
    virtual bool getMotor(NxMotorDesc&) = 0;
    virtual void setSpring(NxSpringDesc&) = 0;
    virtual bool getSpring(NxSpringDesc&) = 0;
    virtual f32 getAngle() = 0;
    virtual f32 getVelocity() = 0;                          // from the two actors' angular velocities
    virtual void setFlags(int) = 0;
    virtual int getFlags() = 0;
    virtual void setProjectionMode(int) = 0;
    virtual int getProjectionMode() = 0;
};

#endif
