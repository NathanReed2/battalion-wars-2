// What the tagged effect list and the camera fade (cCameraFade) use of other files.
#ifndef GAME_CAMERA_FADE_CALLS_H
#define GAME_CAMERA_FADE_CALLS_H

#include "game/gtypes.h"
#include "game/cObjectId.h"
#include "game/msl_math_calls.h"
#include "game/net/sVec2.h"
#include "game/engine_core_calls.h"

class cHUD;
class cLevelSettings;
class cObjectHeader;
class cReflectionManager;
class cTaggedEffect;
class cWorld;
struct cModelNode;
struct sU8Color;

extern cObjectId gCurrentCameraIds[2];                       // the current camera of each player; [0] is the main camera's object id
extern cLevelSettings* gLevelSettings;                    // the current level settings
extern s32 gDrawLayerCount;                                // number of draw layers

#endif
