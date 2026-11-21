// The functions of cDiscErrorScreenFont.cpp that other files call.
#ifndef GAME_CDISCERRORSCREENFONT_H
#define GAME_CDISCERRORSCREENFONT_H

#include "game/gtypes.h"

class cDiscErrorScreen;

extern "C" {
void screenDrawDriveStatusPicture(cDiscErrorScreen* screen, s32 status);
void screenInitFont(cDiscErrorScreen* screen);
}

extern const char* gBuildNameString;  // the build name
extern const char* gBuildNumberString;  // the build number

extern "C" {
int discErrorScreenStartUp();
}

#endif
