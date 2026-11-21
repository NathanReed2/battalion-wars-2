#ifndef PHYSX_PXAABBTREEOFAABBSBUILDER_H
#define PHYSX_PXAABBTREEOFAABBSBUILDER_H

#include "physx/px_types.h"

// Size 0x48; no constructor.
class PxAABBTreeOfAABBsBuilder {
public:
    virtual ~PxAABBTreeOfAABBsBuilder();
    virtual bool computeGlobalBox(void*, int, void*);  // param 3: six floats written
    virtual f32 getSplittingValue(int, int);
    virtual f32 getSplittingValueOfBox(int, int, f32*, int);
    virtual bool validateSubdivision(int, int);

  u32 mLimit;
  u8 pad_08[60];
  u32 mNbPrimitives;
};

#endif
