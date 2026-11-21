// A table of named lists: a string and a grow pool list of elements that hold a string each.
#ifndef GAME_CMUSICPLAYLIST_H
#define GAME_CMUSICPLAYLIST_H

#include "game/cGrowPoolList.h"
#include "game/cFxStringBuf.h"
#include "game/cMemTag.h"
#include "game/cStreamLists.h"

class cFxStringBuf;

extern cMemTag gGameTag;
extern cMemTag gResourceTag;

// The name lists the table points into (all lists are walked backwards through the ring; their elements start with the
// polymorphic header, then a name).
class cNameList : public cGrowPoolListBase {
public:
    virtual void* alloc(int size);
    virtual void free(void* element);
    virtual void forEach(cPoolVisitor* visitor);
    virtual u32 getUsed();
    virtual u32 getFree();
    virtual void deleteAll();
    virtual u32 getElementSize();
    virtual void push(void* element);
    virtual void remove(void* element);
    virtual void swapAdjacent(void* first, void* second);
    virtual void sort();
};

struct cNameCursorList;

struct cNameEntry : cPoolItem {                 // element of a set's own list
  cFxStringBuf mName;
  cNameCursorList* mpNames;
};

struct cNameChoice : cPoolItem {                // element of a choice list
  cNameEntry* mpEntry;
};

class cChoiceList : public cNameList {};        // a list of cNameChoice

struct cNameRule : cPoolItem {                  // element of a set's rule lists: a name and the choices that follow it
  cFxStringBuf mName;
  cChoiceList mChoices;
};

struct cNameString : cPoolItem {                // element of a cursor list
  cFxStringBuf mName;
};

struct cNameCursorList : cNameList {            // walks its names from the last to the first
  cNameString* mpCursor;
};

struct cNameSet : cNameList {                   // a list of cNameEntry with two rule lists and the entry in use
  cNameList mAfterRules;           // searched by the name of the entry in use
  cNameList mStartRules;           // searched by a name given from outside
    u32 mFieldB4;
    cNameEntry* mpCurrent;
};

class cMusicPlaylistSetItem : public cPoolItem {
public:
    virtual ~cMusicPlaylistSetItem();
    static void operator delete(void* element) {
        ((cGrowPoolListBase*)sPoolRing::nodeOf(element)->mpOwner)->free(element);
    }

  cFxStringBuf mName;
  cNameSet* mpSet;
};

class cMusicPlaylistSetList : public cGrowPoolList<cMusicPlaylistSetItem> {
public:
    cMusicPlaylistSetList() {
        mRing.mpBegin = 0;
        mRing.mpEnd = 0;
        poolNodeClear(&mRing.mUsed);
        poolNodeClear(&mRing.mFree);
        mTotal = 0;
        mCount = 0;
        mpTag = &gResourceTag;
        mHeapId = 0;
        mRing.mFree.mpNext = &mRing.mFree;
        mRing.mFree.mpPrev = &mRing.mFree;
        mRing.mUsed.mpNext = &mRing.mUsed;
        mRing.mUsed.mpPrev = &mRing.mUsed;
        mRing.mpBegin = &mRing.mFree;
        mRing.mpEnd = &mRing.mFree;
    }
    virtual void sort();
};

class cMusicPlaylist {
public:
    cMusicPlaylist();
    virtual ~cMusicPlaylist();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gGameTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  cMusicPlaylistSetItem* mField4;
  cMusicPlaylistSetItem* mField8;
  cFxStringBuf mName;
  u8 mField10;
  u8 mField11;
  cMusicPlaylistSetList mList;
};

extern "C" {
cFxStringBuf nameEntryGetName(cNameEntry* entry);
cFxStringBuf nameRuleGetName(cNameRule* rule);
cFxStringBuf* nameEntryStepBack(cNameEntry* entry);
cFxStringBuf* nameItemNextName(cMusicPlaylistSetItem* item);
cFxStringBuf* nameItemStartSet(cMusicPlaylistSetItem* item, cFxStringBuf name);
cFxStringBuf* nameListStepBack(cNameCursorList* list);
cFxStringBuf* nameSetNextName(cNameSet* set);
cFxStringBuf* nameSetStartAtRule(cNameSet* set, cFxStringBuf name);
cNameEntry* nameChoiceListPickRandom(cChoiceList* choices);
cNameEntry* nameRulePickRandomEntry(cNameRule* rule);
cNameEntry* nameSetGetLastEntry(cNameSet* set);
cNameRule* nameSetFindRule(cNameSet* set, cFxStringBuf name, cNameList* rules);
void streamPlayerSetNameTableCallback();
void nameTablePlayNext(cMusicPlaylist* table);
}

#endif
