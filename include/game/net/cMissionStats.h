// A 16-byte record: four bytes, a time, a count and a mask of up to 32 set bits.
#ifndef GAME_CMISSIONSTATS_H
#define GAME_CMISSIONSTATS_H

#include "game/gtypes.h"

class cMissionStats {
public:
    cMissionStats();
    bool isSet(int bit) const;
    void set(int bit);

  u8 mByte0;
  u8 mByte1;
  u8 mByte2;
  u8 mByte3;
  f32 mTime;
  u8 mCount;           // number of bits set in mMask
  u32 mMask;
};

#endif
