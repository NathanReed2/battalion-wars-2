// The functions of cFileMount.cpp that other files call.
#ifndef GAME_CFILEMOUNT_H
#define GAME_CFILEMOUNT_H

#include "game/gtypes.h"

class cFileDevice;
class cFileMount;
class cFilePath;
struct cStringTemp;

extern "C" {
cFileMount* fileMountFind(const cStringTemp& name);
cStringTemp fileMountGetName(const cFileMount* mount);
int fileMountAdd(cFileMount* mount, const cStringTemp& name, cFileDevice* device, const cFilePath& root, int flag);
void fileMountRemove(cFileMount* mount);
}

#endif
