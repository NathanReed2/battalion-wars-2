// The path world's tile grid: 1024 rows of 256 cells, each cell covers four x positions of a row
// (pathGridGetTileAtPosition gives the cell and the position inside it).
#ifndef GAME_CTILEGRID_H
#define GAME_CTILEGRID_H

#include "game/gtypes.h"
#include "game/sTileGridCell.h"

struct cTileGrid;
extern cTileGrid* gTileGrid;      // set by the constructor
extern "C" void tileGridCreateSearchTables(cTileGrid* grid);
extern "C" void tileGridClear(cTileGrid* grid);

struct cTileGrid {
    cTileGrid() {
        mPathReblocking = true;
        gTileGrid = this;
        tileGridCreateSearchTables(this);
        tileGridClear(this);
    }
    virtual ~cTileGrid();

  sTileGridCell mCells[0x400][0x100];       // by row (z), then cell (x / 4)
  u8 mbFilled;                               // tileGridClear clears it, tileGridFill sets it once the cells are filled
  bool mPathReblocking;                        // SetPathReblocking
  u8 pad_180006[6];
};

class cWorldObject;
extern "C" void tileGridVisitObject(cTileGrid* grid, cWorldObject* object, int one);

#endif
