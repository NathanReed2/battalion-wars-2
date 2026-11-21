// Math helpers held out of line in cSceneryCluster:
// the general matrix inverse (matrixInverse), the segment against sphere test (sphereIntersectSegment) and the segment constructor.
// collisionShapeFromSphere is in physics_calls.h, which includes this header.
#ifndef GAME_SPHERE_CALLS_H
#define GAME_SPHERE_CALLS_H

#include "game/sVector4.h"
#include "game/sSegment.h"
#include "game/sSphere.h"
#include "game/cMatrix4x4.h"           // the matrix constructor

struct sMatrix;

extern "C" {
void matrixInverse(sMatrix*, const sMatrix*);
bool sphereIntersectSegment(const sSphere*, const sSegment*, f32*, sVector4*);
void sSegmentConstruct(sSegment*);                                             // segment constructor (empty)
}

#endif
