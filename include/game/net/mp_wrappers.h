// The script wrappers that other network code calls (matcher and profile list access).
#ifndef GAME_NET_MP_WRAPPERS_H
#define GAME_NET_MP_WRAPPERS_H

#include "game/gtypes.h"

class cNetPlatform;

void mpFormatFriendKey(s64 friendCode, void* text);
int mpGetPlayersExpected();
int mpGetGameType(int player);
int mpGetLevel(int player);
int mpGetPreferredPlayer(int player);
int mpGetChosenLevel();
int mpGetSide();
int mpGetFriendIndex();
int mpGetLevelValue(int level);
f32 mpGetSkill();
f32 mpGetSkillUncertainty();
u16 mpGetStatistic(int profile, int level, int category);
f32 mpDefaultSkill();
f32 mpDefaultSkillUncertainty();
void mpCreateProfileList();
void mpSetRecvBuffer(int index, void* buffer);
void mpSetGameType(int value, int player);
void mpSetLevel(int value, int player);
void mpSetPreferredPlayer(int value, int player);
void mpChooseLevelAndSide();
void mpAttachProfileList(cNetPlatform* platform);
void mpSetCurrentProfile(int profile);
void mpSetProfileLevelValue(int arg0, int arg1);
void mpUpdateStatistics(int arg0, int arg1, int arg2, int arg3);
int mpPickLevel(u32 low, u32 high, const u8* locked);
void mpSetSkill(f32 skill);
void mpSetSkillUncertainty(f32 uncertainty);

#endif
