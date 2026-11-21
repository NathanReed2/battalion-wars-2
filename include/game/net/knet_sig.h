// Frame check value of the KNET object table: CRC-32 of the frame body in the first 4 of 9 bytes.
#ifndef GAME_NET_KNET_SIG_H
#define GAME_NET_KNET_SIG_H

#include "game/gtypes.h"

struct sNetSig {
    u8 mBytes[9];

    sNetSig();
    void compute(const u8* data, int length);
    bool operator==(const sNetSig& other) const;
    bool operator!=(const sNetSig& other) const { return !(*this == other); }
};

#endif
