// cRsoLoader: the base of the module loader.
#ifndef GAME_CRSOLOADER_H
#define GAME_CRSOLOADER_H

#include "game/gtypes.h"
#include "game/fxString.h"

// the list of loaded modules, linked through their first word; the destructor unlinks them
struct sModuleList {
    ~sModuleList() { slistUnlinkAll(this, 0); }

  void* mpHead;
};

class cRsoLoader {
public:
    cRsoLoader();
    virtual ~cRsoLoader();

  void* mpList;                        // 0 until the BW2.sel list is loaded
  u32 mpJumpCode;
  sModuleList mModules;            // unlinked by slistUnlinkAll in the destructor
};

extern "C" {
int rsoLoadListAndMakeJumpCode(cRsoLoader* loader, const char* path, int heapId);
void* rsoLoadModule(cRsoLoader* loader, const char* path, int heap, int fileKind, int imageKind);
void rsoBindSymbolTable(void* module, const void* symbols, int count, int flag);
}

#endif
