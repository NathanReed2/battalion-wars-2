// The functions of cAsyncFile.cpp that other files call.
#ifndef GAME_CASYNCFILE_H
#define GAME_CASYNCFILE_H

#include "game/gtypes.h"

class cAsyncFile;

extern "C" {
void asyncFileReset(cAsyncFile* file);
void fileWaitPollUpdate();
void openingBannerOnReadDone(int, cAsyncFile*);
void openingBannerReadIfDue();
void openingBannerStartRead();
u8 fileSetUseDvd(int onDisc);  // returns the old value
void openingBannerSetInterval(int interval);
}

#endif
