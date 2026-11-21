// The rest of the Lua 5.0.2 API that the script bindings call, declared as lua/lua.h does (C++ linkage,
// the game compiles Lua as C++). lua.h itself needs the MSL headers, which the game build does not have.
#ifndef GAME_SCRIPT_LUA_API_H
#define GAME_SCRIPT_LUA_API_H

#include "game/lua_api.h"
#include "game/vsprintf.h"

#define LUA_REGISTRYINDEX (-10000)
#define LUA_IDSIZE 60

typedef int (*lua_CFunction)(lua_State* L);

// lauxlib.h's {name, function} row.
struct luaL_reg {
    const char* name;
    lua_CFunction func;
};

// lua.h's activation record (0x60 bytes).
struct lua_Debug {
  int event;
  const char* name;
  const char* namewhat;
  const char* what;
  const char* source;
  int currentline;
  int nups;
  int linedefined;
  char short_src[LUA_IDSIZE];
  int i_ci;
};

int lua_gettop(lua_State* L);
void lua_remove(lua_State* L, int idx);
void lua_insert(lua_State* L, int idx);
void lua_replace(lua_State* L, int idx);
int lua_isnumber(lua_State* L, int idx);
int lua_isstring(lua_State* L, int idx);
void* lua_touserdata(lua_State* L, int idx);
void lua_pushnil(lua_State* L);
const char* lua_pushvfstring(lua_State* L, const char* fmt, va_list argp);
const char* lua_pushfstring(lua_State* L, const char* fmt, ...);
void lua_pushcclosure(lua_State* L, lua_CFunction fn, int n);
void lua_pushboolean(lua_State* L, int b);
void lua_pushlightuserdata(lua_State* L, void* p);
void lua_rawget(lua_State* L, int idx);
int lua_equal(lua_State* L, int index1, int index2);
const char* lua_typename(lua_State* L, int t);
void lua_rawgeti(lua_State* L, int idx, int n);
void lua_newtable(lua_State* L);
void* lua_newuserdata(lua_State* L, unsigned long sz);
int lua_getmetatable(lua_State* L, int objindex);
void lua_settable(lua_State* L, int idx);
void lua_rawset(lua_State* L, int idx);
void lua_rawseti(lua_State* L, int idx, int n);
int lua_setmetatable(lua_State* L, int objindex);
void lua_setgcthreshold(lua_State* L, int newthreshold);
int lua_error(lua_State* L);
lua_State* lua_newthread(lua_State*);
int lua_pcall(lua_State*, int, int, int);               // (L, nargs, nresults, errfunc)
int lua_next(lua_State* L, int idx);
void lua_concat(lua_State* L, int n);
lua_State* lua_open();
void lua_close(lua_State* L);
int lua_getstack(lua_State* L, int level, lua_Debug* ar);
int lua_getinfo(lua_State* L, const char* what, lua_Debug* ar);
int lua_resume(lua_State* L, int narg);
int lua_yield(lua_State* L, int nresults);

lua_Number luaL_checknumber(lua_State* L, int narg);

// The game's hook in luaD_precall: called before every C function.
void luaSetCFunctionCallHook(lua_CFunction hook);

#define lua_isnil(L, n) (lua_type(L, (n)) == LUA_TNIL)

#endif
