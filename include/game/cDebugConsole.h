// Two empty singleton classes the game creates at start-up and deletes at shutdown.
// Both allocate from the heap
// and never free.
#ifndef GAME_CDEBUGCONSOLE_H
#define GAME_CDEBUGCONSOLE_H

#include "game/gtypes.h"

class cDebugConsole {
public:
    static void* operator new(unsigned long size);
    static void operator delete(void* block);
    cDebugConsole();
    ~cDebugConsole();

    static cDebugConsole* sInstance;
};

class cProfileDisplay {
public:
    static void* operator new(unsigned long size);
    static void operator delete(void* block);
    cProfileDisplay();
    ~cProfileDisplay();

    static cProfileDisplay* sInstance;
};

#endif
