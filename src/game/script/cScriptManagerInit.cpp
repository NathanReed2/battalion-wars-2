// The script manager (cScriptManager).
#include "game/cScriptManager.h"
#include "game/cMatrix4x4.h"
#include "game/script_lua_api.h"
#include "game/msl_math_calls.h"

// The base's destructor, inlined in ~cScriptManager (cLuaStateHolder.h only declares it).
inline cLuaStateHolder::~cLuaStateHolder() {}

cScriptManager::cScriptManager(lua_State* L) : cLuaStateHolder(L) {
}

cScriptManager::~cScriptManager() {
    if (mL) {
        closeState();
    }
}

bool cScriptManager::openState() {
    if (mL) {
        return false;
    }
    mL = lua_open();
    return mL != 0;
}

bool cScriptManager::closeState() {
    if (!mL) {
        return false;
    }
    lua_close(takeState());
    return true;
}
