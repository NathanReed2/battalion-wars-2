// One player's lobby entry (0x54 bytes): what the other console shows for it. Copied field by field,
// never as a block. Also the payload of the player-info message cNetLobbyPlayerInfoMessage.
#ifndef GAME_NET_SNETPLAYERINFO_H
#define GAME_NET_SNETPLAYERINFO_H

#include "game/gtypes.h"

extern "C" void wideStrncpy(wchar_t* dst, const wchar_t* src, u32 count);

struct sNetPlayerInfo {
    sNetPlayerInfo()
        : mValid(0), mSkill(0.0f), mUncertainty(1.0f) {
        mFinishedLevels0To9 = 0;
        mUnfinishedLevels0To9 = 0;
        mFinishedLevels10To19 = 0;
        mUnfinishedLevels10To19 = 0;
        mStat5Levels20To29 = 0;
        mFinishedLevels20To29 = 0;
        mName[0] = 0;
    }
    void operator=(const sNetPlayerInfo& other) {
        wideStrncpy(mName, other.mName, 24);
        mName[23] = 0;
        mValid = other.mValid;
        mSkill = other.mSkill;
        mUncertainty = other.mUncertainty;
        mFinishedLevels0To9 = other.mFinishedLevels0To9;
        mUnfinishedLevels0To9 = other.mUnfinishedLevels0To9;
        mFinishedLevels10To19 = other.mFinishedLevels10To19;
        mUnfinishedLevels10To19 = other.mUnfinishedLevels10To19;
        mStat5Levels20To29 = other.mStat5Levels20To29;
        mFinishedLevels20To29 = other.mFinishedLevels20To29;
    }

  u8 mValid;                   // set to 1 by cNetGame::sendProfile
  wchar_t mName[24];           // UTF-16 profile name
  f32 mSkill;                  // mpGetSkill
  f32 mUncertainty;            // mpGetSkillUncertainty
  u32 mFinishedLevels0To9;                  // sums of the statistics over unit classes 0-9 (cNetGame::sendProfile)
  u32 mUnfinishedLevels0To9;
  u32 mFinishedLevels10To19;                  // classes 10-19
  u32 mUnfinishedLevels10To19;
  u32 mStat5Levels20To29;                  // classes 20-29
  u32 mFinishedLevels20To29;
};

#endif
