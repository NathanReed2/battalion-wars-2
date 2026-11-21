// The end-of-mission message of DeclareVictory (0, 0), VictoryDance
// (1, 0) and DefeatLament (0, 1), posted to every object; NET_MSG_DISPATCH.
#ifndef GAME_CMISSIONENDMESSAGE_H
#define GAME_CMISSIONENDMESSAGE_H

#include "game/gtypes.h"
#include "game/net/cMsgQueue.h"

class cMissionEndMessage {
public:
    cMissionEndMessage(s32 army, u8 victory, u8 defeat) : mArmy(army), mVictory(victory), mDefeat(defeat) {}
    NET_MSG_DISPATCH()

  s32 mArmy;
  u8 mVictory;                                 // VictoryDance
  u8 mDefeat;                                  // DefeatLament
};

#endif
