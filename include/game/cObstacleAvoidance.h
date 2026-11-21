// The obstacle nudge of an air vehicle's physics controller: a vector that builds up while
// other objects are within reach of the unit and fades out afterwards.
#ifndef GAME_COBSTACLEAVOIDANCE_H
#define GAME_COBSTACLEAVOIDANCE_H

#include "game/sVector4.h"
#include "game/gtypes.h"

struct sAirVehicleImpactBase;
struct sVector4;

class cPhysicsObject;

class cObstacleAvoidance {
public:
    cObstacleAvoidance();
    int avoidObstacles(cPhysicsObject* unit);        // nonzero when a hit pushed the unit up or down

  sVector4 mNudge;                      // in the unit's frame; w is 0
} __attribute__((aligned(8)));

bool nearbyCallback(sVector4* hitSphere, void* user);

extern "C" {
sAirVehicleImpactBase* physicsObjectGetBase(cPhysicsObject* unit);  // cObstacleAvoidance: the type data
}

#endif
