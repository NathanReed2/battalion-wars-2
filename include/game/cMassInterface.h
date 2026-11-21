// The mass interface of cDestroyableObject and cUnit. Overrides return the object's
// mass: cCharacter reads its type data's mass, cSurfaceVehicle returns mMass (bounceOff uses it
// as the mass), cBuildingImp returns 0.0f: a building does not move.
#ifndef GAME_CMASSINTERFACE_H
#define GAME_CMASSINTERFACE_H

#include "game/gtypes.h"

class cMassInterface {
public:
    virtual f32 getMass() = 0;              // cDestroyableObject's returns the shape's mass, 1.0 without a shape
};

#endif
