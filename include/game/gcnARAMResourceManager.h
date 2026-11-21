// The functions of gcnARAMResourceManager.cpp that other files call.
#ifndef GAME_GCNARAMRESOURCEMANAGER_H
#define GAME_GCNARAMRESOURCEMANAGER_H

#include "game/gtypes.h"

extern "C" {
int aramCopyFromMemory(u32 source, u32 dest, u32 length);
int aramCopyToMemory(void* dest, u32 source, u32 length);
void aramWaitForTransfers();
int aramPostRead(void* source, void* dest, u32 length, void (*done)(void*), void* user);
u32 aramGetFreeRequestCount();
void aramShutdown();
}

#endif
