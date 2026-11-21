// Functions and data of other systems that the lobby calls.
#ifndef GAME_NET_LOBBY_CALLS_H
#define GAME_NET_LOBBY_CALLS_H

#include "game/net/mp_wrappers.h"
#include "game/gtypes.h"
#include "game/version.h"
#include "game/net/knet_mask.h"
#include <stdio.h>
#include <string.h>
#include "MSL/internal/wstring.h"
#include "game/msl_math_calls.h"   // __fabs
#include "game/cRenderParams.h"

class cNetGame;
class cSaveData;

#if BUILD_VERSION >= BW2_EU
void mpUnAccentString(const char* name, char* out, int size);            // EU (mpScript)
#endif

extern s8 gFrameCopyEnabled;
extern u8 gMissionComplete;
extern void* gRenderParams;

#endif
