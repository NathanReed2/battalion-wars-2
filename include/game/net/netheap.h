// The network heap (a cFxMemoryHeapDougLea of gNetHeapSize bytes) and the allocator callbacks SO and DWC use.
#ifndef GAME_NET_NETHEAP_H
#define GAME_NET_NETHEAP_H

#include "game/gtypes.h"

extern const char* const gGameName;
extern const char* const gSecretKey;
extern int gNetHeapSize;

const char* getSOErrorName(int code);
void netLock();
void netUnlock();
void* netAlloc32(u32 name, s32 size);       // SOInit's allocator (SO_AllocFunc)
void* netAlloc(u32 name, u32 size, u32 align);
void netFree(u32 name, void* block, s32 size);   // SOInit's free (SO_FreeFunc)
void netFreeBlock(u32 name, void* block, u32 size);

#endif
