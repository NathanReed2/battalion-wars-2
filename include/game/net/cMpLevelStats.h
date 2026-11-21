// cMpLevelStats: the multiplayer counters kept per level and category inside a profile record
// (cWiiProfileList). 30 levels x 6 u16 counters.
#ifndef GAME_NET_CMPLEVELSTATS_H
#define GAME_NET_CMPLEVELSTATS_H

#include "game/gtypes.h"

#define MP_STAT_LEVELS 30
#define MP_STAT_CATEGORIES 6

class cMpLevelStats {
public:
    cMpLevelStats();
    void adjust(int level, int category, int increment);    // saturating +1 (cap 0xFFFE), or -1
    void reset();
    u16 get(int level, int category) const;
    u8 calcRank() const;

  u16 mCount[MP_STAT_LEVELS][MP_STAT_CATEGORIES];   // category 0 started, 1..5 finished kinds (cMatcher::addSkillKeys)
};

u8 rankFromDiff(int diff);                             // (Lua GetRankFromDiff)

#endif
