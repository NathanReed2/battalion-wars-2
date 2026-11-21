// cGameScript
// Abstract base of the script threads: a destructor and four pure virtuals.
#ifndef GAME_CGAMESCRIPT_H
#define GAME_CGAMESCRIPT_H

#include "game/gtypes.h"
#include "game/cFxString8.h"

struct sScriptTick;

class cGameScript {
public:
    cGameScript(const cFxString8& name);
    virtual ~cGameScript() {}
    virtual void restart(const cFxString8& function) = 0;
    virtual void stop() = 0;
    virtual int update(const sScriptTick* tick) = 0;
    virtual bool isFinished() = 0;

  u8 mbTriggered;
  cFxString8 mName;                            // the global function the thread runs
};

#endif
