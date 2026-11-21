// Holds a Lua thread's state and reports its errors.
#ifndef GAME_CLUASTATEHOLDER_H
#define GAME_CLUASTATEHOLDER_H

#include "game/gtypes.h"

struct lua_State;

class cLuaStateHolder {
public:
    cLuaStateHolder(lua_State* L);
    inline virtual ~cLuaStateHolder();   // {}: defined where it is used (cLuaScriptThread.cpp, cScriptManagerInit.cpp)
    lua_State* takeState();                                 // the state, which the holder lets go of
    void reportError(const char* name, bool pop);

  lua_State* mL;
};

// Loads a buffer into the holder's state; the holder is taken by reference, so the script manager passes its base
// subobject without the null check of a pointer conversion.
extern "C" int luaLoadBuffer(cLuaStateHolder&, const void*, u32, const char*, int*);

extern "C" {
const char* luaReadBufferChunk(lua_State* L, void* userData, unsigned long* size);
}

#endif
