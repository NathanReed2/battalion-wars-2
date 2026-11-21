// One entry of the server list the KNET transport returns (cKNETWiiSession::getServerList); RequestJoinMPGame walks
// the entries and joins the index-th valid one.
#ifndef GAME_NET_SNETSERVERENTRY_H
#define GAME_NET_SNETSERVERENTRY_H

#include "game/gtypes.h"

struct sNetServerEntry {
  u8 pad_00[0x30];
  u8 mValid;                   // only entries with it set are counted
  u8 pad_31[3];
};

#endif
