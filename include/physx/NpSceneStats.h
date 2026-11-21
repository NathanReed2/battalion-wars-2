// A value member of the scene: the constructor zeroes the counters and stores the owner, the destructor deletes
// under the flag.
#ifndef PHYSX_NPSCENESTATS_H
#define PHYSX_NPSCENESTATS_H

#include "physx/px_types.h"

class NpScene;   // scene implementation

class NpSceneStats {
public:
    NpSceneStats(NpScene*);
    ~NpSceneStats();

  u32 mNumActors;
  u32 mMaxActors;
  u32 mNumBodies;
  u32 mMaxBodies;
  u32 mNumJoints;
  u32 mMaxJoints;
  NpScene* mScene;    // the owner
};

#endif
