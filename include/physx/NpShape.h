// NpShape: the secondary base of the five shape implementations: the core shape, the actor, and the
// density and mass from the description. Every shape implements addTensorContribution; their names must not
// collide with the shape interface's.
#ifndef PHYSX_NPSHAPE_H
#define PHYSX_NPSHAPE_H

#include "physx/ReadWriteMutex.h"

class Shape;   // core shape (Shape.h)
class NxActor;   // actor interface (NxActor.h)

class NpShape : public ReadWriteMutex {
public:
    NpShape();
    virtual ~NpShape();
    virtual bool addTensorContribution(void*) const = 0;  // the box's override
    virtual void onShapeChanged();  // empty; the shapes keep it

    void setActor(NxActor* actor);  // stores mActor

  Shape* mCoreShape;    // the core shape
  NxActor* mActor;    // zeroed before the vptr store
  f32 mDensity;    // to / from the description
  f32 mMass;    // to / from the description
};

#endif
