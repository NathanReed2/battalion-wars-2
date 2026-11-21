// A level description: its names and resource lists; cLevelLoader
// looks one up by mission id (cGame::beginLoad, cGame::loadMission). The descriptions are the nodes of the loader's
// list (cLevelLoader::mMissions): the first word points at the next one.
#ifndef GAME_CLEVELDESCRIPTION_H
#define GAME_CLEVELDESCRIPTION_H

#include "game/gtypes.h"
#include "game/cFxString.h"
#include "game/cFxString8.h"
#include "game/cListHead.h"
#include "game/cGrowPoolList.h"
#include "game/cNamedEntry.h"
#include "game/cResourceRef.h"

class cFxString8;

extern cMemTag gGameTag;                                // the game's memory tag

// The resource lists: cGrowPoolList<cResourceRef> itself, no class of
// their own. Their element cResourceRef: empty, the nodes from the game's heap; the level and the loader make them
// inline.
template <>
inline cGrowPoolList<cResourceRef>::cGrowPoolList() : cGrowPoolListBase(0) {
    mRing.mpEnd = mRing.mpBegin = 0;
    mRing.mUsed.mpNext = 0;
    mRing.mUsed.mpPrev = 0;
    mRing.mUsed.mpOwner = 0;
    mRing.mUsed.mSize = 0;
    mRing.mFree.mpNext = 0;
    mRing.mFree.mpPrev = 0;
    mRing.mFree.mpOwner = 0;
    mRing.mFree.mSize = 0;
    mTotal = 0;
    mCount = 0;
    mpTag = &gGameTag;
    mHeapId = 1;
    // the free ring, the used ring, then the ends
    mRing.mFree.mpPrev = mRing.mFree.mpNext = &mRing.mFree;
    mRing.mUsed.mpPrev = mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mpEnd = mRing.mpBegin = &mRing.mFree;
}

// The name list of a level and its element cNamedEntry, made as the resource lists.
template <>
inline cGrowPoolList<cNamedEntry>::cGrowPoolList() : cGrowPoolListBase(0) {
    mRing.mpEnd = mRing.mpBegin = 0;
    mRing.mUsed.mpNext = 0;
    mRing.mUsed.mpPrev = 0;
    mRing.mUsed.mpOwner = 0;
    mRing.mUsed.mSize = 0;
    mRing.mFree.mpNext = 0;
    mRing.mFree.mpPrev = 0;
    mRing.mFree.mpOwner = 0;
    mRing.mFree.mSize = 0;
    mTotal = 0;
    mCount = 0;
    mpTag = &gGameTag;
    mHeapId = 1;
    mRing.mFree.mpPrev = mRing.mFree.mpNext = &mRing.mFree;
    mRing.mUsed.mpPrev = mRing.mUsed.mpNext = &mRing.mUsed;
    mRing.mpEnd = mRing.mpBegin = &mRing.mFree;
}

// Three strings of a level
struct sLevelStrings {
  cFxString8 mExportDate;
  cFxString8 mExportUser;
  cFxString8 mExportHostname;
};

struct cLevelDescription {
    cLevelDescription(int id, const cFxString& name, const cFxString8& file, s32 kind, int numPlayers, s32 physEngine);

  cLevelDescription* mpNext;
  u32 mpPrev;
  u32 mpBucketNext;
  u32 mpBucketPrev;
  cFxString mName;
  int mId;
  cFxString8 mFile;           // opens it as a file path
  cFxString8 mTerrainFileName;          // the mission's name (levelGetMissionName)
  cFxString8 mCompoundFileName;          // cLevelLoader::loadLevelFile reads it (levelGetCompoundFileName)
    // levelGetResourceList0 ... levelGetResourceList5 return their heads: six members (the constructor makes them one by one, no loop)
  cGrowPoolList<cResourceRef> mList0;
  cGrowPoolList<cResourceRef> mList1;
  cGrowPoolList<cResourceRef> mList2;
  cGrowPoolList<cResourceRef> mList3;
  cGrowPoolList<cResourceRef> mList4;
  cGrowPoolList<cResourceRef> mList5;
  cGrowPoolList<cNamedEntry> mNames;
  u8 mbMultiplayer;                 // set for a kind other than 0, 1, 2
  int mNumPlayers;
  s32 mKind;               // 0: menu, 1: front end (cGame::loadMission)
  s32 mPhysEngine;             // 2: none; cGroundVehicle::onLevelLoaded copies any other value into its mPhysEngine
  sLevelStrings mStrings;
};

extern "C" {
void levelReadFile(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList0(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList2(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList4(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList1(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList3(cLevelDescription*);
cListHead<cResourceRef>* levelGetResourceList5(cLevelDescription*);
cNamedEntry* levelFindNamedEntry(cLevelDescription*, const cFxString*);
cFxString8* levelGetCompoundFileName(cLevelDescription*);
}

#endif
