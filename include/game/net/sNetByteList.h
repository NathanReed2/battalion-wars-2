// Byte list sent as a count [0, 9] followed by that many bytes.
#ifndef GAME_NET_SNETBYTELIST_H
#define GAME_NET_SNETBYTELIST_H

#include "game/net/cBitStream.h"

struct sNetByteList {
    void write(cBitStream* stream) const;
    void read(cBitStream* stream);

    sNetByteList() {}                           // user constructor: copied member by member
    ~sNetByteList() {}                          // not a trivial assignment: a message's implicit operator= copies it member
                                                // by member

  u8 mTargetIds[9];
    u32 mCount;                       // count
};

#endif
