// Functions of other systems that the net object table calls.
#ifndef GAME_NET_NET6_CALLS_H
#define GAME_NET_NET6_CALLS_H

#include "game/cObject.h"
#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/net/sNetTime.h"
#include "game/net/cMissionData.h"
#include "game/net/cSaveData.h"
#include "game/sScriptManagerHolder.h"

struct lua_State;
class cNetObject;
class cUnitCarrier;
class cUnit;
struct sReviveSpot;
class cNetTypeSlot;
class cReflect;
class cReflectionManager;
class cClassDescriptor;
struct cObjectId;
struct sNetVec4;
struct sNetTargetRef;
class cNetMessageDispatcher;
class cNetGame;
class cNetLobby;

extern u8 gMissionComplete;                                             // set when the local player's entry arrived
extern u8 gMissionWon[4];                                          // per-player won flag

class cGame;

bool setNetVariable(lua_State* L, int player, const char* name, bool value);
bool setNetVariable(lua_State* L, int player, const char* name, f64 value);

extern "C" {
u8 pickupGetNetIndex(const void* unit);                                // a byte of a unit object (the id pickupOnRemoteTaken looks up)
int objectGetArmyPlayerId(cNetObject* object);
void unitReviveAtSpot(cNetObject* object, const f32* block);
sNetTargetRef* unitGetActions(cNetObject* object);
void unitSpawnAtSpot(cNetObject* object, const sNetVec4* block, const char* function);
int unitSpawnInCarrier(cNetObject* object, cNetObject* other, const char* function);
void unitTransferPlayer(cNetObject* self, cNetObject* object, int a, int b, int c);
unsigned long strlen(const char* s);
char* strncpy(char* dest, const char* src, unsigned long count);
void* memset(void* dest, int value, unsigned long count);
}

#endif
