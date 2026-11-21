// PrismaticJoint: the prismatic joint core, derived from Joint.
#ifndef PHYSX_PRISMATICJOINT_H
#define PHYSX_PRISMATICJOINT_H

#include "physx/Joint.h"

class PrismaticJoint : public Joint {
public:
    virtual void visualize();
    virtual void processToAxisConstraints(void*, f32);
    virtual void release();
    virtual void asJoint();  // empty
    virtual void getJoint();  // empty
    virtual void loadFromPrismaticDesc(void*);

  u8 pad_130[16];
};

#endif
