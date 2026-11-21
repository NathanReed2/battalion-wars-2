// cModuleLoader: loads the game's dynamic modules from the "DLL\FinalRelease" folder: the BW2.sel
// export list, the zlib module wiizLib.rso and the HOME Button Menu module HomeButtonMenu.rso.gz, and binds their
// functions into pointer slots owned by other systems. Registered with its destructor at startup.
#ifndef GAME_CMODULELOADER_H
#define GAME_CMODULELOADER_H

#include "game/gtypes.h"
#include "game/net/cRsoLoader.h"

class cModuleLoader : public cRsoLoader {
public:
    cModuleLoader();
    virtual ~cModuleLoader();
    void load(int zlibOnly);                        // (cGame::init passes 1, the later call 0)

  void* mpHomeButtonMenu;              // module HomeButtonMenu.rso.gz
  void* mpZlib;                        // module wiizLib.rso
};

extern cModuleLoader gDllLoader;

#endif
