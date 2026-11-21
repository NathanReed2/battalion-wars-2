// Debug "skip" console command matcher.
#ifndef GAME_CARMYTEXTUREFILTER_H
#define GAME_CARMYTEXTUREFILTER_H

#include "game/gtypes.h"

class cArmyTextureFilter {
public:
    virtual bool rejects(const char* command);      // "skip" or the army's "skipXX"

  s32 mArmy;               // 0 WF, 1 XY, 2 TT, 3 SE, 4 UW, 6 AI
};

extern cArmyTextureFilter gSkipCommand;

#endif
