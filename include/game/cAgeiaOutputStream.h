// The physics engine's message sink: error messages below code 0xCD are printed with
// "AGEIA PHYSX: %s\n". The one object is gAgeiaOutputStream, built by the unit's static initialiser.
#ifndef GAME_CAGEIAOUTPUTSTREAM_H
#define GAME_CAGEIAOUTPUTSTREAM_H

#include "game/gtypes.h"

class cAgeiaOutputStream {
public:
    virtual void reportError(int code, const char* message, const char* file, int line);
    virtual int reportAssertViolation();
    virtual void print(const char* message);
};

extern cAgeiaOutputStream gAgeiaOutputStream;

#endif
