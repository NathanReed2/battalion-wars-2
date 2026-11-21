// The script thread (cLuaScriptThread): a Lua coroutine resumed every tick.
#include "game/cLuaScriptThread.h"
#include "game/net/cPlayerInput.h"
#include "game/script_lua_api.h"
#include "game/frame_time.h"

extern bool sAbortScripts;                      // (scriptBindings.cpp)
extern cLuaScriptThread* gCurrentThread;        // (scriptBindings.cpp)
extern f32 gNoPauseTime;                         // the unpaused clock

// the name's characters straight from the rep (as scriptBindings.cpp reads them)
static inline const char* str8Chars(const cFxString8& string) {
    return string.mpRep ? (const char*)string.mpRep->mpChars : fxEmptyString8();
}

cLuaScriptThread::cLuaScriptThread(const cFxString8& name, lua_State* L) : cGameScript(name), mThread(L) {
    mWakeTime = 0.0f;
    mbRealTime = 0;
    mState = STATE_READY;
    mbRestart = false;
}

cLuaScriptThread::~cLuaScriptThread() {
    gScriptManager.mManager.removeThread(&mThread);
}

// the output of control i of a player view
static inline f32 controlOutput(cPlayerInput* view, int i) {
    return reinterpret_cast<sControlSlot*>(view->mControls)[i].mOutput;
}

// an idle control's output
static inline f32 idleOutput() { return 0.0f; }

int cLuaScriptThread::update(const sScriptTick* tick) {
    if (controlOutput(gPlayerViews[0], 50) != idleOutput() || controlOutput(gPlayerViews[0], 51) != idleOutput()) {
        sAbortScripts = true;
    }
    gCurrentThread = this;
    if (mState == STATE_FINISHED && mbRestart) {
        mbRestart = false;
        if (pushFunction()) {
            mState = STATE_READY;
        } else {
            mState = STATE_NOT_FOUND;
        }
    }
    if (!isFinished()) {
        f32 realTime = gNoPauseTime;
        f32 gameTime = gGameTime;
        if (!isSleeping(realTime, gameTime)) {
            resume(tick);
        }
    }
    return 1;
}

int cLuaScriptThread::resume(const sScriptTick* tick) {
    if (mState == STATE_FINISHED || mState == STATE_ERROR) {
        return mState;
    }
    if (mState == STATE_NOT_FOUND) {
        if (pushFunction()) {
            mState = STATE_READY;
        }
    }
    int nargs = 0;
    if (mState == STATE_READY) {
        nargs = 1;
        lua_pushnumber(mThread.mL, tick->mObjectId);
    }
    mState = STATE_RUNNING;
    if (lua_resume(mThread.mL, nargs) == 0) {
        if (mState != STATE_YIELDED) {
            mState = STATE_FINISHED;
        }
    } else {
        mState = STATE_ERROR;
        if (lua_type(mThread.mL, -1) == LUA_TSTRING) {
            mThread.reportError(str8Chars(mName), true);
        } else {
            lua_pop(mThread.mL, 1);
            mState = STATE_NOT_FOUND;
            mWakeTime = 0.0f;
            mbRestart = false;
        }
    }
    return mState;
}

int cLuaScriptThread::yield() {
    mState = STATE_YIELDED;
    return lua_yield(mThread.mL, 0);
}

void cLuaScriptThread::restart(const cFxString8& function) {
    mName.assign(function);                         // mName = function
    mbRestart = true;
}

void cLuaScriptThread::stop() {
    lua_settop(mThread.mL, 0);
    mState = STATE_FINISHED;
}

inline cLuaStateHolder::~cLuaStateHolder() {}

bool cLuaScriptThread::isFinished() {
    return mState == STATE_FINISHED || mState == STATE_ERROR;
}
