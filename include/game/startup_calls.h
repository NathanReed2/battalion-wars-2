// What the cursor state uses of other files.
#ifndef GAME_STARTUP_CALLS_H
#define GAME_STARTUP_CALLS_H

#include "game/gtypes.h"
#include "game/cPage.h"
#include "game/net/cHUDUnitSelector.h"

class cHUD;
class cPageSource;
class cUnit;
class cHUDUnitMarkerGroup;
class cPageManager;
class cUnitTypePageSource;
class cHUDWidgetItem;
struct sVector4;

extern "C" {
// the other files
int unitIsActive(cUnit*);
int unitIsCommandable(cUnit*);
void flash__12cHUDReticuleFv(void*);
}

#endif
