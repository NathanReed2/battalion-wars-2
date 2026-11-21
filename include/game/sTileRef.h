#ifndef GAME_STILEREF_H
#define GAME_STILEREF_H

#include "game/gtypes.h"

// A pointer and two flag bits; pathGridGetTileAtPosition returns one, pathWorldProbeGround stores one
struct sTileRef {
  void* mpTile;
  u16 mSubTile : 2;                    // the top bits of the halfword
};

// bit masks of a tile's flag word by the two flag bits (read by pathWorldTestTileFlag2, pathWorldTestTileFlag4 and the larger tile functions)
extern const u16 kTileFordMasks[4];       // the mask of the tile's second flag word by the two flag bits
extern const u16 kTileNogoZoneMasks[4];
extern const u16 kTileMissionBoundaryMasks[4];
// the first flag word's layer: mask by the two flag bits (cCoastZone's coastZoneProjectPosition tests it), then the shift that brings the two layer bits down
extern const u16 kTileWaterMasks[4]; // 0x100, 0x200, 0x400, 0x800
extern const u16 kTileLayerShifts[4];

#endif
