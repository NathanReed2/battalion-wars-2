// NpHeightField: the height-field implementation (interface NxHeightFieldInterface). Size 0xC.
#ifndef PHYSX_NPHEIGHTFIELD_H
#define PHYSX_NPHEIGHTFIELD_H

#include "physx/NxHeightFieldInterface.h"

class HeightField;   // core height field

class NpHeightField : public NxHeightFieldInterface {
public:
    NpHeightField(HeightField*);
    static void* operator new(unsigned long, int);   // defined inline in NpPhysicsSDK.cpp
    static void operator delete(void*);   // frees through gPxAllocator; defined inline in the source
    virtual bool saveToDesc(NxHeightFieldDesc*);
    virtual bool loadFromDesc(NxHeightFieldDesc*);
    virtual u32 saveCells(void*, u32);
    virtual u32 getNbRows();
    virtual u32 getNbColumns();
    virtual u32 getFormat();
    virtual u32 getSampleStride();
    virtual f32 getVerticalExtent();
    virtual f32 getConvexEdgeThreshold();
    virtual u32 getFlags();
    virtual f32 getHeight(f32, f32);
    virtual void* getCells();
    virtual ~NpHeightField();

  u32 mInstanceCount;    // zeroed
  HeightField* mCoreHeightField;    // the core height field
};

#endif
