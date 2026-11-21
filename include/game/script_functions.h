// The entry points of the script bindings that the script manager (cScriptManager) calls.
#ifndef GAME_SCRIPT_FUNCTIONS_H
#define GAME_SCRIPT_FUNCTIONS_H

struct lua_State;

void initScripts();                                         // the Lua heap and the script state
void shutdownScripts();
void registerScriptFunctions(lua_State*);
void registerScriptTables(lua_State*);
void reportMemUsage(const char*);                           // empty; the label is the script phase
extern int sInitialising;                                   // 0 while the scripts register, 1 loading, 2 running

#endif
