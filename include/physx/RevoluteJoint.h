// RevoluteJoint: joint core derived from Joint; size 0x1C8.
#ifndef PHYSX_REVOLUTEJOINT_H
#define PHYSX_REVOLUTEJOINT_H

#include "physx/Joint.h"
#include "physx/NpJointDesc.h"

class RevoluteJoint : public Joint {
public:
    virtual void setLimits(const NxJointLimitPairDesc&);
    virtual bool getLimits(NxJointLimitPairDesc&);
    virtual void setMotor(const NxMotorDesc&);
    virtual bool getMotor(NxMotorDesc&);
    virtual void setSpring(NxSpringDesc&);
    virtual bool getSpring(NxSpringDesc&);
    virtual void setProjection(f32, f32);
    virtual void getProjection(f32&, f32&);
    virtual f32 getAngle();
    virtual void setFlags(int);
    virtual int getFlags();
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void processLimitsToAxisConstraints(void*, f32);
    virtual void projectPose(void*);
    virtual void release();
    virtual void loadFromRevoluteDesc(void*, void*);
    virtual void solve();
    virtual void zeroBias();

  NxJointLimitPairDesc mLimit;   // the limits; the constructor sets (0, 0, 1, 0, 0, 1)
  NxMotorDesc mMotor;   // the motor
  NxSpringDesc mSpring;   // the spring
  f32 mProjectionDistance;
  f32 mProjectionCos;
  f32 mProjectionSin;
  u32 mRevoluteFlags;
  f32 mBiasX;
  f32 mBiasY;
  f32 mBiasZ;
  f32 mEffMass00;
  f32 mEffMass01;
  f32 mEffMass02;
  f32 mEffMass10;
  f32 mEffMass11;
  f32 mEffMass12;
  f32 mEffMass20;
  f32 mEffMass21;
  f32 mEffMass22;
  f32 mArm0X;
  f32 mArm0Y;
  f32 mArm0Z;
  f32 mArm1X;
  f32 mArm1Y;
  f32 mArm1Z;
  f32 mImpulseSumX;
  f32 mImpulseSumY;
  f32 mImpulseSumZ;
  f32 mMaxForceSq;
};

#endif
