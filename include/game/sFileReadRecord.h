// One entry of the table of game files in the order they are read (sFileReadRecords, 128 entries, sReadTableCount in use):
// the table is walked as the files are opened and keeps the largest read seen for the current one.
#ifndef GAME_SFILEREADRECORD_H
#define GAME_SFILEREADRECORD_H

#include "game/gtypes.h"

struct sFileReadRecord {
  char mName[16];  // compared with stricmp
  u32 mSize;
};

#endif
