// The plane shape interface.
#ifndef PHYSX_NXPLANESHAPE_H
#define PHYSX_NXPLANESHAPE_H

#include "physx/NxShapeInterface.h"

class NxVec3;
class NxPlane;
struct NpPlaneShapeDesc;

class NxPlaneShape : public NxShapeInterface {
public:
    virtual ~NxPlaneShape() {}
    virtual void setPlane(const NxVec3&, f32) = 0;         // stores {normal, -d}
    virtual void saveToDesc(NpPlaneShapeDesc&) const = 0;       // d negated
    virtual NxPlane getPlane() const = 0;                   // d negated
};

#endif
