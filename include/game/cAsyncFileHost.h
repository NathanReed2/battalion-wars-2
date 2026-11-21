// The PC file host of cAsyncFile (a member of cControllerState): on the console every call does nothing.
#ifndef GAME_CASYNCFILEHOST_H
#define GAME_CASYNCFILEHOST_H

#include "game/gtypes.h"

extern "C" {
// The host's constructor and destructor: the class is cFileDevice's cAsyncFileHost (its static is built and
// destroyed by them); cAsyncFile and cGameFile call them on their host member in place
void __ct__14cAsyncFileHostFv(void* host);
void* __dt__14cAsyncFileHostFv(void* host, int freeMemory);
int fileHostOpen(void* host, const char* name, int mode);
int fileHostClose(void* host);
int fileHostRead(void* host, void* buffer, u32 length);   // reads (PC)
int fileHostSeek(void* host, u32 offset, int origin);   // seeks (PC)
u32 fileHostGetLength(void* host);
int fileHostGetPosition(void* host);
}

#endif
