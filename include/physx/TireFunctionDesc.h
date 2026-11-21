// The tire function description: five floats and a vptr (the vptr follows a non-polymorphic base, so the
// base holds the floats). No constructor or destructor: the shape base's tire function getters build
// one inline in their result and call setToDefault. setToDefault fills the defaults (1.0, 0.02, 2.0,
// 0.01, 1000000.0); isValid checks them.
#ifndef PHYSX_TIREFUNCTIONDESC_H
#define PHYSX_TIREFUNCTIONDESC_H

#include "physx/px_types.h"

class TireFunctionDescData {
public:
  f32 extremumSlip; // default 1.0; valid when > 0 and < asymptoteSlip
  f32 extremumValue; // default 0.02; valid when > 0
  f32 asymptoteSlip; // default 2.0
  f32 asymptoteValue; // default 0.01; valid when > 0
  f32 stiffnessFactor; // default 1000000.0; valid when >= 0
};

class TireFunctionDesc : public TireFunctionDescData {
public:
    virtual void setToDefault(); // setToDefault: stores the five defaults
    virtual bool isValid(); // isValid
};

#endif
