// sHeapArena: only the virtual cGame calls
#ifndef GAME_CFREELISTLOG_H
#define GAME_CFREELISTLOG_H

#include "game/gtypes.h"

class cFreelistLog {
public:
    virtual void destroy();
    virtual void getLevel();
    virtual void print();
    virtual void printLevel();
    virtual void onHeapCreated();
    virtual void setFreelistFullHandlers(int arg);                     // no float argument
};

extern cFreelistLog* gActiveLog;

#endif
