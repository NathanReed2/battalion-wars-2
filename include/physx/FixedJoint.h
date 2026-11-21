// FixedJoint: the fixed joint core, derived from Joint.
#ifndef PHYSX_FIXEDJOINT_H
#define PHYSX_FIXEDJOINT_H

#include "physx/Joint.h"

class FixedJoint : public Joint {
public:
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void comShiftUpdate();
    virtual void release();
    virtual void loadFromFixedDesc(void*);

  f32 mRelativePositionX;
  f32 mRelativePositionY;
  f32 mRelativePositionZ;
  f32 mRelativeRotationX;
  f32 mRelativeRotationY;
  f32 mRelativeRotationZ;
  f32 mRelativeRotationW;
};

#endif
