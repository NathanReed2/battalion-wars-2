// cMatcher: the online match maker. One global instance (gMatcher) drives DWC's matching (anybody / friends) from a
// worker thread, builds the match keys and filter string, ranks candidates (netEvaluateCandidate, cWiiProfile) and, once
// matched, hands each remote peer a receive buffer and starts the net session.
#ifndef GAME_NET_CMATCHER_H
#define GAME_NET_CMATCHER_H

#include "game/gtypes.h"
#include "game/net/os_types.h"
#include "game/net/sdk_calls.h"

// Matcher states (mState)
enum eMatcherState {
    MATCHER_IDLE = 0,           // only tested by cancel()
    MATCHER_READY = 1,          // constructed, or matched
    MATCHER_FAILED = 2,
    MATCHER_CONNECT_QUEUED = 3, // the connect job was handed to the worker thread
    MATCHER_SEARCHING = 4,
    MATCHER_TIMED_OUT = 5       // the worker did not finish its step in time
};

class cMatcher {
public:
    cMatcher();
    ~cMatcher();

    void setRecvBuffer(int index, void* buffer);
    int start(int gameType, int level, int who, int friendIndex, const u8* lockedLevels, int preferredPlayer);
    void setGameType(int value, int player);
    void setLevel(int value, int player);
    void setPreferredPlayer(int value, int player);
    int getState() const;
    int getPlayersExpected() const;
    int getGameType(int player) const;
    int getLevel(int player) const;
    int getPreferredPlayer(int player) const;
    int getChosenLevel() const;
    int getSide() const;
    int getFriendIndex() const;
    void cancel();
    void setOpponentSkill(f32 skill, f32 uncertainty);
    void updateSkill(int won);
    void chooseLevelAndSide();
    int pollConnect();
    int pump();
    void startPollThread();
    void stopPollThread();
    int connect(int who, int friendIndex);
    int queueConnectJob(u8 numEntry, const char* filter, DWCMatchedCallback matched, void* matchedParam,
                        DWCEvalPlayerCallback eval, void* evalParam);
    void addLevelKeys(int base, int count);
    int addSkillKeys();                 // cWiiProfile

  OSSemaphore mSemaphore;      // signalled by the worker after each DWC step
  OSMutex mMutex;
  u8 mStopThread;
  volatile u8 mCallbackPending;    // the matched callback ran on the worker (set under mMutex, read by pump)
  volatile u8 mCallbackSuccess;
  u8 mThreadRunning;
  void* mpRecvBuffer[1];       // indexed 0..N-2 by setRecvBuffer; entry 1 overlaps mFilter
  char mFilter[0x80];          // "VERSION_4 = 1 and <level> = 1"
    s32 mGameType[2];            // [0] = this console, [1] = the opponent; -1 = any
    s32 mLevel[2];
    s32 mPreferredPlayer[2];
    u8 mSideChosen;
    s32 mChosenLevel;
    s32 mSide;                   // this console's player index
    s32 mState;
    s32 mKeyCount;               // match keys added so far
    u8 mLockedLevels[0x1E];
    char mSkillText[0x10];
  char mUncertaintyText[0x10];
  char mStartedText[0x10];
  char mFinishedText[0x10];
  u8 pad_136[2];
  f32 mOpponentSkill;
  f32 mOpponentUncertainty;
  s32 mFriendIndex;
  s32 mError;                 // first argument of the matched callback
};

extern cMatcher gMatcher;

// DWC candidate evaluation callback and the scoring it uses
int netEvaluateCandidate(int index, void* param);
int netScoreCandidate(int theirPick, int myPick, f32 pickPenalty, f32 skill, f32 uncertainty, f32 oppSkill,
                   f32 oppUncertainty, f32 matchScale, f32 oppStarted, f32 oppFinished, f32 finishScale);

// Match key names and the CDF table
extern const char* const gMatchKeyPlayer;
extern const char* const gMatchKeySkill;
extern const char* const gMatchKeyUncertainty;
extern const char* const gMatchVersionKey[2];
extern const char* const gMatchKeyStarted;
extern const char* const gMatchKeyFinished;
extern const int gMatchKeyValue;
extern const f32 gCdfTable[401];
// Named rating constants, defined in cWiiProfile.cpp
extern const f32 kSkillTauSquared;      // the TrueSkill dynamics variance (1/12)^2, added in netUpdateRating
extern const f32 kCdfTableSize;         // entries of gCdfTable, as a float (netCdfLookup)

// Default rating of a profile (cWiiProfile::reset)
extern const f32 gDefaultSkill;
extern const f32 gDefaultUncertainty;

#endif
