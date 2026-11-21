// The singleton of the local players'
// controllers. The players are cPlayerController objects.
#ifndef GAME_CPLAYERCONTROLLERS_H
#define GAME_CPLAYERCONTROLLERS_H

#include "game/gtypes.h"
#include "game/net/cPlayerControllerViewClass.h"

class cPlayerControllers;
extern cPlayerControllers* gPlayerControllers;

// The base that keeps gPlayerControllers pointing at the singleton: the constructor stores the address, the
// destructor clears it.
class cPlayerControllersSingleton {
public:
    inline cPlayerControllersSingleton();
    virtual ~cPlayerControllersSingleton();
};

class cPlayerControllers : public cPlayerControllersSingleton {
public:
    cPlayerControllers();
    virtual ~cPlayerControllers();
  u32 mCount;                      // compared with the HUD's number
  cPlayerControllerView* mpPlayer[2];       // the constructor clears both
};

inline cPlayerControllersSingleton::cPlayerControllersSingleton() {
    gPlayerControllers = static_cast<cPlayerControllers*>(this);
}

#endif
