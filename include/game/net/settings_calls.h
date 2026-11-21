// Calls from the save-data and options code into other systems.
#ifndef GAME_NET_SETTINGS_CALLS_H
#define GAME_NET_SETTINGS_CALLS_H

#include "game/gtypes.h"
#include "game/net/cMissionData.h"
#include "game/net/cGameScript.h"
#include "game/cProbeHit.h"
#include "game/cReflectionManager.h"
#include "game/cGroundProbe.h"
#include "game/cWorldObject.h"
#include "game/cWorld.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cLevelSettingsView.h"
#include "game/net/cGame.h"
#include "game/net/cScreenImage.h"
#include "game/net/cNetObject.h"
#include "game/net/relation_calls.h"      // unitOwnersAreHostile, unitOwnersAreAllied, unitOwnersAreAlliedCopy, padIsDevType3
#include "revolution/SC.h"
#include "game/sprite_unit_calls.h"
#include "game/net/sVec2.h"
struct sU8Color;

struct sTextEntry;

extern "C" {
void* memset(void* dst, int value, unsigned long size);
struct sSprite;
int unitIsCommandedByLocalPlayer(cPlayerControllers* root, cNetObject* entity);
int worldQueryTrees(cWorld* world, void* query, int mask, bool (*callback)(void* hit, void* user), void* user, int flags);
}

#endif
