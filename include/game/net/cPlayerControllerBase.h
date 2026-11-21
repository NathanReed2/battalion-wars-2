// The base of the controller: its blocks are freed with heapMarkBlockReleased.
// Its own header so cPlayerController.cpp can complete it before cRevConScrollRegionBase.
#ifndef GAME_CPLAYERCONTROLLERBASE_H
#define GAME_CPLAYERCONTROLLERBASE_H

#include "game/sAllocHeader.h"

class cPlayerControllerBase {
public:
    virtual ~cPlayerControllerBase();                       // defined inline in cPlayerController.cpp
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  u8 pad_04[4];
};

#endif
