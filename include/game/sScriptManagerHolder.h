// The global script manager inside a struct of its own. The static destructor chain calls the
// struct's destructor, which destroys the member with flag -1 and then deletes with the global delete.
#ifndef GAME_SSCRIPTMANAGERHOLDER_H
#define GAME_SSCRIPTMANAGERHOLDER_H

#include "game/cScriptManager.h"

struct sScriptManagerHolder {
    sScriptManagerHolder();

  cScriptManager mManager;
};

extern sScriptManagerHolder gScriptManager;

#endif
