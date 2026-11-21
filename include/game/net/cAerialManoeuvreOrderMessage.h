// A message handled by the behaviours' base, which
// starts an order from it.
#ifndef GAME_CAERIALMANOEUVREORDERMESSAGE_H
#define GAME_CAERIALMANOEUVREORDERMESSAGE_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cAerialManoeuvreOrderMessage {
public:
  u8 pad_00[4];
  int mManoeuvre;
  sVector4 mPosition;
  u32 mManoeuvreId;                      // compared unsigned
  f32 mTimeLimit;                      // the order is only started while it is below 4.0
};

#endif
