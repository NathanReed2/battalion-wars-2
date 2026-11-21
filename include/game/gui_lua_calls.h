// Lua helpers of the GUI code that cGUIMetaTypes calls, declared as GUIScript.h does (its lua_ enum clashes with
// lua_api.h, so it cannot be included here).
#ifndef GAME_GUI_LUA_CALLS_H
#define GAME_GUI_LUA_CALLS_H

#include "game/lua_api.h"
#include "game/cFxStringBuf.h"

// Call the function under its pushed arguments (their count on top) and read one result.
bool guiCallBool(lua_State* L);                                         // bool (GUIScript.h: int)

#endif
