// Doug Lea heap of the engine. Only what the
// network code uses; the rest of the class is in its own unit.
#ifndef GAME_NET_CFXMEMORYHEAPDOUGLEA_H
#define GAME_NET_CFXMEMORYHEAPDOUGLEA_H

#include "game/gtypes.h"
#include "game/net/placement_new.h"

#include "game/net/cNetPool.h"

class cFxStringBuf;

class cFxString;

class cFxString8Buf;

class cFxMemoryHeapDougLea : public cNetAllocator {
public:
    cFxMemoryHeapDougLea();
    virtual ~cFxMemoryHeapDougLea();
    virtual void* alloc(u32 size);
    virtual void free(void* block, u32 size);
    virtual void* realloc(void*, u32, u32);
    virtual void* allocAligned(u32, u32);                                      // size, alignment
    virtual void freeAligned(void*, u32);                                     // block, size (unused)
    virtual void* reallocAligned(void* block, int size, int newSize, u32 alignment);
    virtual int canWalkBlocks();
    virtual void walkBlocks(void (*callback)(void*, u32), void* context);   // empty
    virtual u32 getBlockSize(void*);                                    // 0 for null

    int init(const char* name, cNetAllocator* parent, u32 size);        // 0 when the parent has no room
    bool initFromBuffer(const char* name, void* buffer, u32 size);      // returns 1
    int shutdown();

  void* mpBuffer;                  // the heap's memory (its dlmalloc state at the start)
    union {
  u32 mSize;
  int mInitialised;            // nonzero once the heap has its memory
    };
  int mBlocks;                     // blocks allocated
};

extern "C" {
void fxString8BufGrow(cFxString8Buf* self, int size);
void* fxMemmove(void* dst, const void* src, u32 size);  // memmove, returns dst
cFxString* fxStringAssign(cFxString* string, const cFxString* other);
cFxString8Buf* fxString8BufInitFromChars(cFxString8Buf* self, const char* chars, int count);
cFxStringBuf* fxString16BufInitFromChars(cFxStringBuf* self, const u16* chars, int count);  // the same for 16-bit characters
}

#endif
