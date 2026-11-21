// The PC file host of cAsyncFile (on the console every call does nothing), the console type, and the
// cControllerState.
#include "game/cAsyncFileHost.h"
#include "game/cControllerState.h"
#include "game/cFreelist.h"
#include "game/net/placement_new.h"
#include "revolution/OS.h"

cControllerState gControllerState;

// Constructor of the file host (cFileDevice's cAsyncFileHost).
extern "C" void __ct__14cAsyncFileHostFv(void* host) {
    *(u32*)host = 0;
}

extern "C" void* __dt__14cAsyncFileHostFv(void* host, int freeMemory) {
    if (host) {
        fileHostClose(host);
        if (freeMemory > 0) {
            operator delete(host);
        }
    }
    return host;
}

extern "C" int fileHostOpen(void* host, const char* name, int mode) {
    return 0;
}

extern "C" int fileHostClose(void* host) {
    return 0;
}

extern "C" int fileHostRead(void* host, void* buffer, u32 length) {
    return 0;
}

extern "C" int fileHostSeek(void* host, u32 offset, int origin) {
    return 0;
}

extern "C" u32 fileHostGetLength(void* host) {
    return 0;
}

extern "C" int fileHostGetPosition(void* host) {
    return 0;
}

// 0 retail, 2 and 3 for the development kits, 4 otherwise
extern "C" int consoleGetKind() {
    switch (OSGetConsoleType() & 0xF0000000) {
    case 0:
        return 0;
    case 0x10000000:
        return 2;
    case 0x20000000:
        return 3;
    default:
        return 4;
    }
}

extern "C" const char* getResMapSuffix() {
    return "_Wii";
}

cControllerState::cControllerState() {
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
    mpController[0] = 0;
    mpController[1] = 0;
    mpController[2] = 0;
    mpController[3] = 0;
}

void cControllerState::create() {
    gcncHardwarePad::Init();
    for (int i = 0; i < 4; i++) {
        void* memory = freelistTake(gcncHardwarePad::sPool, 0);
        mpController[i] = new (memory) gcncHardwarePad(i);
    }
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
}

void cControllerState::destroy() {
    for (int i = 0; i < 4; i++) {
        gcncHardwarePad* pad = mpController[i];
        if (pad) {
            delete pad;
            mpController[i] = 0;
        }
    }
    gcncHardwarePad::Shutdown();
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
}

cControllerState::~cControllerState() {
}

void cControllerState::recalibrate() {
    gcncHardwarePad::Recalibrate();
}

void cControllerState::resetPads() {
    gcncHardwarePad::StopRumble();
    for (int i = 0; i < 4; i++) {
        gcncHardwarePad* pad = mpController[i];
        if (pad) {
            pad->mRumbleStrength = 0;
            pad->mRumbleLowStrength = 0;
            pad->mRumbleRequested = 1;
            pad->mbRumbleHard = 0;
        }
    }
}

void cControllerState::resetIdleTime() {
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
}

void cControllerState::setIdleTimeout(f32 seconds) {
    mIdleTimeout = seconds;
}
