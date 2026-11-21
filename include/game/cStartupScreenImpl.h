// a + b as a new string.
#ifndef GAME_CSTARTUPSCREENIMPL_H
#define GAME_CSTARTUPSCREENIMPL_H

#include "game/fxstring_calls.h"
#include "game/cFxString8Buf.h"

extern "C" inline cFxString8 fxString8Concat(const cFxString8& a, const cFxString8& b) {
    cFxString8Buf sum(a, b);
    return cFxString8(sum);
}

#endif
