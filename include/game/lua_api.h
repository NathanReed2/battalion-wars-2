// The Lua 5.0.2 API calls of the game code, as lua/lua.h declares them (lua.h itself needs the MSL headers, which
// the game build does not have). BW2 compiles Lua as C++, so these keep C++ linkage.
#ifndef GAME_LUA_API_H
#define GAME_LUA_API_H

struct lua_State;
typedef double lua_Number;

#define LUA_GLOBALSINDEX (-10001)

#define LUA_TNIL 0
#define LUA_TBOOLEAN 1
#define LUA_TLIGHTUSERDATA 2
#define LUA_TNUMBER 3
#define LUA_TSTRING 4
#define LUA_TTABLE 5
#define LUA_TFUNCTION 6
#define LUA_TUSERDATA 7
#define LUA_TTHREAD 8

void lua_settop(lua_State* L, int idx);
int lua_type(lua_State* L, int idx);
lua_Number lua_tonumber(lua_State* L, int idx);
int lua_toboolean(lua_State* L, int idx);
const char* lua_tostring(lua_State* L, int idx);
void lua_pushnumber(lua_State* L, lua_Number n);
void lua_pushstring(lua_State* L, const char* s);
void lua_gettable(lua_State* L, int idx);
void lua_pushvalue(lua_State* L, int idx);
void lua_call(lua_State* L, int nargs, int nresults);
// lua_load reads the chunk through the reader (lua.h's lua_Chunkreader; size_t is unsigned long)
typedef const char* (*lua_Chunkreader)(lua_State*, void*, unsigned long*);
int lua_load(lua_State*, lua_Chunkreader, void*, const char*);       // (L, reader, user data, chunk name)

#define lua_pop(L, n) lua_settop(L, -(n)-1)

#endif
