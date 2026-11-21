// What the mission frame driver calls in other files, and the driver's own functions (the first argument is the
// driver).
#ifndef GAME_GAMELOOP_CALLS_H
#define GAME_GAMELOOP_CALLS_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/sSlotChain.h"
#include "game/physics_scene_calls.h"       // physicsSceneStep, physicsSceneCreate, physicsSceneDestroy, physicsSceneSetAngleCosines
#include "game/cStreamPlayer.h"

class cGameLoop;
class cPlayerControllers;
class cPlayerControllerView;
class cPlayerInput;
class cOrderLinkManager;
struct sPhysicsScene;
class cWorld;
class cCamera;
class cHUD;
class cPathWorld;
class cStreamPlayer;

extern "C" {
#if BUILD_VERSION >= BW2_EU
void driverSetNextMode(cGameLoop*, int, int = 0);  // EU: the third is the sound pause request (cControllerWatcher)
#else
void driverSetNextMode(cGameLoop*, int);
#endif
void controllerReadAxes(cPlayerControllerView*);
}

#endif
