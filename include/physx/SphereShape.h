// SphereShape: the core sphere shape (SphereShape.cpp), derived from the shape base.
#ifndef PHYSX_SPHERESHAPE_H
#define PHYSX_SPHERESHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"

class SphereShape : public Shape {
public:
    SphereShape(const NvShapeDesc& desc, Scene* scene, unsigned int id);
    virtual void computeWorldSphere(NxSphere*);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(NxSphere*);
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual void setRadius(f32);
    virtual f32 getRadius();
    virtual ~SphereShape();
    virtual void visualize();
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual void getShape();  // empty
    virtual void getConstShape();  // empty
    virtual void toShape();  // empty

  f32 mRadius; // radius
};

#endif
