// CollisionMap: the contact functions and the overlap tests by shape type pair, built once by PhysicsSDK.cpp's
// static initialisation.
#ifndef PHYSX_COLLISIONMAP_H
#define PHYSX_COLLISIONMAP_H

#include "physx/px_types.h"
#include "physx/Shape.h"

class CollisionMap {
public:
    CollisionMap();          // PhysicsSDK.cpp's __sinit builds its one object
    virtual ~CollisionMap();

  void* mContactFunctions[10][10];   // the contact functions by the two shape types
  void* mOverlapTests[10][10]; // the overlap tests by the two shape types

    // The entry for two shapes, the lower type first
    void* contactFor(NxShapeType lo, NxShapeType hi) const { return mContactFunctions[lo][hi]; }
    void* overlapFor(NxShapeType lo, NxShapeType hi) const { return mOverlapTests[lo][hi]; }
    void* contactFor(const Shape* lo, const Shape* hi) const { return contactFor(lo->getType(), hi->getType()); }
    void* overlapFor(const Shape* lo, const Shape* hi) const { return overlapFor(lo->getType(), hi->getType()); }
};

#endif
