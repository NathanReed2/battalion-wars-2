// The Revolution OS types and time macros the game code uses (the SDK's, plus the 64-bit millisecond conversion).
#ifndef GAME_NET_OS_TYPES_H
#define GAME_NET_OS_TYPES_H

#include "game/gtypes.h"
#include "game/net/os_time.h"            // OSTime
#include "revolution/OS.h"
#include "revolution/OS/OSSemaphore.h"

extern "C" {
s32 OSTryWaitSemaphore(OSSemaphore* sem);
void OSLoadFPUContext(OSContext* context);
}

// The SDK's OSMillisecondsToTicks multiplies in 32 bits; the game's multiplies in 64.
#undef OSMillisecondsToTicks
#define OSMillisecondsToTicks(msec) ((s64)(msec) * (OS_TIMER_CLOCK / 1000))

#endif
