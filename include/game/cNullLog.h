// The log that formats the message and drops it.
#ifndef GAME_CNULLLOG_H
#define GAME_CNULLLOG_H

#include "game/cLog.h"

class cNullLog : public cLog {
public:
    virtual ~cNullLog();
    virtual int getLevel();
    virtual void printLevel(int level, const char* fmt, ...);
    virtual void flush();
    virtual void setFreelistFullHandlers(int enable);

    void operator delete(void*) {}      // never deleted
};

extern u8 gLog[];  // the log (a cNullLog)

#endif
