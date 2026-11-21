// The inline destructors of the path world's two singletons. Included by the files that destroy
// a cPathWorld and at the end of cPathWorld.cpp.
#ifndef GAME_CPATHWORLDINL_H
#define GAME_CPATHWORLDINL_H

#include "game/net/cPathWorld.h"

inline cTileGrid::~cTileGrid() {
    gTileGrid = 0;
}

inline cPathGraph::~cPathGraph() {
    gPathGraph = 0;
}

#endif
