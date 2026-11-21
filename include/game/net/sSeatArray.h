// What cOrderUnit::getSeatData gives out: a record whose first word points to the data with the flags.
#ifndef GAME_NET_SSEATARRAY_H
#define GAME_NET_SSEATARRAY_H

#include "game/net/sSeatBaseFlags.h"

struct sSeatArray {
  sSeatBaseFlags* mpData;
};

#endif
