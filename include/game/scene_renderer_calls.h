// Functions and data of other files that the scene renderer (cSceneRenderer) uses.
#ifndef GAME_SCENE_RENDERER_CALLS_H
#define GAME_SCENE_RENDERER_CALLS_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/cWorld.h"
#include "game/net/sVec2.h"
#include "game/gamefile_calls.h"
#include "game/sSprite.h"          // the sprite object that the splash is drawn through
#include "game/sprite_unit_calls.h"
#include "game/engine_unit_calls.h"
struct sU8Color;
#include "game/engine_core_calls.h"
#include "game/cRenderParams.h"
#include "game/net/cMissionData.h"

class cRenderParams;
class cViewer;
class cFrustum;
class cRenderTarget;
class cScreenCopyTarget;
class cPlayerControllers;
class cHUD;
struct sTexture;
struct sStringTable;

struct sTextEntry;

extern "C" {
void viewGetSphereScreenRect(cViewer* view, const sVector4* sphere, f32* out);
void textureCacheAramSetArena(u32 mode, u32 size);
}

#endif
