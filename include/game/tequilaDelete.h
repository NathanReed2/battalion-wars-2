#ifndef GAME_TEQUILADELETE_H
#define GAME_TEQUILADELETE_H

#include "game/tequilaAlloc.h"

// The engine's operator delete: the heap free of the interface, expanded at each delete.
inline void operator delete(void* block) {
    tequilaDynamicFree(block);
}

#endif
