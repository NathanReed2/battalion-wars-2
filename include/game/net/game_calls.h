// Functions of other systems that cGame calls.
#ifndef GAME_NET_GAME_CALLS_H
#define GAME_NET_GAME_CALLS_H

#include "game/gtypes.h"
#include "game/cFxString.h"
#include "game/cFxStringRep.h"
#include "game/cFxStringPool.h"
#include "game/net/cScreenImage.h"
#include "game/gamefile_calls.h"
#include "revolution/NAND.h"
#include "revolution/TPL.h"
#include "revolution/VI.h"
#include <string.h>
#include "game/net/settings_calls.h"
#include "game/net/sRefHandle.h"
#include "game/net/net_calls.h"
#include "game/net/cGame.h"
#include "game/cPhysicsGlobalParamSet.h"
#include "game/net/sColour.h"
#include "game/cObjectiveMarker.h"
class cObjectiveMarker;
class cHUD;
#include "game/gameLoop_calls.h"         // the frame driver's functions and poolsDeleteAll, controlsStopRumble
#include "game/sprite_unit_calls.h"
#include "game/sHeapArena.h"
#include "game/net/gcnConsoleReset.h"
#include "game/cFreelist.h"

struct cWiiRemote;
struct cStringTemp;                                                                 // cStringTemp.h
class cFxString8;

class cReflectionManager;

extern "C" {
void __dt__9cFxStringFv(sRefHandle* string, int flags);                          // cFxString destructor
// cPageManager's members
void* __ct__12cPageManagerFv(void* object);
void shutdown__12cPageManagerFv(void* object);
void unitResetArmyTables();
void explosionCreateGlobalState();
void* __ct__18cPlayerControllersFv(void* object);
void controllersConfigure(cPlayerControllers* players, int arg);
void controllersInitWidgetSprites(cPlayerControllers* players);
void controllersResetForMission(cPlayerControllers* players);
void controllersDestroy(cPlayerControllers* players);
void controlsRefresh(void* object);
void actionHeapShutdown();
void actionHeapInit(u32 bytes);
void unitGroupItemCreateHeap(void* object);
void unitGroupItemDestroyHeap(void* object);
void* __ct__17cOrderLinkManagerFv(void* object);              // cOrderLinkManager's constructor
void levelLoaderCreateGameDataAndResources(void* object);
void levelLoaderSelect(void* object, cStringTemp* name);
int hudIsListComponentActive(void* controller);
void sizeClassPoolReset(void* object);        // cSizeClassPool::reset
int strnicmp(const char* a, const char* b, int length);
void textureCacheAramSetArena(u32 base, u32 size);                  // two arguments as cSceneRenderer passes them (a stub)
void textureCacheAramReleaseArena();
void aramInit(u32 a, u32 b, int c, int d, int e);
const char* getResMapSuffix();
}

#endif
