// Loader state of the front end: reads the pack file of a level description and the files of its resource lists,
// and keeps the state word that says which phase has run (0 idle, 1 level file read, 2 textures, 3 sounds).
#ifndef GAME_CLEVELLOADER_H
#define GAME_CLEVELLOADER_H

#include "game/cFxStringBuf.h"
#include "game/cFxString8.h"
#include "game/cMemTag.h"
#include "game/cLevelDescription.h"
#include "game/cPoolElement.h"
#include "game/cListHead.h"
#include "game/cNamedEntry.h"

class cFxString8;

struct cLevelDescription;
class cTroopAnimationStateMachine;
struct cXmlMarkupParser;

class cMissionData;
class cResourceManager;
class cResourceRef;                                                  // cResourceRef.h
class cNamedEntry;                                                   // cNamedEntry.h

// List elements are preceded by a node (sPoolNode) whose first word points at the next element's node.
template <class T>
inline T* listNext(T* item) {
    return (T*)(((sPoolNode*)item)[-1].mpNext + 1);
}

// A bucket of the loader's hash table of levels: levelBucketInit makes it empty.
struct sLevelBucket {
  sLevelBucket* mFirst;
  sLevelBucket* mLast;
};

// The loader's hash table of levels by name (levelLoaderReadLevelElements adds each level to bucket hash % 32).
struct sLevelTable {
    sLevelTable();                                      // inline in cLevelLoader: the buckets made by, as a resize to 32

  int mCount;
  u32 mUsedCount;
  u32 mFreeCount;
  u32 pad_00C;
  int mBucketCount;
  u32 pad_014;
  sLevelBucket mBuckets[32];
};

// The loader's ring of levels (cLevelDescription): the head stands in for a node and starts linked to itself.
struct sLevelRing {
    sLevelRing() {
        mpNext = this;
        mpPrev = this;
    }

  void* mpNext;
  void* mpPrev;
};

// One game type's levels.
struct sGameTypeLevels {
  u16 mCount;
  u16 mLevels[64];
};

class cLevelLoader {
public:
    cLevelLoader();                                                 // (cGame::init makes it)
    int classify(const cFxStringBuf& name);
    void enterMode2();
    void enterMode1();
    void reset();
    void loadLevelFile(cLevelDescription* level, void* buffer);          // buffer unused (cGame passes its loading screen)
    void startSound(cLevelDescription* level);
    void loadPhase2(cLevelDescription* level, void* buffer);
    void loadPhase3(cLevelDescription* level, void* buffer);
    void loadList(cListHead<cResourceRef>* list, const cMemTag* tag, void* buffer);
    void loadItem(const cResourceRef* item, const cMemTag* tag, void* buffer);
    void select(const cFxString* key);

  int mState;
  u32 pad_004;
  sLevelTable mLevels;
  u8 pad_120[0x100];                              // the constructor leaves it
  sLevelRing mMissions;                              // a circular list of cLevelDescription whose head stands in for a node
  sGameTypeLevels mGameTypes[8];                     // per game type
    // resource lists; cGame::loadMission sums their getUsed(); six members (the constructor makes them one by one, no loop)
  cGrowPoolList<cResourceRef> mList0;
  cGrowPoolList<cResourceRef> mList1;
  cGrowPoolList<cResourceRef> mList2;
  cGrowPoolList<cResourceRef> mList3;
  cGrowPoolList<cResourceRef> mList4;
  cGrowPoolList<cResourceRef> mList5;
  cGrowPoolList<cNamedEntry> mEntries;                             // the languages: key and string file (the constructor)
  cResourceManager* mpResources;             // levelLoaderCreateGameDataAndResources creates it
  cMissionData* mpSound;                             // cGame::loadMission copies it
  cNamedEntry mLanguage;                             // the selected language (select copies the entry's key and file)
  cStringTemp mSelected;
  u8 pad_7F4[4];
};

extern "C" {
void* levelGetFile(void* object);  // the mission's file name (a cFxString8)
void animEnterCharge(cTroopAnimationStateMachine* c);
void animEnterCombatDive(cTroopAnimationStateMachine* c);
void animEnterIdle(cTroopAnimationStateMachine* c);
void animEnterIdleB(cTroopAnimationStateMachine* c);
void animEnterStop(cTroopAnimationStateMachine* c);
void animEnterTurnOnSpot(cTroopAnimationStateMachine* c);
void animEnterVictory(cTroopAnimationStateMachine* c);
void animEnterWalk(cTroopAnimationStateMachine* c);
void animSetMoveSpeedAndHeading(cTroopAnimationStateMachine* c, f32 speed, f32 heading);
void animEnterStandingClip(cTroopAnimationStateMachine* c);
void levelParseFile(cLevelDescription* level);
void levelReadChildren(cLevelDescription* level, cXmlMarkupParser* parser);
void levelReadCompoundFileName(cLevelDescription* level, cXmlMarkupParser* parser);
void levelReadElementsUntilEnd(cLevelDescription* level, cXmlMarkupParser* parser);
void levelReadMissionName(cLevelDescription* level, cXmlMarkupParser* parser);
void levelReadNameList(cLevelDescription* level, cXmlMarkupParser* parser);
void levelReadResourceList(cLevelDescription* level, cXmlMarkupParser* parser, cGrowPoolList<cResourceRef>* list);
void levelReadResourceListPair(cLevelDescription* level, cXmlMarkupParser* parser, cGrowPoolList<cResourceRef>* first, cGrowPoolList<cResourceRef>* second);
void levelReadTextElements(cLevelDescription* level, cXmlMarkupParser* parser);
const cFxString8& levelGetMissionName(void* mission);
}

#endif
