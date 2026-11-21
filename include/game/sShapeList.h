// The actor descriptor's shape list: PhysX's NxArray (NxActorDesc::shapes) on the game's allocator.
#ifndef GAME_SSHAPELIST_H
#define GAME_SSHAPELIST_H

#include "physx/NxArray.h"

class NxShapeDesc;

typedef NxArray<NxShapeDesc*, PxArrayKujuAllocator> sShapeList;

#endif
