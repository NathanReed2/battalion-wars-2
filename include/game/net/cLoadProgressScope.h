// Scoped load-screen progress (the object that is alive while a level loads): while it is active a callback steps a
// progress sink and keeps the online session pumped.
#ifndef GAME_CLOADPROGRESSSCOPE_H
#define GAME_CLOADPROGRESSSCOPE_H

#include "game/gtypes.h"

class cProgressSink {
public:
    virtual void addTotal(int count) = 0;
    virtual void reset() = 0;
    virtual void step() = 0;
    virtual void finish() = 0;
};

class cLoadProgressScope {
public:
    cLoadProgressScope() { mActive = 0; }
    cLoadProgressScope(cProgressSink* sink, int total, u32 ticks);
    ~cLoadProgressScope();
    void begin(cProgressSink* sink, int total, u32 ticks);
    void end();

  u8 mActive;
};

#endif
