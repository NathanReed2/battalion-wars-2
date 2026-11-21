// NxBoxShape: the box shape interface.
#ifndef PHYSX_NXBOXSHAPE_H
#define PHYSX_NXBOXSHAPE_H

#include "physx/NxShapeInterface.h"

class NxVec3;
class NxBox;
class NpBoxShapeDesc;

class NxBoxShape : public NxShapeInterface {
public:
    virtual ~NxBoxShape() {}
    virtual void setDimensions(NxVec3&) = 0;
    virtual NxVec3 getDimensions() const = 0;
    virtual void getWorldOBB(NxBox&) const = 0;  // centre, extents and rotation from the pose and the dimensions
    virtual void saveToDesc(NpBoxShapeDesc&) const = 0;  // the dimensions into the description
};

#endif
