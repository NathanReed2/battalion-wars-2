// The functions of guiScriptValues.cpp that other files call.
#ifndef GAME_GUISCRIPTVALUES_H
#define GAME_GUISCRIPTVALUES_H

#include "game/gtypes.h"

class cFxStringBuf;
struct lua_State;

const u16* guiGetText(u32 id);
// Call the function under its pushed arguments (their count on top) and read one result.
double guiCallNumber(lua_State* L);
void guiCallColour(lua_State* L, u8* rgba);
void guiCallMatrix(lua_State* L, float* out);
void guiCallText(lua_State* L, cFxStringBuf* out);
void guiCallVector2(lua_State* L, float* out);
void guiCallVector2Strict(lua_State* L, float* out);
void guiReadColourTable(lua_State* L, u8* rgba, int table);
void guiReadMatrixTable(lua_State* L, float* out, int table);  // 16 floats, rows or flat
// Read the table at idx into out.
void guiReadTextList(lua_State* L, cFxStringBuf* out, int table);  // texts of a table, joined
void guiReadVector2Table(lua_State* L, float* out, int table);

#endif
