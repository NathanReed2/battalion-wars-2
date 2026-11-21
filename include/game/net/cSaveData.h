// Save-data and mission-state object: word 0 is the mission
// status (low 28 bits, GetMissionStatus) with the net role in the top nibble (2 host, 1 client); the save file "BWii.dat" is
// kept as a 0x544-byte image in mpFile (three profiles).
#ifndef GAME_CSAVEDATA_H
#define GAME_CSAVEDATA_H

#include "game/gtypes.h"
#include "game/net/cMissionStats.h"
#include "game/net/cGameOptions.h"
#include "game/net/cSaveFile.h"
#include "game/net/cMissionResults.h"

class cSaveData {
public:
    cSaveData();
    ~cSaveData();
    void initFile();
    bool prepare();
    int fileCmd2();
    int fileCmd1();
    int fileCmd3();
    int fileCmd4();
    void setRecord(u8 index);                   // (records after the first also add mTimeStep to the profile time)
    void getRecord(u8 index);
    int totalCount();

    union {
        s32 mStatus;                 // signed
        struct {
            u32 roleSpare : 2;
            u32 isHost : 1;    // setupRoles: set for AID 0
            u32 isClient : 1;  // setupRoles: set otherwise
            u32 mission : 28;
        } mBits;
    };
  u8 mCurrentProfile;
  cMissionStats mCursor;            // record being edited
  f32 mTimeStep;                   // added to the profile time by setRecord
  cGameOptions mOptions;
  cSaveFile* mpFile;
  u8 pad_30[4];
  u16 mReasonForDefeat;                      // GetReasonForDefeat
  u32 mMPUnlockStatus;                      // UpdateMPUnlockStatus
  u32 mLastRank;                      // the online rank last seen
  u8 mbRankIncreased;                       // the rank increased
  u8 mbRankDecreased;                       // the rank decreased
  bool mbWANMode;                     // SetWANMode / GetWANMode
  u8 mHighestMissionAttempted;                       // the last mission attempted
  int mCardStatus;                 // SCCheckStatus, -1 on error
  s8 mCheckpointNum;                       // SaveCheckpoint / GetCheckpointNum
  u8 mbGameSaveValid;                       // SetGameSaveValid(false, v)
  u8 mbCheckpointSaveValid;                       // SetGameSaveValid(true, v)
  u8 pad_4B;
  cMissionResults mMissionResults;
    u32 mGeneralPurposeFlags;                      // the general purpose flags
};

extern cSaveData gSaveData;

extern "C" {
void controlsReapplyTransferFlag();
void controlsSetTransferFlag(u8 value);
}

#endif
