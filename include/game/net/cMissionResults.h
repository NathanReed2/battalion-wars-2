// Score summary handed to the result screen, held in the save-data object
#ifndef GAME_CMISSIONRESULTS_H
#define GAME_CMISSIONRESULTS_H

#include "game/gtypes.h"

class cMissionResults {
public:
    cMissionResults();

  u32 mSpeedData[2];               // Lua GetMissionSpeedData
  s32 mKills[2][4][2];   // per side (A, B), per unit class, two counters; Lua
                                   // GetMissionTechniqueData returns [0], GetMissionPowerData [1]
  u8 mPowerFlags[2];
  u8 mTechniqueFlags[2];
  bool mObjectivesResult[3];       // SetObjectivesResult
  u8 pad_4F;
  u32 mOpponentScore;              // Lua GetFriendlyScoreTotals() returns it (the names disagree)
  u32 mOwnScore;                   // Lua GetEnemyScoreTotals() returns it
  u8 mOwnSide;
  u8 mOpponentSide;
  u8 pad_5A[2];
};

#endif
