// The functions of mpScript.cpp that other files call.
#ifndef GAME_MPSCRIPT_H
#define GAME_MPSCRIPT_H

#include "game/gtypes.h"

void mpSetOpponentSkill(f32 skill, f32 uncertainty);

const char* mpGetFriendStatusTag(const char* key, int index, int* length);
const wchar_t* mpGetFriendName(int index);
f32 mpGetSkill();
f32 mpGetSkillUncertainty();
int mpAddFriend(s64 friendCode);
int mpGetCurrentProfile();  // the current MP profile
int mpGetFriendIndex();
int mpGetMatchState();  // CheckMatchMaking
int mpIsOkToChangeFriends();
int mpRequestCreate();
int mpRequestDelete();
int mpRequestLoad();
int mpRequestSave();
int mpStartMatch(int gameType, int level, int who, int friendIndex, const u8* lockedLevels, int preferredPlayer);
s64 mpGetFriendCode(int index);
s64 mpGetOwnFriendCode();
u16 mpGetStatistic(int profile, int level, int category);  // GetMPStatistics
u8 mpGetFriendRank(int index);
u8 mpGetFriendStatusCode(int index);
u8 mpGetOwnRank();
// the Wii profiles, friends and matchmaking
u8 rankFromDiff(int diff);  // GetRankFromDiff
void mpCancelMatch();  // StopMatchMaking
void mpClearProfile(int profile);
void mpDeleteFriend(int index);
void mpDontSave();
void mpFormatFriendKey(s64 friendCode, void* text);  // a friend key as text
void mpRemoveOwnStatusTag(const char* key);
void mpRestoreProfileFromUndoBuffer();
void mpSaveProfileToUndoBuffer();
void mpSetCurrentProfile(int profile);
void mpSetFriendName(int index, const wchar_t* name);
void mpSetFriendRank(int index, u8 rank);
void mpSetOwnStatusTag(const char* key, const char* value);
void mpSetPreferredPlayer(int value, int player);
void mpUpdateSkill(int won);
void mpUpdateStatistics(int arg0, int arg1, int arg2, int arg3);

#endif
