// The values of e32CollideType's flags that the collision and line of sight queries combine.
#ifndef GAME_SCOLLIDEGROUPS_H
#define GAME_SCOLLIDEGROUPS_H

#include "game/gtypes.h"

static const u32 COL_VEHICLE = 0x40;
static const u32 COL_AIRCRAFT = 0x80;
static const u32 COL_INFANTRY = 0x100;
static const u32 COL_ACTIVEBUILDING = 0x200;
static const u32 COL_BACKGROUND = 0x200000;
static const u32 COL_BLOCKSPATHFINDING = 0x400000;
static const u32 COL_TANKCRUSHABLE = 0x1000000;
static const u32 COL_SOLID = 0x80000000;

#endif
