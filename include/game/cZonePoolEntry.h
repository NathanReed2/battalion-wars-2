// A pooled element of the map, coast and damage zone lists: the pool item and the zone it stands for.
// Made when a zone's level loads (placement new on the list); cPoolListRegistry instantiates it.
#ifndef GAME_CZONEPOOLENTRY_H
#define GAME_CZONEPOOLENTRY_H

#include "game/cPoolEntry.h"

class cMapZone;

// the element of the map, coast and damage zone lists
typedef cPoolEntry<cMapZone> cZonePoolEntry;

#endif
