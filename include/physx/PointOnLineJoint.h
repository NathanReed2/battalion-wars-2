// PointOnLineJoint: the point-on-line joint core, derived from Joint. Members without a known name are named
// slotN after their place in Joint's table.
#ifndef PHYSX_POINTONLINEJOINT_H
#define PHYSX_POINTONLINEJOINT_H

#include "physx/Joint.h"

class PointOnLineJoint : public Joint {
public:
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void loadFromPointOnLineDesc(void*);
    virtual void release();
    virtual int asNxJoint();
    virtual void getJoint();  // empty

};

#endif
