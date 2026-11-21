// The effect engine's memory: a Doug Lea heap over a buffer from the game's heap (made by
// cEngineParticleInterface::init, deleted by the destructor).
// The base is sLuaHeap (a block handed to a Doug Lea heap).
#ifndef GAME_STEQUILAHEAP_H
#define GAME_STEQUILAHEAP_H

#include "game/tequilaAlloc.h"
#include "game/sLuaHeap.h"

struct sTequilaHeap : sTequilaAllocated, sLuaHeap {
    ~sTequilaHeap() {}
    static void operator delete(void* block) { tequilaFree(block); }
};

#endif
