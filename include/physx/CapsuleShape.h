// The capsule shape, derived from the shape base: the radius, the half height and the capsule flags.
#ifndef PHYSX_CAPSULESHAPE_H
#define PHYSX_CAPSULESHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"

class CapsuleShape : public Shape {
public:
    virtual void computeWorldSphere(NxSphere*);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(NxSphere*);
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual void setRadius(f32);
    virtual void setHeight(f32);
    virtual f32 getRadius();
    virtual f32 getHeight();
    virtual int getCapsuleFlags();
    virtual void setCapsuleFlags(int);
    virtual void getWorldCapsule(NxCapsule*);
    virtual ~CapsuleShape();
    virtual void visualize();
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual void getShape(); // empty
    virtual void getConstShape(); // empty
    virtual void asShape(); // empty

  f32 mRadius; // radius
  f32 mHalfHeight; // half the height
  int mCapsuleFlags; // capsule flags
};

#endif
