// The save-file image (0x544 bytes, "BWii.dat"): a float and three profiles.
#ifndef GAME_CSAVEFILE_H
#define GAME_CSAVEFILE_H

#include "game/gtypes.h"
#include "game/net/cSaveProfile.h"

class cSaveFile {
public:
    void init(bool apply);

  f32 mVersion;
  cSaveProfile mProfiles[3];
};

#endif
