// The element of the waypoint list that stands for a waypoint. Made by cWaypoint::onLevelLoaded;
// cPoolListRegistry instantiates it.
#ifndef GAME_CWAYPOINTPOOLENTRY_H
#define GAME_CWAYPOINTPOOLENTRY_H

#include "game/cPoolEntry.h"

class cWaypoint;

typedef cPoolEntry<cWaypoint> cWaypointPoolEntry;

#endif
