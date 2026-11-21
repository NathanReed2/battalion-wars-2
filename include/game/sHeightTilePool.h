// Container of 40 cAgeiaHeightTile; cAgeiaEngine creates it.
#ifndef GAME_SHEIGHTTILEPOOL_H
#define GAME_SHEIGHTTILEPOOL_H

#include "game/gtypes.h"

class cAgeiaHeightTile;
class cPhysicsStepper;
struct sPhysObjectPool;

struct sHeightTilePool {
  s32 mBuildCount;
  cAgeiaHeightTile* mItems[40];
  u8 mbDebugDraw;
};

extern "C" sHeightTilePool* physicsCreateItemPool(sHeightTilePool* self, cPhysicsStepper* stepper);
extern "C" void heightGridPoolDraw(sHeightTilePool* self);
extern "C" sPhysObjectPool* physicsCreateObjectPool(sPhysObjectPool* self);

#endif
