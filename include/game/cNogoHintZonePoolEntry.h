// A pooled element of the grow pool list (nogo hint zones): the pool item and the nogo hint zone it stands for.
// Made when a zone's level loads (placement new on the list); cPoolListRegistry instantiates it.
#ifndef GAME_CNOGOHINTZONEPOOLENTRY_H
#define GAME_CNOGOHINTZONEPOOLENTRY_H

#include "game/cPoolEntry.h"

class cNogoHintZone;

// the element of the nogo hint zone list
typedef cPoolEntry<cNogoHintZone> cNogoHintZonePoolEntry;

#endif
