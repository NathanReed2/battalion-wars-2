// The capsule shape interface.
#ifndef PHYSX_NXCAPSULESHAPE_H
#define PHYSX_NXCAPSULESHAPE_H

#include "physx/NxShapeInterface.h"

class NxCapsule;
class NpCapsuleShapeDesc;

class NxCapsuleShape : public NxShapeInterface {
public:
    virtual ~NxCapsuleShape() {}
    virtual void setDimensions(f32, f32) = 0;
    virtual void setRadius(f32) = 0;
    virtual f32 getRadius() = 0;
    virtual void setHeight(f32) = 0;
    virtual f32 getHeight() const = 0;
    virtual void getWorldCapsule(NxCapsule&) const = 0;
    virtual void saveToDesc(NpCapsuleShapeDesc&) const = 0;
};

#endif
