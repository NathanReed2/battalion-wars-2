// The manager of the HUD widgets' marker lists: 36 pool
// lists and a flag each that says the list is taken by a widget.
#ifndef GAME_CHUDUNITMARKERMANAGER_H
#define GAME_CHUDUNITMARKERMANAGER_H

#include "game/cHUDUnitMarkerPoolList.h"
#include "game/cMemTag.h"
#include "game/sAllocHeader.h"

extern cMemTag gLevelTag;                    // memory tag of the HUD

class cHUDUnitMarkerManager {
public:
    cHUDUnitMarkerManager();
    virtual ~cHUDUnitMarkerManager();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gLevelTag.mValue, size, 1);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }
    static void create();
    static void destroy();

  cHUDUnitMarkerPoolList mLists[36];
  int mUsed[36];                  // 1: the list at the same index is taken by a widget
};

extern cHUDUnitMarkerManager* gHUDUnitMarkerManager;              // the singleton

#endif
