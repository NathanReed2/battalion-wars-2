// What the render pass and the object lists use of other files.
#ifndef GAME_RENDERPASS_CALLS_H
#define GAME_RENDERPASS_CALLS_H

#include "game/gtypes.h"
#include "game/sGraphicsState.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "game/net/cGameLoop.h"
#include <string.h>

class cUnit;
class cWorld;
class cViewer;
class cRenderParams;
class cHUD;

extern cRenderParams* gRenderParams;             // the render parameters in force
extern int gCurrentMemoryFrame;                        // 1 or 2 while a level is being set up

#endif
