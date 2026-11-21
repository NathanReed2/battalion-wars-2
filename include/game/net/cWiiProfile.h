// cWiiProfile / cWiiProfileList: the Wii multiplayer profile (BWiiMP.dat) and the list of profile slots.
// A profile is a DWC user-data block, a 64-entry DWC friend list, one record per friend (id, name, per-level
// statistics) and the player's own statistics and rating. The list owns three profiles in a heap block, drives the
// DWC friend callbacks and the NAND save file, and keeps the "~key=value" status string DWC shows to friends.
#ifndef GAME_NET_CWIIPROFILE_H
#define GAME_NET_CWIIPROFILE_H

#include "game/gtypes.h"
#include "game/version.h"
#include "game/net/cMpLevelStats.h"

class cNetPlatform;

// One friend of a profile
struct cWiiFriend {
  u64 mId;
  wchar_t mName[9];
  u8 mFlag;
  cMpLevelStats mStats;
  u8 pad_184[4];
};

// DWC friend list entry (DWCFriendData, 12 bytes)
struct cWiiFriendKey {
  u32 mWord[3];
};

class cWiiProfile {
public:
    static void* operator new(unsigned long, void* where) {
        return where;
    }
    cWiiProfile();
    void reset();
    int addFriend(u64 id);
    void setFriendName(int index, const wchar_t* name);
    void setFriendFlag(int index, u8 flag);
    void removeFriend(int index);
    void setLevelValue(int level, u32 value);
    void addStat(int friendIndex, int level, int category, int increment);
    u64 getId();
    u64 getFriendId(int index);
    u8 getFriendFlag(int index);
    const wchar_t* getFriendName(int index);
    u32 getLevelValue(int level);
    u16 getStat(int friendIndex, int level, int category);
    int pickLevel(int first, int last, const u8* allowed);

  u8 mUserData[0x40];                // DWC user data (profile id, GameSpy ids)
  cWiiFriendKey mFriendKey[64];
  cWiiFriend mFriend[64];
  u32 mLevelValue[30];
  cMpLevelStats mOwnStats;           // own statistics
  f32 mSkill;
  f32 mUncertainty;
  s32 mField6728;
  u8 pad_672C[0x14];
};

// The three profiles sit behind an array header
struct cWiiProfileBlock {
    static void* operator new(unsigned long, void* where) {     // cWiiProfileList::create
        return where;
    }

  u32 mCount;
  u8 pad_04[0x1C];
  cWiiProfile mProfile[3];
};

class cWiiProfileList {
public:
    cWiiProfileList();
    void create();
    void attach(cNetPlatform* net);
    void select(int index);
    void resetProfile(int index);
    void removeKey(const char* key, int quiet);
    void setValue(const char* key, const char* value);
    const char* findValue(const char* key, int index, int* length);
    int addFriend(u64 id);
#if BUILD_VERSION >= BW2_EU
    void clearFriendStatuses();                     // EU: every friend's status byte and string
#endif
    void setFriendName(int index, const wchar_t* name);
    void setFriendFlag(int index, u8 flag);
    void setLevelValue(int level, u32 value);
    void addStat(int friendIndex, int level, int category, int increment);
    void removeFriend(int index);
    void setSkill(f32 skill);
    void setUncertainty(f32 uncertainty);
    int getCurrent() const;
    u64 getId();
    u64 getFriendId(int index);
    u8 getFriendFlag(int index);
    const wchar_t* getFriendName(int index);
    u8 getFriendStatus(int index) const;
    u32 getLevelValue(int level);
    f32 getSkill();
    f32 getUncertainty();
    u8 isLoaded() const;
    u16 getStat(int friendIndex, int level, int category);
    int pickLevel(int first, int last, const u8* allowed);
    int requestWrite();
    int requestRead();
    int flush();
    void clearUserDataDirty();
    static void onUpdate(int error, int changed);     // DWC update callback
    int requestDelete();

  cNetPlatform* mpNet;               // its state is NETSTATE_UP when logged in
  s32 mCurrent;
  cWiiProfileBlock* mpProfiles;
  cWiiProfile* mpScratch;
  u8 mStatus[0x40];                  // friend status byte per friend (DWC status callback)
  char mStatusText[0x40][0x100];     // friend status strings
  char mOwnStatus[0x100];            // "~key=value~..." status string of this console
  u8 mLoaded;
  u8 mDirty;
  u8 mFlag4152;
  u8 pad_4153[5];

private:
    cWiiProfile& current() {
        return mpProfiles->mProfile[mCurrent];
    }
};

void netFormatFriendCode(u64 id, wchar_t* out);

extern cWiiProfileList gWiiProfileList;

#endif
