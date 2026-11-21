#ifndef GAME_NET_PLACEMENT_NEW_H
#define GAME_NET_PLACEMENT_NEW_H

// <new> where the MSL path exists; the same inline function otherwise.
#ifdef REVOLUTION
#include <new>
#else
inline void* operator new(unsigned long, void* place) {
    return place;
}
#endif

#endif
