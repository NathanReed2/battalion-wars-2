// A cFxString / cFxString8 handle seen as its one pointer, for the callers that copy and release it by hand.
#ifndef GAME_NET_SREFHANDLE_H
#define GAME_NET_SREFHANDLE_H

#include "game/gtypes.h"
#include "game/cFxStringRep.h"

struct sRefHandle {
  cFxStringRep* mpRep;
};

extern "C" {
void __dt__10cFxString8Fv(sRefHandle* handle, int deleteFlag);   // cFxString8's destructor
}

#endif
