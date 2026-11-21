// What the front end's page stack uses of other files.
#ifndef GAME_FRONTEND_PAGES_CALLS_H
#define GAME_FRONTEND_PAGES_CALLS_H

#include "game/gtypes.h"
#include "game/cObjectId.h"
#include "game/cFxString8.h"
#include "game/script_calls.h"
#include "game/sDrawFlags.h"
#include "game/net/sVec2.h"
struct sU8Color;
#include "game/engine_core_calls.h"
#include "game/drawState.h"

struct lua_State;
class cGUIControllerBlip;
class cGUIPage;
class cGUIWidget;
class cViewer;
class cVideoPlayer;

extern "C" {
void controlsRefresh(void*);
}

// operator new of the front end's strings: heapAlloc(size, heap, kind) (script_calls.h)
inline void* operator new(unsigned long size, int heap, int kind) {
    return heapAlloc(size, heap, kind);
}

const void* lua_topointer(lua_State* L, int idx);               // Lua 5.0 (C++ linkage, as in lua_api.h)

// read signed in some places and unsigned in others
extern s8 gAlphaTestMode;                                         // alpha test mode last set
extern u8 kColourByteBlack[4];                                      // the clear colour

#endif
