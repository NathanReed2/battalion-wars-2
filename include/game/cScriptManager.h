// The script manager: owns the Lua state (the cLuaStateHolder base, mL), loads the
// scripts and makes the script threads (cLuaScriptThread). One instance, inside sScriptManagerHolder.
#ifndef GAME_CSCRIPTMANAGER_H
#define GAME_CSCRIPTMANAGER_H

#include "game/cPoolItem.h"
#include "game/cLuaStateHolder.h"

struct sScriptManagerHolder;

class cLuaScriptThread;

class cScriptManager : public cPoolItem, public cLuaStateHolder {
public:
    cScriptManager(lua_State*);
    virtual ~cScriptManager();
    bool openState();                                       // lua_open
    bool closeState();                                      // lua_close

    bool startUp();
    void shutDown();
    bool callFunction(const char*);                         // (name)
    bool runBuffer(const void*, u32, const char*);          // (data, size, name)
    bool hasFunction(const char*);                          // (name)
    cLuaScriptThread* createThread(const char*);                // (function name)
    bool pushFunction(const char*, lua_State*);             // (name, thread)
    void removeThread(cLuaStateHolder*);                       // (thread)
    void readyLevelStart();
};

extern sScriptManagerHolder gScriptManager;

#endif
