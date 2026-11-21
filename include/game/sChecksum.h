// A running checksum.
#ifndef GAME_SCHECKSUM_H
#define GAME_SCHECKSUM_H

#include "game/gtypes.h"

struct sChecksum {
  u32 mValue;
};

extern "C" sChecksum* __dt__9sChecksumFv(sChecksum* self, int deleteFlag);    // the destructor with the delete flag

#endif
