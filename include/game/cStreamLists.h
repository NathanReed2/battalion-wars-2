// The three fixed pool lists inside the ADPCM stream voices and the grow pool list of the
// name table.
#ifndef GAME_CSTREAMLISTS_H
#define GAME_CSTREAMLISTS_H

#include "game/cStreamPoolList.h"
#include "game/cStreamReadRange.h"
#include "game/cStereoStreamBlock.h"
#include "game/cMonoStreamBlock.h"
#include "game/cMonoStreamBlockList.h"

STREAM_POOL_LIST(cStereoStreamBlockList, cStereoStreamBlock)
STREAM_POOL_LIST(cStreamReadRangeList, cStreamReadRange)

#endif
