// One save profile (0x1C0 bytes): header, 24 records, an options block, two words and a wide name.
#ifndef GAME_CSAVEPROFILE_H
#define GAME_CSAVEPROFILE_H

#include "game/gtypes.h"
#include "game/net/cMissionStats.h"
#include "game/net/cGameOptions.h"

class cSaveProfile {
public:
    void reset();
    void init(bool apply);
    void setName(const wchar_t* name);
    cMissionStats* record(u8 index) { return (int)index < 24 ? &mRecords[index] : 0; }

  u8 mMap;              // map of the last level started
  u8 mLevelsDone;                  // the levels done
  f32 mTime;
  u32 mMissionsAttempted;                 // bit per map finished; attempted or done
  u32 mMissionsCompleted;                 // bit n: level n completed
  u32 mFMVOutSeen;                // bit n: level n's closing movie seen
  cMissionStats mRecords[24];
  cGameOptions mOptions;
  u32 mUnlockFlags;               // the unlock flags
  u32 mUnlockSeenFlags;               // the unlock flags seen
    wchar_t mName[9];
    u8 pad_1BE[2];
};

#endif
