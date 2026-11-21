// What the skinning buffer (cSkinningBuffer) uses of other files. The heap calls
// (net_calls.h) and the freelist calls (cGameFile.h, sprite_calls.h) are declared there.
#ifndef GAME_SKINNING_CALLS_H
#define GAME_SKINNING_CALLS_H

#include "game/gtypes.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "game/cFreelist.h"

class cFreelist;

extern s32 gCurrentMemoryFrame;                                // heap of the level being set up (1 or 2)
                                                        // it is read again for the call after the compare)

#endif
