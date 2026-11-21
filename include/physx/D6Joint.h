// D6Joint: the six-degree-of-freedom joint core, derived from Joint. Members without a known name are named
// slotN after their place in Joint's table.
#ifndef PHYSX_D6JOINT_H
#define PHYSX_D6JOINT_H

#include "physx/Joint.h"

struct sD6JointCoreDesc;

class D6Joint : public Joint {
public:
    D6Joint(const NvJointDesc& desc, const sD6JointCoreDesc& d6);
    virtual void setFlags(int);
    virtual int getFlags();
    virtual int getLinMotion(int);
    virtual int getAngMotion(int);
    virtual NxJointLimitSoftDesc getLinearLimit();
    virtual NxJointLimitSoftDesc getSwing1Limit();
    virtual NxJointLimitSoftDesc getSwing2Limit();
    virtual NxJointLimitSoftPairDesc getTwistLimit();
    virtual NxJointDriveDesc getLinDrive(int);
    virtual NxJointDriveDesc getSwingDrive();
    virtual NxJointDriveDesc getTwistDrive();
    virtual NxJointDriveDesc getSlerpDrive();
    virtual void getDrivePQ(NxVec3&, NxQuat&);
    virtual void getDriveVel(NxVec3&, NxVec3&);
    virtual void getProjectionParams(f32&, f32&);
    virtual void setDrivePosition(NxVec3&);
    virtual void setDriveOrientation(NxQuat&);
    virtual void setDriveLinearVelocity(NxVec3&);
    virtual void setDriveAngularVelocity(NxVec3&);
    virtual f32 getGearRatio();
    virtual void visualize();
    virtual void setLinMotion(int, void*);
    virtual void setAngMotion(int, void*);
    virtual void setLinearLimit(void*);
    virtual void setSwing1Limit(void*);
    virtual void setSwing2Limit(void*);
    virtual void setTwistLimit(void*);
    virtual void setLinDrive(int, NxJointDriveDesc&);
    virtual void setSwingDrive(NxJointDriveDesc&);
    virtual void setTwistDrive(NxJointDriveDesc&);
    virtual void setSlerpDrive(NxJointDriveDesc&);
    virtual void setDrivePQ(NxVec3&, NxQuat&);
    virtual void setDriveVel(NxVec3&, NxVec3&);
    virtual void setProjectionParams(f32, f32);
    virtual void setGearRatio(f32);
    virtual void processToAxisConstraints(void*, f32);
    virtual void projectPose(void*);
    virtual void comShiftUpdate();
    virtual void release();
    virtual void loadFromD6Desc(void*, void*);
    virtual void asJoint();  // empty
    virtual void getJoint();  // empty
    virtual void isD6Joint();  // empty
    virtual void solve();
    virtual void zeroBias();

  int mXMotion;
  int mYMotion;
  int mZMotion;
  int mTwistMotion;
  int mSwing1Motion;
  int mSwing2Motion;
  NxJointLimitSoftDesc mLinearLimit;
  NxJointLimitSoftDesc mSwing1Limit;
  NxJointLimitSoftDesc mSwing2Limit;
  NxJointLimitSoftPairDesc mTwistLimit;
  NxJointDriveDesc mLinearDrive[3];   // getLinDrive returns entry i, setLinDrive writes it; the solver walks the three
  NxJointDriveDesc mSwingDrive;
  NxJointDriveDesc mTwistDrive;
  NxJointDriveDesc mSlerpDrive;
  NxVec3 mDrivePosition;
  NxQuat mDriveOrientation;   // the solver uses the shorter way round (negated when w < 0)
  NxVec3 mDriveLinearVelocity;
  NxVec3 mDriveAngularVelocity;
  f32 mProjectionDistance;
  f32 mProjectionAngle;
  f32 mGearRatio;
  f32 mSwing1TanQuarter;
  f32 mSwing2TanQuarter;
  f32 mSwing1TanHalf;
  f32 mSwing2TanHalf;
  f32 mTwistLowTanQuarter;
  f32 mTwistHighTanQuarter;
  f32 mProjectionAngleTanQuarter;
  u32 mD6Flags;
  u8 mHasLimitedAngular;
  u8 mHasLimitedLinear;
  u8 mAllLocked;
  u8 pad_25B[1];
  NxVec3 mLockedOffset;   // body 1's position in body 0's frame when every axis is locked
  NxVec3 mGearAxis0;   // the projection: frame 0's axis 2 in world space
  NxVec3 mGearAxis1;   // frame 1's
};

#endif
