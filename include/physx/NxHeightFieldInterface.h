// The height-field interface (NxHeightField): the getters forward to the core height field; the destructor is
// declared last.
#ifndef PHYSX_NXHEIGHTFIELDINTERFACE_H
#define PHYSX_NXHEIGHTFIELDINTERFACE_H

#include "physx/px_types.h"

class NxHeightFieldDesc;   // height-field descriptor

class NxHeightFieldInterface {
public:
    virtual bool saveToDesc(NxHeightFieldDesc*) = 0;   // false or the core's result
    virtual bool loadFromDesc(NxHeightFieldDesc*) = 0;
    virtual u32 saveCells(void*, u32) = 0;
    virtual u32 getNbRows() = 0;
    virtual u32 getNbColumns() = 0;
    virtual u32 getFormat() = 0;
    virtual u32 getSampleStride() = 0;
    virtual f32 getVerticalExtent() = 0;
    virtual f32 getConvexEdgeThreshold() = 0;
    virtual u32 getFlags() = 0;
    virtual f32 getHeight(f32, f32) = 0;
    virtual void* getCells() = 0;
    virtual ~NxHeightFieldInterface() {}
};

#endif
