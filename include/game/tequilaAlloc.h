#ifndef GAME_TEQUILAALLOC_H
#define GAME_TEQUILAALLOC_H

// The Tequila effect engine's allocator (tequilaAlloc): calls through the allocator object.
// The engine's classes take their operator new / delete from it.
struct sTequilaAllocated {
    static void* operator new(unsigned long size);
};
extern "C" void* tequilaAllocArray(unsigned long);
extern "C" void tequilaFree(void* block);
extern "C" void tequilaFreeArray(void* block);
extern "C" void* tequilaDynamicAlloc(unsigned long size);
extern "C" void tequilaDynamicFree(void* block);

#endif
