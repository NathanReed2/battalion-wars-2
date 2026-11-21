// A block from the engine allocator handed to a Doug Lea heap. The Lua heap and the unit group items'
// heap are the same class: one destructor is registered for both.
#ifndef GAME_SLUAHEAP_H
#define GAME_SLUAHEAP_H

#include "game/net/cFxMemoryHeapDougLea.h"

extern "C" void* heapAlloc(u32 size, int heap, int kind);

// The level of the allocator's heap stack a block comes from (heapAlloc's heap argument)
enum eHeapStackLevel { eHeapStackLevel0, eHeapStackLevel1, eHeapStackLevel2 };

struct sLuaHeap {
    sLuaHeap() : mpBuffer(0) {}
    void init(const char* name, u32 size) {
        eHeapStackLevel level = eHeapStackLevel1;
        mpBuffer = heapAlloc(size, level, 10);
        mHeap.initFromBuffer(name, mpBuffer, size);
    }
    void shutdown() {
        mHeap.shutdown();
        mpBuffer = 0;
    }

  void* mpBuffer;
  cFxMemoryHeapDougLea mHeap;
};

#endif
