// A table of 50 entries.
// Each entry has an object (0: free), two flag words and a value.
#ifndef GAME_CUNITOBJECTTABLE_H
#define GAME_CUNITOBJECTTABLE_H

#include "game/gtypes.h"

class cUnit;
class cOrderUnit;
class cReflect;

struct sUnitObjectEntry {
  cReflect* mpObject;                 // the registered object, 0: free
  u32 mFlagsA;
  u32 mFlagsB;
  f32 mValue;
};

class cUnitObjectTable {
public:
    cUnitObjectTable(cUnit* owner);
    virtual ~cUnitObjectTable();

  cUnit* mpOwner;
  f32 mLastGatherTime;                      // the time the next housekeeping is due
  f32 mGatherInterval;                      // 0.5 after a reset
  f32 mLastUpdateTime;                      // the clock at the last update
  sUnitObjectEntry mEntries[50];
  u8 mbOverflow;                     // cleared by the constructor
};

// A search over the table: the entries of the wanted object (0: any) that share bits with both masks.
// Built inline by its callers (cCharacter, cAttackOrder, cTakeCoverOrder ...).
struct sUnitObjectSearch {
    sUnitObjectSearch(cUnitObjectTable* table, cReflect* filter, u32 maskA, u32 maskB, f32 value);
    sUnitObjectEntry* current();

  cUnitObjectTable* mpTable;
  s32 mIndex;                      // the entry found last, -1 before the first and after the last
  cReflect* mpFilter;              // 0: any object
  u32 mMaskA;
  u32 mMaskB;
  f32 mRange;                      // set by the callers (-1.0f); the search functions do not read it
};

extern "C" {
cUnitObjectTable* unitGetObjectTable(cOrderUnit* unit);
int objectTableSearchFirst(sUnitObjectSearch* search);
int objectTableSearchNext(sUnitObjectSearch* search);
}

inline sUnitObjectSearch::sUnitObjectSearch(cUnitObjectTable* table, cReflect* filter, u32 maskA, u32 maskB, f32 value)
    : mpTable(table), mIndex(-1), mpFilter(filter), mMaskA(maskA), mMaskB(maskB), mRange(value) {
    objectTableSearchFirst(this);
}

inline sUnitObjectEntry* sUnitObjectSearch::current() {
    if (mIndex > -1 && (u32)mIndex < 50) {
        return &mpTable->mEntries[mIndex];
    }
    return 0;
}

extern "C" {
void objectTableClear(cUnitObjectTable* table);
void objectTableReset(cUnitObjectTable* table);
void objectTableUpdate(cUnitObjectTable* table);
int objectTableAddFlags(cUnitObjectTable* table, cReflect* object, u32 flagsA, u32 flagsB, f32 value);
int objectTableEntryMatchesSearch(sUnitObjectSearch* search, const sUnitObjectEntry* entry);
void objectTableExpireEntries(cUnitObjectTable* table);
void objectTableGatherNearbyUnits(cUnitObjectTable* table);
}

#endif
