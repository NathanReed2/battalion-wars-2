// The functions of sStringTable.cpp that other files call.
#ifndef GAME_SSTRINGTABLE_H
#define GAME_SSTRINGTABLE_H

#include "game/gtypes.h"

struct sTextEntry;

struct sStringTable;

extern "C" {
void stringTableFree(sStringTable* table);
f32 textEntryGetShownSeconds(const sTextEntry* entry, s32 language);
const sTextEntry* stringTableGetEntry(sStringTable* table, u32 index);
const wchar_t* stringTableGetEntryText(sStringTable* table, u32 index);
}

#endif
