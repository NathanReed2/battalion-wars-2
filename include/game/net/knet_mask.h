// Player bit masks of the KNET code (bit i = player i, 4 players).
#ifndef GAME_NET_KNET_MASK_H
#define GAME_NET_KNET_MASK_H

#include "game/gtypes.h"
#include "game/net/cBitStream.h"

// A set of players, returned by value.
struct sNetMask {
    u16 mBits;
    sNetMask() {}
    sNetMask(int keep);
    sNetMask(const sNetMask& other) { mBits = other.mBits; }    // non-trivial copy
    operator const u16*() const { return &mBits; }
};

int maskHighestBit(const u16* mask);
int maskLowestBit(const u16* mask);
u32 maskCount(const u16* mask);
bool maskIsSingle(const u16* mask);
inline int maskAnd(const u16* mask, int bits) {
    return *mask & bits;
}

#endif
