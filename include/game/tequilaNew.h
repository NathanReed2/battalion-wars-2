#ifndef GAME_TEQUILANEW_H
#define GAME_TEQUILANEW_H

#include "game/tequilaAlloc.h"

// The engine's operator new: the heap alloc of the interface, expanded at each new (the pair of
// tequilaDelete.h's operator delete).
inline void* operator new(unsigned long size) {
    return tequilaDynamicAlloc(size);
}

#endif
