// DistanceJoint: the distance joint core, derived from Joint.
#ifndef PHYSX_DISTANCEJOINT_H
#define PHYSX_DISTANCEJOINT_H

#include "physx/Joint.h"

class DistanceJoint : public Joint {
public:
    virtual void setMaxDistance(f32);
    virtual void setMinDistance(f32);
    virtual void setDistanceFlags(int);
    virtual f32 getMaxDistance();
    virtual f32 getMinDistance();
    virtual int getDistanceFlags();
    virtual void setSpring(NxSpringDesc&);
    virtual bool getSpring(NxSpringDesc&);
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void release();
    virtual void loadFromDistanceDesc(void*, void*);

  f32 mMaxDistance;
  f32 mMinDistance;
  f32 mSpring;
  f32 mSpringDamper;
  f32 mSpringTarget;
  u32 mDistanceFlags;
};

#endif
