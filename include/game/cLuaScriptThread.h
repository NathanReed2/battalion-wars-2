// A script thread: a Lua coroutine that runs one global function, resumed every tick until it ends.
#ifndef GAME_CLUASCRIPTTHREAD_H
#define GAME_CLUASCRIPTTHREAD_H

#include "game/net/cGameScript.h"
#include "game/cLuaStateHolder.h"
#include "game/sScriptManagerHolder.h"

// What the script manager passes to update.
struct sScriptTick {
  u8 pad_00[0xC];
  int mObjectId;                                  // pushed as the argument of a new call
};

class cLuaScriptThread : public cGameScript {
public:
    enum eState {
        STATE_READY,            // the function is on the stack, not yet called
        STATE_RUNNING,
        STATE_YIELDED,          // waiting (WaitFor, EndFrame)
        STATE_FINISHED,
        STATE_ERROR,
        STATE_NOT_FOUND         // the function could not be looked up (or a non-string error)
    };

    cLuaScriptThread(const cFxString8& name, lua_State* L);
    virtual ~cLuaScriptThread();
    virtual void restart(const cFxString8& function);
    virtual void stop();
    virtual int update(const sScriptTick* tick);
    virtual bool isFinished();

    bool isSleeping(f32 realTime, f32 gameTime) const {
        if (mbRealTime == 0) {
            return mWakeTime > gameTime;
        }
        return mWakeTime > realTime;
    }
    int pushFunction() {
        lua_State* L = mThread.mL;
        return gScriptManager.mManager.pushFunction(mName.chars(), L);
    }
    int resume(const sScriptTick* tick);
    int yield();
    // The thread sleeps until the clock (the game's, or the unpaused one) reaches time.
    void sleepUntil(f32 time, int realTime) {
        mWakeTime = time;
        mbRealTime = realTime;
    }

  cLuaStateHolder mThread;                        // its mL is the coroutine
  f32 mWakeTime;
  int mbRealTime;                              // mWakeTime is on the unpaused clock
  int mState;
  bool mbRestart;
};

#endif
