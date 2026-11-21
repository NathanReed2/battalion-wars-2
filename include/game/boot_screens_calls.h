// What the boot screens (cStartupScreen) use of other units.
// Prototypes shared with startup_calls.h are the same.
#ifndef GAME_BOOT_SCREENS_CALLS_H
#define GAME_BOOT_SCREENS_CALLS_H

#include "game/gtypes.h"
#include "game/cFxString8.h"
#include "game/fxstring_calls.h"
#include "game/net/cControllerSlots.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cDiscErrorScreen.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "game/sprite_unit_calls.h"
#include "game/net/sVec2.h"
#include "game/net/sFont.h"
#include "game/net/settings_calls.h"   // videoSetWideScreen
#include "game/textureLayer.h"

class cViewer;
struct sSprite;
struct sTexture;
struct sU8Color;
struct sVec2;

extern u8 kColourByteBlack[4];                                      // the clear colour
extern s32 gDrawLayerCount;                                        // number of draw layers

#endif
