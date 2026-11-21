// A peer record: name, id, address; the unit of the join messages, written by cBitStream::writeHost.
#ifndef GAME_NET_SNETPEER_H
#define GAME_NET_SNETPEER_H

#include "game/net/cNetAddress.h"

struct sNetPeer {
  char mName[0x18];
  int mId;
  cNetAddress mAddress;

    void assign(const sNetPeer& other);
};

#endif
