// NxD6Joint: the D6 joint interface with the four drive setters (the SDK's NxD6Joint).
#ifndef PHYSX_NXD6JOINT_H
#define PHYSX_NXD6JOINT_H

#include "physx/NxJoint.h"

class NxVec3;
class NxQuat;
class NpD6JointDesc;

class NxD6Joint : public NxJoint {
public:
    virtual ~NxD6Joint() {}
    virtual void loadFromDesc(const NpD6JointDesc&) = 0;
    virtual void saveToDesc(NpD6JointDesc&) = 0;
    virtual void setDrivePosition(NxVec3&) = 0;                 // the drive position
    virtual void setDriveOrientation(NxQuat&) = 0;              // the drive orientation
    virtual void setDriveLinearVelocity(NxVec3&) = 0;           // the drive linear velocity
    virtual void setDriveAngularVelocity(const NxVec3&) = 0;    // the drive angular velocity
};

#endif
