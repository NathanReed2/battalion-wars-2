// The script manager: starts and stops the Lua state, loads the scripts and makes the script threads.
#include "game/sScriptManagerHolder.h"
#include "game/cLuaScriptThread.h"
#include "game/script_functions.h"
#include "game/script_lua_api.h"
#include "game/cFxString8.h"
#include "game/cMemTag.h"

extern cMemTag gLevelTag;                                // also the tag of the sprite basetypes (sprite_calls.h)

// Light-userdata key of the global table that anchors every coroutine
static char* sThreadsKey = "threads";

// The Lua state of a script manager, reached through its cLuaStateHolder base
static inline lua_State* stateOf(cLuaStateHolder* holder) {
    return holder->mL;
}

bool cScriptManager::startUp() {
    if (mL) {
        return false;
    }
    initScripts();
    if (!openState()) {
        return false;
    }
    lua_pushlightuserdata(stateOf(this), sThreadsKey);
    lua_newtable(stateOf(this));
    lua_settable(stateOf(this), LUA_GLOBALSINDEX);
    registerScriptFunctions(stateOf(this));
    registerScriptTables(stateOf(this));
    sInitialising = 1;
    lua_setgcthreshold(stateOf(this), 0);
    reportMemUsage("Lua startup completed");
    return true;
}

void cScriptManager::shutDown() {
    if (mL) {
        closeState();
    }
    shutdownScripts();
}

bool cScriptManager::callFunction(const char* name) {
    int status = 0;
    if (!name || !*name) {
        return false;
    }
    if (!mL) {
        return false;
    }
    if (hasFunction(name)) {
        lua_pushstring(stateOf(this), name);
        lua_gettable(stateOf(this), LUA_GLOBALSINDEX);
        if (lua_pcall(stateOf(this), 0, 0, 0) != 0) {
            status = 2;
        }
    } else {
        return false;
    }
    if (status != 0) {
        return false;
    }
    return true;
}

bool cScriptManager::runBuffer(const void* data, u32 size, const char* name) {
    if (!mL) {
        return false;
    }
    int error;
    int status = luaLoadBuffer(*this, data, size, name, &error);
    if (status == 0) {
        error = lua_pcall(stateOf(this), 0, 0, 0);
        if (error != 0) {
            status = 2;
        }
    }
    reportMemUsage(name);
    if (status == 2) {
        reportError(name, true);
        return false;
    }
    return status == 0;
}

bool cScriptManager::hasFunction(const char* name) {
    lua_pushstring(stateOf(this), name);
    lua_gettable(stateOf(this), LUA_GLOBALSINDEX);
    bool found = lua_type(stateOf(this), -1) == LUA_TFUNCTION;
    lua_settop(stateOf(this), -2);
    return found;
}

cLuaScriptThread* cScriptManager::createThread(const char* name) {
    if (!mL) {
        return 0;
    }
    if (!hasFunction(name)) {
        return 0;
    }
    lua_State* thread = lua_newthread(stateOf(this));
    if (!thread) {
        return 0;
    }
    int top = lua_gettop(stateOf(this));
    lua_pushlightuserdata(stateOf(this), sThreadsKey);
    lua_gettable(stateOf(this), LUA_GLOBALSINDEX);
    lua_pushlightuserdata(stateOf(this), thread);
    lua_pushvalue(stateOf(this), top);
    lua_settable(stateOf(this), top + 1);
    lua_settop(stateOf(this), -3);
    if (pushFunction(name, thread)) {
        reportMemUsage(0);
        return new (gLevelTag, 0) cLuaScriptThread(name, thread);
    }
    return 0;
}

bool cScriptManager::pushFunction(const char* name, lua_State* thread) {
    if (hasFunction(name)) {
        lua_pushstring(thread, name);
        lua_gettable(thread, LUA_GLOBALSINDEX);
        return true;
    }
    return false;
}

void cScriptManager::removeThread(cLuaStateHolder* thread) {
    lua_State* threadState = thread->takeState();
    // takeState has just cleared thread->mL, so this block never runs
    if (thread->mL) {
        int top = lua_gettop(stateOf(this));
        lua_pushlightuserdata(stateOf(this), sThreadsKey);
        lua_gettable(stateOf(this), LUA_GLOBALSINDEX);
        lua_pushlightuserdata(stateOf(this), threadState);
        lua_pushnil(stateOf(this));
        lua_settable(stateOf(this), top + 1);
        lua_settop(stateOf(this), -2);
    }
}

void cScriptManager::readyLevelStart() {
    lua_setgcthreshold(stateOf(this), 0);
    reportMemUsage("Lua - ready level start up for level start");
    sInitialising = 2;
}

inline sScriptManagerHolder::sScriptManagerHolder() : mManager(0) {}

sScriptManagerHolder gScriptManager;
