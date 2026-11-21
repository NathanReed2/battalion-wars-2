// NxHeightFieldShape: the height-field shape interface (core: HeightFieldShape.cpp).
#ifndef PHYSX_NXHEIGHTFIELDSHAPE_H
#define PHYSX_NXHEIGHTFIELDSHAPE_H

#include "physx/NxShapeInterface.h"

class NxVec3;
class NxBounds3;
class NpHeightField;
class NpHeightFieldShapeDesc;
struct NxHeightFieldTriangle;

class NxHeightFieldShape : public NxShapeInterface {
public:
    virtual ~NxHeightFieldShape() {}
    virtual void saveToDesc(NpHeightFieldShapeDesc&) const = 0;  // the height field, the scales, the material words and the mesh flags into the description
    virtual NpHeightField* getHeightField() const = 0;
    virtual f32 getHeightScale() const = 0;
    virtual f32 getRowScale() const = 0;
    virtual f32 getColumnScale() const = 0;
    virtual void setHeightScale(f32) = 0;
    virtual void setRowScale(f32) = 0;
    virtual void setColumnScale(f32) = 0;
    virtual int getTriangle(NxVec3*, NxVec3*, u32*, u32, int) = 0;
    virtual int overlapAABBTriangles(NxBounds3, u32, u32&, const u32*&) const = 0;  // the bounds by value, forwarded
    virtual int isShapePointOnHeightField(f32, f32) = 0;
    virtual f32 getHeightAtShapePoint(f32, f32) = 0;
    virtual int getMaterialAtShapePoint(f32, f32) = 0;
    virtual NxVec3 getNormalAtShapePoint(f32, f32) const = 0;  // normalised
    virtual NxVec3 getSmoothNormalAtShapePoint(f32, f32) const = 0;  // normalised
};

#endif
