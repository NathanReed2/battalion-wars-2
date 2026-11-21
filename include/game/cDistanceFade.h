// The embedded object of cDestroyableObject (mDistanceFade): six floats zeroed by its constructor, which
// then sets a default.
#ifndef GAME_CDISTANCEFADE_H
#define GAME_CDISTANCEFADE_H

#include "game/gtypes.h"

class cDistanceFade {
public:
    cDistanceFade();
    ~cDistanceFade();

  f32 mFadeCoefficients[6];
};

extern "C" {
f32 angleWrapPi(f32 angle);
}

#endif
