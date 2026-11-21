// What the string classes (cFilePath) use of other files.
#ifndef GAME_FXSTRING_CALLS_H
#define GAME_FXSTRING_CALLS_H

#include "game/cFxString8.h"
#include "game/cFxStringBuf.h"

extern "C" {
cFxString8 fxString8Concat(const cFxString8&, const cFxString8&);
}

#endif
