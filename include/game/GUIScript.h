// Readers that turn GUI script values (Lua) into C++ values: a property may be given as a plain value, a table of
// components, the name of a global (string) or a function (called with the argument count on the stack top).
// Defined in guiScriptValues; the widget classes call them.
#ifndef GAME_GUISCRIPT_H
#define GAME_GUISCRIPT_H

#include "game/gtypes.h"
#include "game/cFxStringBuf.h"

// The Lua 5.0 calls these readers make (the game flags have no MSL include path for lua/lua.h).
struct lua_State;
enum { LUA_TNIL = 0, LUA_TBOOLEAN = 1, LUA_TLIGHTUSERDATA = 2, LUA_TNUMBER = 3, LUA_TSTRING = 4, LUA_TTABLE = 5, LUA_TFUNCTION = 6,
       LUA_TUSERDATA = 7, LUA_TTHREAD = 8 };
const int LUA_GLOBALSINDEX = -10001;
int lua_type(lua_State* L, int idx);
double lua_tonumber(lua_State* L, int idx);
int lua_toboolean(lua_State* L, int idx);
const char* lua_tostring(lua_State* L, int idx);
void* lua_touserdata(lua_State* L, int idx);
void lua_settop(lua_State* L, int idx);
void lua_pushnumber(lua_State* L, double n);
void lua_pushstring(lua_State* L, const char* s);
void lua_pushlightuserdata(lua_State* L, void* p);
void lua_gettable(lua_State* L, int idx);
void lua_settable(lua_State* L, int idx);
void lua_rawgeti(lua_State* L, int idx, int n);
void lua_call(lua_State* L, int nargs, int nresults);
#define lua_pop(L, n) lua_settop(L, -(n)-1)

extern const char* sGUIStateFields[7];

// Names of the fields of a GUI state table.
enum eGUIStateField {
    GUISTATE_FADE_COLOUR,
    GUISTATE_OBJECT_PTR,
    GUISTATE_CLEAR_COLOUR,
    GUISTATE_IS_ACTIVE,
    GUISTATE_REV_CON_CURSOR,
    GUISTATE_CURSOR_SELECT,
    GUISTATE_CURSOR_HELD
};

void guiReadString(lua_State* L, char* out, int size);                  // top of stack
void guiReadTextList(lua_State* L, cFxStringBuf* out, int table);       // texts of a table, joined
cFxStringBuf guiJoinText(const cFxStringBuf& a, const cFxStringBuf& b);
void guiReadColourTable(lua_State* L, u8* rgba, int table);
void guiReadVector2Table(lua_State* L, float* out, int table);
void guiReadVector4Table(lua_State* L, float* out, int table);
void guiReadMatrixTable(lua_State* L, float* out, int table);           // 16 floats, rows or flat
double guiCallNumber(lua_State* L);
int guiCallBool(lua_State* L);
void guiCallText(lua_State* L, cFxStringBuf* out);
void guiCallVector2(lua_State* L, float* out);
void guiCallVector2Strict(lua_State* L, float* out);
void guiCallColour(lua_State* L, u8* rgba);
void guiCallMatrix(lua_State* L, float* out);
double guiReadNamedNumber(lua_State* L);                                // global named by the stack top
int guiReadNamedBool(lua_State* L);
void guiReadNamedColour(lua_State* L, u8* rgba);
void guiReadNamedVector2(lua_State* L, float* out);
int guiHasStateField(lua_State* L, int field);
void* guiGetStateObject(lua_State* L, int field);
void guiSetStateObject(lua_State* L, int field, void* object);
int guiGetStateBool(lua_State* L, int field);
void guiGetStateColour(lua_State* L, int field, u8* rgba);
const u16* guiGetText(u32 id);

#endif
