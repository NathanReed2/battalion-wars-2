// The functions of cHardwarePad.cpp that other files call.
#ifndef GAME_CHARDWAREPAD_H
#define GAME_CHARDWAREPAD_H

#include "game/gtypes.h"

struct cChunkHeader;

struct cWiiRemote;
struct sVector3;
struct sWiiRemoteState;

extern "C" {
cWiiRemote* padConstructController(cWiiRemote* controller, u8 channel);
cWiiRemote* padDestructController(cWiiRemote* controller, int deleteFlag);
f32 padReadInput(void* handle, int input);
int padIsExtensionAttached(cWiiRemote*);
int padIsRemoteAttached(cWiiRemote*);
int padCreateFreelist(u32 count);
int padInitLibrary();
u32 chunkReadWordValue(int* reader);
void padApplyExtensionDeadzones(void*, sWiiRemoteState* state, int);
void padDestroyFreelist();
void padDisableDpd(void* object);
void padEnableDpd(void* object);
void padMotorsOff();
void padMotorsOffThunk();
void padResetController(cWiiRemote* controller);
void padSetMotorRequest(cWiiRemote* controller, u8 a, u8 b);
void padShutdown();
void vectorComputePlaneAngles(const sVector3* v, f32* angleXY, f32* angleYZ);
int chunkSkipBody(int* reader, cChunkHeader* header);
int controllerPoll(cWiiRemote* c);
int gameFileReadChunkHeader(int* reader, cChunkHeader* header);
int padGetHeldButtons(cWiiRemote* controller);
int padIsDpdEnabled(void* object);
void wpadDisconnectChannels1To3();
}

#endif
