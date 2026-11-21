// The controller table: four controllers, an idle timer, and the alarm that polls the controllers several times per frame.
#include "game/cControllerTable.h"
#include "game/cControllerState.h"
#include "game/net/cControllerSlots.h"
#include "game/net/os_time.h"
#include "game/net/os_types.h"
#include "game/cGameFile.h"
#include "revolution/VI.h"
#include "game/cHardwarePad.h"

// The controller system that sits beside this table, driven in step with it.

extern cFreelist* gHardwarePadFreelist;     // pool of controllers
extern u8 gWiiRemoteLibraryUp;             // set by padInitLibrary once the Wii Remote library is up

cControllerTable gControllerTable;
static OSAlarm sAlarm;

cControllerTable::cControllerTable() {
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
    mPollsPerFrame = 0;
    for (int i = 0; i < CONTROLLER_SLOTS; i++) {
        mpController[i] = 0;
    }
}

void cControllerTable::create() {
    gControllerState.create();
    padInitLibrary();
    for (int i = 0; i < CONTROLLER_SLOTS; i++) {
        cWiiRemote* controller = (cWiiRemote*)freelistTake(gHardwarePadFreelist, 0);
        if (controller) {
            controller = padConstructController(controller, i);
        }
        mpController[i] = controller;
    }
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
    startPolling(2);
}

void cControllerTable::destroy() {
    gControllerState.destroy();
    for (int i = 0; i < CONTROLLER_SLOTS; i++) {
        if (mpController[i]) {
            padDestructController(mpController[i], 1);
            mpController[i] = 0;
        }
    }
    padShutdown();
    mIdleTime = 0.0f;
    mbIdleTimedOut = 0;
    mIdleTimeout = -1.0f;
}

void cControllerTable::onAlarm(OSAlarm*, OSContext*) {
    OSContext context;
    OSSaveFPUContext(&context);
    for (int i = 0; i < CONTROLLER_SLOTS; i++) {
        controllerPoll(gControllerTable.mpController[i]);
    }
    OSLoadFPUContext(&context);
}

// Polls the controllers pollsPerFrame times per 60 Hz frame
void cControllerTable::startPolling(u32 pollsPerFrame) {
    if (mPollsPerFrame == 0) {
        OSCreateAlarm(&sAlarm);
    } else {
        OSCancelAlarm(&sAlarm);
    }
    VIWaitForRetrace();
    OSSetPeriodicAlarm(&sAlarm, OSGetTime(), (s64)(1000.0f / 60.0f / pollsPerFrame * (OS_TIMER_CLOCK / 1000)), onAlarm);
    mPollsPerFrame = pollsPerFrame;
}

void cControllerTable::stopPolling() {
    if (mPollsPerFrame != 0) {
        OSCancelAlarm(&sAlarm);
    }
}

// ~cControllerTable
cControllerTable::~cControllerTable() {
}

// Stops the motors and the polling, then runs eight more frames of updates
void cControllerTable::shutdown() {
    gControllerState.recalibrate();
    if (gWiiRemoteLibraryUp) {
        padMotorsOffThunk();
        stopPolling();
        VIWaitForRetrace();
        for (u32 frame = 0; frame < 8; frame++) {
            resetStates();
            for (int i = 0; i < CONTROLLER_SLOTS; i++) {
                if (mpController[i]) {
                    controllerPoll(mpController[i]);
                }
            }
            VIWaitForRetrace();
        }
        resetStates();
    }
}

void cControllerTable::resetStates() {
    gControllerState.resetPads();
    if (mpController[0]) {
        padMotorsOff();
    }
    for (int i = 0; i < CONTROLLER_SLOTS; i++) {
        cWiiRemote* controller = mpController[i];
        if (controller) {
            controller->mMotorRequest[0] = 0;
            controller->mMotorRequest[1] = 0;
            controller->mMotorRequest[2] = 1;
            controller->mMotorRequest[3] = 0;
        }
    }
}

void cControllerTable::update() {
}

void cControllerTable::resetIdleTime() {
    gControllerState.resetIdleTime();
    mbIdleTimedOut = 0;
    mIdleTime = 0.0f;
}

void cControllerTable::setIdleTimeout(f32 seconds) {
    gControllerState.setIdleTimeout(seconds);
    mIdleTimeout = seconds;
}
