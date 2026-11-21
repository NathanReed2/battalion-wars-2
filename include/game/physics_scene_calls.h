// The physics scene's functions and the engine's allocator and tool object, one declaration
// each; the scene is the singleton gPhysicsScene.
#ifndef GAME_PHYSICS_SCENE_CALLS_H
#define GAME_PHYSICS_SCENE_CALLS_H

#include "game/gtypes.h"

class cAnimatedModel;
class cPhysicsObject;
class cPhysHandle;
class cSurfaceVehiclePhysics;
class cWorld;
struct sActorDesc;
struct sPhysicsScene;                     // cPhysicsEngine.h
struct sBounds;
struct sMatrix;

extern "C" {
void* NxGetUtilLib();                                              // the engine's joint tool object (cEngineTools)
}

#endif
