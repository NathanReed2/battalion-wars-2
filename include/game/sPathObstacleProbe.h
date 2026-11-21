// The sphere record sphereRecordInit builds (cMovementController) and the world query's callback sphereQueryCountPathObstacles fills.
#ifndef GAME_SPATHOBSTACLEPROBE_H
#define GAME_SPATHOBSTACLEPROBE_H

#include "game/sVector4.h"

// a sphere (position, radius in w) around an object
struct sPathObstacleProbe {
  void* mpObject;                  // the object the query is for
  int mObstacleCount;
  sVector4 mPosition;              // the w word is overwritten by the value
};

extern "C" {
void sphereRecordSnapToGround(sPathObstacleProbe* record);
sPathObstacleProbe* sphereRecordInit(sPathObstacleProbe* record, void* object, const sVector4* position, f32 value);
}

#endif
