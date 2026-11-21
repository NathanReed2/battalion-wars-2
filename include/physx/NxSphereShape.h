// NxSphereShape: the sphere shape interface.
#ifndef PHYSX_NXSPHERESHAPE_H
#define PHYSX_NXSPHERESHAPE_H

#include "physx/NxShapeInterface.h"

class NxSphere;
class NpSphereShapeDesc;

class NxSphereShape : public NxShapeInterface {
public:
    virtual ~NxSphereShape() {}
    virtual void setRadius(f32) = 0;
    virtual f32 getRadius() = 0;
    virtual void getWorldSphere(NxSphere&) const = 0;
    virtual void saveToDesc(NpSphereShapeDesc&) const = 0;    // the radius into the description
};

#endif
