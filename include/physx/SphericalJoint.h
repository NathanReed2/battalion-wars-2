// SphericalJoint: the spherical (ball and socket) joint core, derived from Joint.
#ifndef PHYSX_SPHERICALJOINT_H
#define PHYSX_SPHERICALJOINT_H

#include "physx/Joint.h"

struct SphericalJointDesc; // the spherical part of the description (Joint.cpp)

class SphericalJoint : public Joint {
public:
    SphericalJoint(const NvJointDesc& desc, const SphericalJointDesc& kind);
    virtual void setSphereTwistLimit(void*);
    virtual NvJointLimitPairDesc getSphereTwistLimit();
    virtual void setSwingLimit(NvJointLimitDesc&);
    virtual NvJointLimitDesc getSwingLimit();
    virtual void setFlags(int);
    virtual int getFlags();
    virtual void setTwistSpring(NvSpringDesc&);
    virtual void setSwingSpring(NvSpringDesc&);
    virtual void setJointSpring(NvSpringDesc&);
    virtual NvSpringDesc getTwistSpring();
    virtual NvSpringDesc getSwingSpring();
    virtual NvSpringDesc getJointSpring();
    virtual void setSwingAxis(NxVec3&);
    virtual NxVec3 getSwingAxis();
    virtual void setProjectionDistance(f32);
    virtual f32 getProjectionDistance();
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void processLimitsToAxisConstraints(void*, f32);
    virtual void projectPose(void*);
    virtual void release();
    virtual void loadFromSphericalDesc(void*, void*);
    virtual void solve();
    virtual void zeroBias();

  f32 mTwistLowValue;
  f32 mTwistLowRestitution;
  f32 mTwistLowHardness;
  f32 mTwistHighValue;
  f32 mTwistHighRestitution;
  f32 mTwistHighHardness;
  f32 mSwingLimitValue;
  f32 mSwingLimitRestitution;
  f32 mSwingLimitHardness;
  f32 mTwistSpring;
  f32 mTwistSpringDamper;
  f32 mTwistSpringTarget;
  f32 mSwingSpring;
  f32 mSwingSpringDamper;
  f32 mSwingSpringTarget;
  f32 mJointSpring;
  f32 mJointSpringDamper;
  f32 mJointSpringTarget;
  f32 mSwingAxisX;
  f32 mSwingAxisY;
  f32 mSwingAxisZ;
  f32 mSwingAxisLocalX;
  f32 mSwingAxisLocalY;
  f32 mSwingAxisLocalZ;
  f32 mSwingLimitCos;
  u32 mSphericalFlags;
  f32 mProjectionDistance;
  f32 mArm0X;
  f32 mArm0Y;
  f32 mArm0Z;
  f32 mArm1X;
    f32 mArm1Y;
  f32 mArm1Z;
  f32 mBiasX;
  f32 mBiasY;
    f32 mBiasZ;
  f32 mSpringScaleX;
  f32 mSpringScaleY;
  f32 mSpringScaleZ;
    f32 mEffMass00;
  f32 mEffMass01;
  f32 mEffMass02;
  f32 mEffMass10;
    f32 mEffMass11;
  f32 mEffMass12;
  f32 mEffMass20;
  f32 mEffMass21;
    f32 mEffMass22;
  f32 mImpulseSumX;
  f32 mImpulseSumY;
  f32 mImpulseSumZ;
    f32 mMaxForceSq;
};

#endif
