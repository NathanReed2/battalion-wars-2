// Game data kept at boot: two tables loaded from "data/strings",
// then per-side counters (7 sides) with a current and a previous value each.
#ifndef GAME_CMISSIONDATA_H
#define GAME_CMISSIONDATA_H

#include "game/gtypes.h"

class cReflect;
class cNetObject;

// A table of 0x38-byte entries.
struct sStringTable {
    sStringTable();
    ~sStringTable();

  void* mpEntries;
  u32 mCount;
  u32 mFlag;
};

struct sScoreSlot {
  s32 mCur[4];
  s32 mPrev[4];
};

struct sKillCounts {
  s32 mCur[2];
  s32 mPrev[2];
};

struct sKillSlot {
  sKillCounts mType[4];
};

// One entry of a string table (0x38 bytes): the text is a wide string; the other fields are unread here.
struct sTextEntry {
    sTextEntry() : mpVoiceBank(0), mpVoiceFile(0), mpSampleName(0), mpText(0) {}
  u32 mIconIndex;
  u32 mColour;
  const char* mpVoiceBank;                 // the voice-over: hudMessageBoxStartVoiceOver plays it
  const char* mpVoiceFile;                 // with ".adp" appended
  u32 mpSampleName;
  u32 mSampleId;
  f32 mDurationEnglish;
  u32 mCategory;
  const wchar_t* mpText;
  f32 mDurationFrench;
  f32 mDurationGerman;
  f32 mDurationItalian;
  f32 mDurationSpanish;
  f32 mDurationJapanese;
};

class cMissionData {
public:
    cMissionData();
    ~cMissionData();
    void clear();
    void load(const char* nameA, const char* nameB);
    int classify(cReflect* entity);              // (unit class 0-3, 4 = other)
    void revert(bool clearFlag);
    void transfer(cNetObject* entity, int newOwner);
    int bonus(int side, int otherSide);
    int captureBonus(cNetObject* entity, cNetObject* other);  // other unused
    int kill(cNetObject* victim, cReflect* killer);
    void add(cNetObject* entity);
    void summarize();
    void accumulate();
    void publish();
    void snapshot();
    u32 getTextCount() const;
    const wchar_t* getText(u32 index);
    const sTextEntry* getTextAux(u32 index);
    void setEnabled(u8 index, s32 value);
    s32 sumA0() const;                                  // (sides: A = enabled 1, B = enabled 2; field = mCur index)
    s32 sumA1() const;
    s32 sumB0() const;
    s32 sumB1() const;
    s32 sumA2() const;
    s32 sumA3() const;
    s32 sumB2() const;
    s32 sumB3() const;

  sStringTable mTableA;
  sStringTable mTableB;
  sScoreSlot mScores[7];                  // [0] points, [1] points last event, [2] value, [3] value last event
  sKillSlot mKills[7];
  s32 mEnabled[7];                        // 1 side A, 2 side B
  u8 mbCaptureBonusAwarded;
  u8 mbScoreLocked;                             // set by SetNetworkMissionComplete
};

extern cMissionData* gMissionData;                         // defined in cGame

extern "C" {
int stringTableLoad(sStringTable*, const char*, const char*, u32);   // nonzero when done
}

#endif
