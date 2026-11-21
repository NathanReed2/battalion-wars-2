// CompoundShape: a shape made of several child shapes; the children point back to it.
#ifndef PHYSX_COMPOUNDSHAPE_H
#define PHYSX_COMPOUNDSHAPE_H

#include "physx/px_types.h"
#include "physx/Shape.h"
#include "physx/NxArray.h"

class CompoundShape : public Shape {
public:
    virtual int* getNxShapes(); // the children's interfaces
    virtual void computeWorldSphere(NxSphere*);
    virtual void setActorPublicFlags(int);
    virtual void setActorGroup(u16);
    virtual bool raycast(NxRay*, f32, u32, void*, int);
    virtual bool checkOverlapSphere(NxSphere*);
    virtual bool checkOverlapOBB(NxBox*);
    virtual bool checkOverlapAABB(NxBounds3*);
    virtual bool checkOverlapCapsule(NxCapsule*);
    virtual Shape** getNvShapesConst();
    virtual Shape** getNvShapes();
    virtual int getNbShapes();
    virtual void moveToCompound(Shape*);
    virtual ~CompoundShape();
    virtual void visualize();
    virtual void poseChangeNotify(int);
    virtual void setAbsPose(NxMat34*, int);
    virtual void computeLocalBounds(NxBounds3*);
    virtual void computeWorldBounds(NxBounds3*);
    virtual void computeLocalSphere(NxSphere*);
    virtual void unusedHookA(); // empty
    virtual void unusedHookB(); // empty
    virtual void unusedHookC(); // empty

  NxArray<Shape*> mChildren; // the children
  NxArray<int> mNxShapes;             // the children's interfaces, in step with mChildren
};

#endif
