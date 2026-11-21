// CylindricalJoint: joint core derived from Joint; size 0x130.
#ifndef PHYSX_CYLINDRICALJOINT_H
#define PHYSX_CYLINDRICALJOINT_H

#include "physx/Joint.h"

class CylindricalJoint : public Joint {
public:
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void loadFromCylindricalDesc(void*);
    virtual void release();
    virtual void asJoint();  // empty
    virtual void getJoint();  // empty
    virtual void isCylindricalJoint();  // empty

};

#endif
