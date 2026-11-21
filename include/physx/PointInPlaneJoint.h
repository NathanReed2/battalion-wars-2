// PointInPlaneJoint: joint core derived from Joint; size 0x130.
#ifndef PHYSX_POINTINPLANEJOINT_H
#define PHYSX_POINTINPLANEJOINT_H

#include "physx/Joint.h"

class PointInPlaneJoint : public Joint {
public:
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void projectPose(void*);
    virtual void release();
    virtual void unusedHookA();  // empty
    virtual void unusedHookB();  // empty

};

#endif
