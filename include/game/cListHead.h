// The first three words of a grow pool list (cGrowPoolListBase: vptr, first and end element), as the level code reads them.
#ifndef GAME_CLISTHEAD_H
#define GAME_CLISTHEAD_H

#include "game/gtypes.h"

// List header: the first element, then the end marker.
template <class T>
struct cListHead {
    u32 pad_00;
    T* mpFirst;
    T* mpEnd;
};

#endif
