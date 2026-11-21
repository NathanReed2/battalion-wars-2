// PlaneShape: the plane shape, derived from the shape base: a normal and a distance.
#ifndef PHYSX_PLANESHAPE_H
#define PHYSX_PLANESHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"

class PlaneShape : public Shape {
public:
    virtual void computeWorldSphere(NxSphere*);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(NxSphere*);
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual NxPlane getPlaneEquation();
    virtual void setPlaneEquation(NxPlane*);
    virtual ~PlaneShape();
    virtual void visualize();
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual void getShape(); // empty
    virtual void getConstShape(); // empty
    virtual void asShape(); // empty

  NxPlane mPlane;
  NxVec3 mTangent0; // tangents of the plane normal, set by the constructor and when the plane changes
  NxVec3 mTangent1;
  int mAxis;
};

#endif
