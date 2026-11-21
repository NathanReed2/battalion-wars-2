// PxPrunable and its base.
#ifndef PHYSX_PXPRUNABLE_H
#define PHYSX_PXPRUNABLE_H

#include "physx/px_types.h"
#include "physx/PxOctreeObject.h"

struct PxAllocateable {
  u32 mAllocTag;  // 0 before the table pointer store
};

// PxPrunable: derived from PxAllocateable.
class PxPrunable : public PxAllocateable {
public:
    virtual ~PxPrunable();
    virtual int computeWorldBox(int);
    virtual int getUserData(int);
    virtual int getType(int);
    virtual int overlaps(int, int);
    virtual bool isStatic();

  u32 mpObject;
  PxOctreeObject mOctreeLink;
  u32 mHandle;
  u32 mpPruner;
  u16 mPRNFlags;
  u8 mPRNType;
  u8 mPRNOwner;
};

#endif
