// The functions of cViewControls.cpp that other files call.
#ifndef GAME_CVIEWCONTROLS_H
#define GAME_CVIEWCONTROLS_H

#include "game/gtypes.h"

struct cWiiRemote;

struct cPlayerInput;

extern "C" {
void controlsStopRumble(void* object, int id);
void viewStartRumble(cPlayerInput* view, int startStrength, int endStrength, f32 time, f32 duration, int id);  // starts a rumble
void controlsClearOutputs(void* object);
void controlsClearRumbleSlot(cPlayerInput* view, u8 index);
void controlsResetFilters(cPlayerInput* view);
void* viewDestruct(void* view, int flag);
void viewUpdateRumble(cPlayerInput* view, f32 time);
int controlsSetMode(void* object, int mode);
int padIsRumbleEnabled();
void controlsPoolCreate();
void controlsPoolDestroy();
void* viewSetup(void* object, cWiiRemote* controller, s32 mode);
}

#endif
