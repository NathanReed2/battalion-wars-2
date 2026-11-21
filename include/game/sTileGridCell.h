#ifndef GAME_STILEGRIDCELL_H
#define GAME_STILEGRIDCELL_H

#include "game/gtypes.h"

// One cell of the tile grid (6 bytes): three halfwords of flags, four bits per x position of the cell (pathWorldTestTileFlag2 reads
// +2, pathWorldTestTileFlag4 +4; tileGridClear clears every cell).
extern "C" void* memset(void* dst, int value, unsigned long size);

struct sTileGridCell {
    sTileGridCell() {
        memset(this, 0, sizeof(*this));
    }

  u16 mSurfaceFlags;
  u16 mRouteFlags;
  u16 mOccupancyFlags;
};

#endif
