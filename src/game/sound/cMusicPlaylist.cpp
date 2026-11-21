// The name table (cMusicPlaylist) and its name lists.
#include "game/cMusicPlaylist.h"
#include "game/cPoolSort.h"
#include "game/engine_core_calls.h"
#include "game/gameLoop_calls.h"
#include "game/cStreamPlayer.h"

int operator==(const cFxStringBuf& a, const cFxStringBuf& b);

extern "C" {
void fxStringNarrow(const cFxStringBuf* text, char* out, int size);
}

extern cStreamPlayer* gStreamPlayer;             // the stream player (cStreamPlayer)

cMusicPlaylist::cMusicPlaylist() : mField4(0), mField8(0), mName(), mField10(0), mField11(0) {
}

extern "C" void streamPlayerSetNameTableCallback() {
    streamPlayerSetStereoBCallback(gStreamPlayer, nameTableAdvanceGlobal);
}

extern "C" cFxStringBuf nameItemGetName(cMusicPlaylistSetItem* item) {
    return item->mName;
}

template u32 cGrowPoolList<cMusicPlaylistSetItem>::getUsed();

void nameTablePlayNext(cMusicPlaylist* table) {
    cMusicPlaylistSetItem* item = table->mField4;
    cFxStringBuf* name = 0;
    if (item) {
        name = nameItemNextName(item);
    }
    if (name == 0) {
        if (table->mField8) {
            if (item) {
                name = nameItemStartSet(table->mField8, nameItemGetName(item));
            }
            table->mField4 = table->mField8;
            table->mField8 = 0;
        } else {
            table->mField4 = 0;
        }
    }
    if (name) {
        char text[256];
        fxStringNarrow(name, text, 255);
        streamPlayerPlayStereoB(gStreamPlayer, table->mName, *name);
    }
}

template class cGrowPoolList<cMusicPlaylistSetItem>;

// the list's sort, the key function that emits the vtable (cPoolSort.h's SORT_BY_KEY under the size flags:
// a rolled bucket clear, mMin stored first)
void cMusicPlaylistSetList::sort() {
    SORT_BY_KEY(cMusicPlaylistSetItem, this);
}

cMusicPlaylist::~cMusicPlaylist() {}

cFxStringBuf* nameListStepBack(cNameCursorList* list) {
    if (list->mpCursor == list->mRing.mpBegin) {
        list->mpCursor = (cNameString*)list->mRing.mpEnd;
        return 0;
    }
    list->mpCursor = (cNameString*)(sPoolRing::nodeOf(list->mpCursor)->mpPrev + 1);
    return &list->mpCursor->mName;
}

cFxStringBuf nameEntryGetName(cNameEntry* entry) {
    return entry->mName;
}

cNameEntry* nameSetGetLastEntry(cNameSet* set) {
    return (cNameEntry*)(sPoolRing::nodeOf(set->mRing.mpEnd)->mpPrev + 1);
}

cNameRule* nameSetFindRule(cNameSet* set, cFxStringBuf name, cNameList* rules) {
    cNameRule* rule = (cNameRule*)rules->mRing.mpBegin;
    int found = 0;
    cNameRule* result = 0;
    for (; rule != rules->mRing.mpEnd && !found; rule = (cNameRule*)(sPoolRing::nodeOf(rule)->mpNext + 1)) {
        if (nameRuleGetName(rule) == name) {
            found = 1;
            result = rule;
        }
    }
    return result;
}

cFxStringBuf nameRuleGetName(cNameRule* rule) {
    return rule->mName;
}

cFxStringBuf* nameSetStartAtRule(cNameSet* set, cFxStringBuf name) {
    cNameRule* rule = nameSetFindRule(set, name, &set->mStartRules);
    if (rule == 0) {
        set->mpCurrent = nameSetGetLastEntry(set);
    } else {
        set->mpCurrent = nameRulePickRandomEntry(rule);
    }
    return set->mpCurrent ? nameEntryStepBack(set->mpCurrent) : 0;
}

cFxStringBuf* nameSetNextName(cNameSet* set) {
    if (set->mpCurrent) {
        cFxStringBuf* next = nameEntryStepBack(set->mpCurrent);
        if (next) {
            return next;
        }
        cNameRule* rule = nameSetFindRule(set, nameEntryGetName(set->mpCurrent), &set->mAfterRules);
        if (rule) {
            set->mpCurrent = nameRulePickRandomEntry(rule);
        } else {
            set->mpCurrent = 0;
        }
        if (set->mpCurrent) {
            return nameEntryStepBack(set->mpCurrent);
        }
    }
    return 0;
}

cFxStringBuf* nameEntryStepBack(cNameEntry* entry) {
    return entry->mpNames ? nameListStepBack(entry->mpNames) : 0;
}

cNameEntry* nameChoiceListPickRandom(cChoiceList* choices) {
    u32 count = choices->getUsed();
    u32 pick;
    if (count != 1) {
        gRandomSeed = gRandomSeed * 1664525 + 1013904223;
        pick = (gRandomSeed >> 4) % count + 1;
    } else {
        pick = 1;
    }
    cNameChoice* choice = (cNameChoice*)choices->mRing.mpEnd;
    // the ring's start is read on every pass
    while (choice != ((volatile sPoolRing*)&choices->mRing)->mpBegin && pick != 0) {
        choice = (cNameChoice*)(sPoolRing::nodeOf(choice)->mpPrev + 1);
        pick--;
    }
    return choice->mpEntry;
}

cFxStringBuf* nameItemStartSet(cMusicPlaylistSetItem* item, cFxStringBuf name) {
    if (item->mpSet) {
        return nameSetStartAtRule(item->mpSet, name);
    }
    return 0;
}

cFxStringBuf* nameItemNextName(cMusicPlaylistSetItem* item) {
    return item->mpSet ? nameSetNextName(item->mpSet) : 0;
}

cNameEntry* nameRulePickRandomEntry(cNameRule* rule) {
    return nameChoiceListPickRandom(&rule->mChoices);
}
