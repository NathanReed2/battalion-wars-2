// PulleyJoint: the pulley joint core, derived from Joint.
#ifndef PHYSX_PULLEYJOINT_H
#define PHYSX_PULLEYJOINT_H

#include "physx/Joint.h"

class PulleyJoint : public Joint {
public:
    virtual void setPulley(int, NxVec3&);
    virtual void setTargetDistance(f32);
    virtual void setStiffness(f32);
    virtual void setRatio(f32);
    virtual NxVec3 getPulley(int);
    virtual f32 getTargetDistance();
    virtual f32 getStiffness();
    virtual f32 getRatio();
    virtual void setMotor(const NxMotorDesc&);
    virtual bool getMotor(NxMotorDesc&);
    virtual void setFlags(int);
    virtual int getFlags();
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void release();
    virtual void toJoint();
    virtual void getJoint();
    virtual void isPulleyJoint();
    virtual void loadFromPulleyDesc(void*, void*);
    virtual void solve();
    virtual void zeroBias();

  NxVec3 mPulley[2]; // the pulleys
  f32 mDistance;
  f32 mStiffness;
  f32 mRatio;
  u32 mPulleyFlags;
  f32 mMotorVelTarget;
  f32 mMotorMaxForce;
  u32 mMotorFreeSpin;
  u32 mSolverBody0;
  u32 mSolverBody1;
  f32 mDir0X;
  f32 mDir0Y;
  f32 mDir0Z;
  f32 mDir1X;
  f32 mDir1Y;
  f32 mDir1Z;
  f32 mAngular0X;
  f32 mAngular0Y;
  f32 mAngular0Z;
  f32 mAngular1X;
  f32 mAngular1Y;
  f32 mAngular1Z;
  f32 mBias;
  f32 mEffectiveMass;
  f32 mSoftEffectiveMass;
  f32 mAppliedImpulseSum;
    f32 mImpulseSum;
};

#endif
