// A world object that runs a script thread.
#ifndef GAME_CSCRIPTABLE_H
#define GAME_CSCRIPTABLE_H

#include "game/cWorldObject.h"
#include "game/cLuaScriptThread.h"
#include "game/cTypeList.h"

class cScriptable : public cWorldObject {
public:
    REFLECT_DECLARE(cScriptable)
    REFLECT_DECLARE_SUPER(cScriptable)

    cScriptable();
    virtual ~cScriptable();

    static cTypeList sBaseTypes;

  cLuaScriptThread* mpScript;      // the script thread (cGameScriptResource::setHandle stores it); the destructor deletes it; cDestroyableObject's update calls it
};

#endif
