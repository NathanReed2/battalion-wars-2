// The chunk reader of the game files (a chunk is a tag and a size) and the Wii Remote controller objects with their
// input state.
#include "game/net/cControllerSlots.h"
#include "game/cCompoundFileLoader.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/sVector4.h"
#include "game/gamefile_calls.h"
#include "game/net/libc.h"
#include "game/net/os_time.h"
#include "game/msl_math_calls.h"
#include "game/net/placement_new.h"
#include "game/sKpadSample.h"
#include "game/sVector3.h"
#include "revolution/KPAD.h"
#include "revolution/OS.h"
#include "revolution/WPAD.h"
#include "game/sHeapArena.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/cHardwarePad.h"
#include "game/wiimoteSpeaker.h"
#include "game/homeButton.h"
#include "game/cGameFile.h"

// SDK functions this file uses that the SDK headers do not declare.
extern "C" {
void KPADSetObjInterval(f32 interval);
typedef void* (*WPADAllocFunc)(u32 size);
typedef int (*WPADFreeFunc)(void* block);
typedef void WPADConnectCallback(s32 chan, s32 result);   // a function type, as the SDK's WPAD.h has it
void KPADReset();
}

// Functions and data of other files.
extern "C" {
void KPADDisableDPD(s32 channel);
void KPADEnableDPD(s32 channel);
}
extern const sVector4 kVec3Zero;             // zeros
extern const f32 kPiPair;                  // pi
extern u8 gHomeMenuUp;

f32 gPadStickScale = 1.0f;
f32 gMotionButtonMinAccSpeed = 0.9f;
f32 kMotionButtonLimitX = 0.1f;
f32 kMotionButtonLimitY = 0.1f;
u32 kMotionButtonRepeatDelay = 8;
f32 gNunchukScaledStickRepeatFactor = 1.75f;

// Time a channel has been without its remote.
struct sLinkTimer {
  u8 pad_00[8];
  u32 mLastTick;        // OSGetTick at the last poll
    f32 mMilliseconds;    // summed time without the remote
};

u32 gTimerClockWhole = (u32)(f32)OS_TIMER_CLOCK;     // the timer clock as a float's integer part
static const u32 CHANNEL0_BIT = 0x80000000u;    // channel 0's bit of sRemoteGoneMask (channel n: CHANNEL0_BIT >> n)
u32 sRemoteGoneMask;                               // a bit per channel: the remote is gone
extern cFreelist* gHardwarePadFreelist;                 // defined after controllerPoll
extern u8 gWiiRemoteLibraryUp;
sWiiRemoteState gWiiRemoteStates[4];                   // the controllers' input states
sLinkTimer gLinkTimers[4];                     // cleared with the motors
sVector4 gAccelSamples[4][16];                   // [channel][n]: the acceleration samples as 0..100
u32 gAccelSampleCounts[4];                            // their count per channel
sVector4 gNunchukAccelSamples[4][16];                   // the Nunchuk's
u32 gNunchukAccelSampleCounts[4];                            // used entries of gNunchukAccelSamples per channel
sKpadSample gKpadSamples[4][17] __attribute__((aligned(32)));    // the Wii Remote library's samples (17 per channel, 16 requested)
s32 gNunchukStickPollsLeft[4];                                     // polls left (set to 5) while the Nunchuk stick moves more than 10

inline sWiiRemoteState::sWiiRemoteState() {
    mfAccSpeed = 0.0f;
    mStickButtons = 0;
    mNunchukStickButtons = 0;
    mbDevType3 = 1;
}

extern "C" {

// reads the tag and the size of the next chunk
int gameFileReadChunkHeader(int* reader, cChunkHeader* header) {
    return gameFileReadSwap2Words(*reader, header, 8);
}

int chunkSkipBody(int* reader, cChunkHeader* header) {
    return seekGameFileBy(*reader, header->mSize);
}

int chunkReadWord(int* reader, void* word) {
    return readGameFileWords(*reader, word, 4);
}

u32 chunkReadWordValue(int* reader) {
    u32 word;
    chunkReadWord(reader, &word);
    return word;
}

void* wpadAllocAligned32(u32 size) {
    heapAlignTop(0x20, 0, 4);
    return heapAlloc(size, 0, 4);
}

int wpadFreeNothing(void*) {
    return 1;
}

int padInitLibrary() {
    WPADRegisterAllocator(wpadAllocAligned32, wpadFreeNothing);
    KPADInit();
    while (WPADGetStatus() != 3) {
    }
    gWiiRemoteLibraryUp = 1;
    if (WPADGetSensorBarPosition() == 0) {
        KPADSetSensorHeight(0, -0.3f);
    } else {
        KPADSetSensorHeight(0, 0.3f);
    }
    int level = OSDisableInterrupts();
    wiimote_pad_close_connection();
    KPADReset();
    OSRestoreInterrupts(level);
    KPADSetPosParam(0, 0.05f, 0.75f);
    KPADSetHoriParam(0, 0.0f, 1.0f);
    KPADSetDistParam(0, 0.0f, 1.0f);
    KPADSetAccParam(0, 0.0f, 1.0f);
    KPADSetBtnRepeat(0, 0.75f, 0.25f);
    KPADSetObjInterval(0.2f);
    memset(gWiiRemoteStates, 0, sizeof(gWiiRemoteStates));
    memset(gLinkTimers, 0, sizeof(gLinkTimers));
    memset(gAccelSamples, 0, sizeof(gAccelSamples));
    memset(gAccelSampleCounts, 0, sizeof(gAccelSampleCounts));
    memset(gNunchukAccelSamples, 0, sizeof(gNunchukAccelSamples));
    memset(gNunchukAccelSampleCounts, 0, sizeof(gNunchukAccelSampleCounts));
    for (int channel = 0; channel < 4; channel++) {
        WPADSetConnectCallback(channel, (WPADConnectCallback*)wiimote_pad_connect_callback);       // it reads the channel only
    }
    return padCreateFreelist(4);
}

}

extern "C" {

void padShutdown() {
    padMotorsOffThunk();
    padDestroyFreelist();
}

void padMotorsOffThunk() {
    padMotorsOff();
}

void padMotorsOff() {
    WPADControlMotor(0, 0);
    WPADControlMotor(1, 0);
    WPADControlMotor(2, 0);
    WPADControlMotor(3, 0);
    memset(gLinkTimers, 0, 0x40);
}

void vectorComputePlaneAngles(const sVector3* v, f32* angleXY, f32* angleYZ) {
    struct sPair {
        f32 a;
        f32 b;
    };
    sPair xy;
    xy.a = v->x;
    xy.b = v->y;
    f32 length = (f32)sqrt(xy.a * xy.a + xy.b * xy.b);
    if (length > 0.0f) {
        xy.a /= length;
        xy.b /= length;
    }
    if (xy.a > 0.0f) {
        *angleXY = -(f32)acos(-xy.b);
    } else {
        *angleXY = (f32)acos(-xy.b);
    }
    sPair yz;
    yz.a = v->y;
    yz.b = v->z;
    length = (f32)sqrt(yz.a * yz.a + yz.b * yz.b);
    if (length > 0.0f) {
        yz.a /= length;
        yz.b /= length;
    }
    if (yz.b > 0.0f) {
        *angleYZ = -(f32)acos(-yz.a);
    } else {
        *angleYZ = (f32)acos(-yz.a);
    }
}

// buttons 1 left, 2 right, 4 down, 8 up; nothing happens below 0.9 of length
void padMotionToDirectionButtons(u8* held, u8* buttons, const f32* __restrict stick, f32 length, f32 limitX, f32 limitY) {
    u8 delay = *held;
    if (delay == 0) {
        if (!(length > gMotionButtonMinAccSpeed)) {
            return;
        }
        if (std::fabs(stick[0]) > limitX) {
            *held = kMotionButtonRepeatDelay;
            if (stick[0] > 0.0f) {
                *buttons |= 2;
            } else {
                *buttons |= 1;
            }
        }
        if (std::fabs(stick[1]) > limitY) {
            *held = kMotionButtonRepeatDelay;
            if (stick[1] > 0.0f) {
                *buttons |= 8;
            } else {
                *buttons |= 4;
            }
        }
    } else {
        *held = delay - 1;
        *buttons = 0;
    }
}

void padStateUpdateMotionButtons(sWiiRemoteState* state) {
    sVector3 stick = state->mvAccChange;
    padMotionToDirectionButtons(&state->mStickRepeat, &state->mStickButtons, &stick.x, state->mfAccSpeed, kMotionButtonLimitX, kMotionButtonLimitY);
    sVector3 stick2 = state->mvNunchukAccChange;
    padMotionToDirectionButtons(&state->mNunchukStickRepeat, &state->mNunchukStickButtons, &stick2.x, state->mfNunchukAccSpeed, kMotionButtonLimitX, kMotionButtonLimitY);
    sVector3 stick3 = state->mvNunchukAccChange;
    padMotionToDirectionButtons(&state->mNunchukScaledStickRepeat, &state->mNunchukScaledStickButtons, &stick3.x, state->mfNunchukAccSpeed, kMotionButtonLimitX * gNunchukScaledStickRepeatFactor, kMotionButtonLimitY * gNunchukScaledStickRepeatFactor);
}

// fsel on floats: the intrinsic is declared on doubles; called through a float signature it selects in single
// precision
#define FSELF ((f32 (*)(f32, f32, f32))__fsel)

// the tilt clamp of controllerPoll: fsel for both limits, the difference in the caller's variable
static inline void clampSel(f32& x, f32& d, f32 lo, f32 hi) {
    d = hi - x;
    x = FSELF(d, x, hi);
    d = x - lo;
    x = FSELF(d, x, lo);
}

// returns the controller's disconnected state (0 while the remote is there)
// the tilt clamps are __fsel on floats (clampSel); the stick history is two function-local statics
int controllerPoll(cWiiRemote* c) {
    sWiiRemoteState state;
    u8 kinds[4];
    WPADDeviceType type;
    kinds[c->mChannel] = 0;
    s32 probe = WPADProbe(c->mChannel, &type);
    u32 count = KPADRead(c->mChannel, (KPADStatus*)gKpadSamples[c->mChannel], 16);
    switch (probe) {
    case -3:
    case -2:
        if (probe == -2) {
            u32 devType = gKpadSamples[c->mChannel][0].dev_type;
            s8 err = gKpadSamples[c->mChannel][0].wpad_err;
            memset(&gKpadSamples[c->mChannel][0], 0, 0x84);
            gKpadSamples[c->mChannel][0].dev_type = devType;
            gKpadSamples[c->mChannel][0].wpad_err = err;
        }
    case 0:
        homeButtonSetControllerSample(c->mChannel, (u32)&gKpadSamples[c->mChannel][0]);
        break;
    case -1:
    default:
        homeButtonSetControllerSample(c->mChannel, 0);
        break;
    }
    if (probe == 0) {
        if ((u32)type == 2 || (u32)type == 3) {
            kinds[c->mChannel] = 2;
        } else if ((u32)type == 1) {
            kinds[c->mChannel] = 1;
        } else {
            kinds[c->mChannel] = type;
        }
        c->mDeviceKind = kinds[c->mChannel];
        if (count != 0) {
            s8 err = gKpadSamples[c->mChannel][0].wpad_err;
            if (err != -1 && err != -2 && err != -3 && err != -4) {
                memcpy(&state, &c->mState, sizeof(sWiiRemoteState));
#if BUILD_VERSION >= BW2_EU
                if (c->isHomeButtonOnly()) {
#else
                if (c->mbHomeButtonOnly) {
#endif
                    u32 held = gKpadSamples[c->mChannel][0].hold & 0x8000;
                    state.mHold = held;
                    state.mHeldButtons = held;
                    state.mTrig = gKpadSamples[c->mChannel][0].trig & 0x8000;
                    state.mRelease = 0;
                    state.mvAccChange.x = 0.0f;
                    state.mvAccChange.y = 0.0f;
                    state.mvAccChange.z = 0.0f;
                    state.mvAcc.x = 0.0f;
                    state.mvAcc.y = 0.0f;
                    state.mvAcc.z = 0.0f;
                    state.mfAccValue = 0.0f;
                    state.mfAccSpeed = 0.0f;
                    state.mPos.x = 0.0f;
                    state.mPos.y = 0.0f;
                    state.mVec.x = 0.0f;
                    state.mVec.y = 0.0f;
                    state.mfSpeed = 0.0f;
                    state.mHorizon.x = 0.0f;
                    state.mHorizon.y = 0.0f;
                    state.mHoriVec.x = 0.0f;
                    state.mHoriVec.y = 0.0f;
                    state.mfHoriSpeed = 0.0f;
                    state.mfDist = 0.0f;
                    state.mfDistVec = 0.0f;
                    state.mfDistSpeed = 0.0f;
                    state.mDpdValid = 0;
                } else {
                    state.mHold = gKpadSamples[c->mChannel][0].hold;
                    state.mTrig = gKpadSamples[c->mChannel][0].trig;
                    state.mRelease = gKpadSamples[c->mChannel][0].release;
                    state.mHeldButtons = state.mHold;
                    state.mvAccChange.x = gKpadSamples[c->mChannel][0].acc.x - state.mvAcc.x;
                    state.mvAccChange.y = gKpadSamples[c->mChannel][0].acc.y - state.mvAcc.y;
                    state.mvAccChange.z = gKpadSamples[c->mChannel][0].acc.z - state.mvAcc.z;
                    state.mvAcc = gKpadSamples[c->mChannel][0].acc;
                    state.mfAccValue = gKpadSamples[c->mChannel][0].acc_value;
                    state.mfAccSpeed = gKpadSamples[c->mChannel][0].acc_speed;
                    state.mPos = gKpadSamples[c->mChannel][0].pos;
                    state.mVec = gKpadSamples[c->mChannel][0].vec;
                    state.mfSpeed = gKpadSamples[c->mChannel][0].speed;
                    state.mHorizon = gKpadSamples[c->mChannel][0].horizon;
                    state.mHoriVec = gKpadSamples[c->mChannel][0].hori_vec;
                    state.mfHoriSpeed = gKpadSamples[c->mChannel][0].hori_speed;
                    state.mfDist = gKpadSamples[c->mChannel][0].dist;
                    state.mfDistVec = gKpadSamples[c->mChannel][0].dist_vec;
                    state.mfDistSpeed = gKpadSamples[c->mChannel][0].dist_speed;
                    state.mDpdValid = gKpadSamples[c->mChannel][0].dpd_valid_fg;
                }
                state.mWpadErr = gKpadSamples[c->mChannel][0].wpad_err;
                state.mDevType = gKpadSamples[c->mChannel][0].dev_type;
                state.mbDevType3 = (gKpadSamples[c->mChannel][0].dev_type == 3) ? 1 : 0;
                if (gKpadSamples[c->mChannel][0].dev_type == 1) {
                    // Nunchuk
                    state.mvNunchukAccChange.x = gKpadSamples[c->mChannel][0].ex.fs.acc.x - state.mvNunchukAcc.x;
                    state.mvNunchukAccChange.y = gKpadSamples[c->mChannel][0].ex.fs.acc.y - state.mvNunchukAcc.y;
                    state.mvNunchukAccChange.z = gKpadSamples[c->mChannel][0].ex.fs.acc.z - state.mvNunchukAcc.z;
                    state.mvNunchukAcc = gKpadSamples[c->mChannel][0].ex.fs.acc;
                    state.mfNunchukAccSpeed = gKpadSamples[c->mChannel][0].ex.fs.acc_speed;
                    state.mfNunchukAccValue = gKpadSamples[c->mChannel][0].ex.fs.acc_value;
                    // the stick of the last poll, per channel; a move of more than 10 holds the acceleration speed at 0
                    static u8 sLastStickX[4];
                    static u8 sLastStickY[4];
                    u8 dx = sLastStickX[c->mChannel];
                    u8 dy = sLastStickY[c->mChannel];
                    sLastStickX[c->mChannel] = state.mNunchukStickX = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.fs.stick[0]);
                    sLastStickY[c->mChannel] = state.mNunchukStickY = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.fs.stick[1]);
                    dx -= sLastStickX[c->mChannel];
                    dy -= sLastStickY[c->mChannel];
                    if ((s8)dx > 10 || (s8)dx < -10 || (s8)dy > 10 || (s8)dy < -10) {
                        gNunchukStickPollsLeft[c->mChannel] = 5;
                    }
                    if (gNunchukStickPollsLeft[c->mChannel] > 0) {
                        gNunchukStickPollsLeft[c->mChannel]--;
                        state.mfNunchukAccSpeed = 0.0f;
                    }
                    sVector3 tilt = state.mvNunchukAcc;
                    f32 angleXY;
                    f32 angleYZ;
                    vectorComputePlaneAngles(&tilt, &angleXY, &angleYZ);
                    // stored into the controller's state, which the memcpy below overwrites
                    c->mState.mfNunchukTiltXY = 50.0f + 100.0f * angleXY / kPiPair;
                    c->mState.mfNunchukTiltYZ = 50.0f + 100.0f * angleYZ / kPiPair;
                } else {
                    state.mNunchukStickX = 0;
                    state.mvNunchukAccChange.x = 0.0f;
                    state.mvNunchukAccChange.y = 0.0f;
                    state.mvNunchukAccChange.z = 0.0f;
                    state.mfNunchukAccSpeed = 0.0f;
                    state.mfNunchukAccValue = 0.0f;
                    state.mvNunchukAcc.x = 0.0f;
                    state.mvNunchukAcc.y = 0.0f;
                    state.mvNunchukAcc.z = 0.0f;
                    state.mNunchukStickY = 0;
                }
                if (gKpadSamples[c->mChannel][0].dev_type == 2) {
                    // Classic Controller
                    state.mClassicTriggerL = (u8)(255.0f * gKpadSamples[c->mChannel][0].ex.cl.ltrigger);
                    state.mClassicTriggerR = (u8)(255.0f * gKpadSamples[c->mChannel][0].ex.cl.rtrigger);
                    state.mClassicStickLX = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.cl.lstick[0]);
                    state.mClassicStickLY = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.cl.lstick[1]);
                    state.mClassicStickRX = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.cl.rstick[0]);
                    state.mClassicStickRY = (s8)(103.0f * gKpadSamples[c->mChannel][0].ex.cl.rstick[1]);
                    if ((f32)state.mClassicTriggerL > 210.0f) {
                        state.mHeldButtons |= 0x40;
                    } else {
                        state.mHeldButtons &= ~0x40;
                    }
                    if ((f32)state.mClassicTriggerR > 210.0f) {
                        state.mHeldButtons |= 0x20;
                    } else {
                        state.mHeldButtons &= ~0x20;
                    }
                } else {
                    sVector3 tilt = gKpadSamples[c->mChannel][0].acc;
                    f32 angleXY;
                    f32 angleYZ;
                    vectorComputePlaneAngles(&tilt, &angleXY, &angleYZ);
                    f32 tiltYZ, tiltXY, overXY, overYZ;
                    f32 fifty = 50.0f;
                    f32 range = kPiPair;
                    f32 hundred = 100.0f;
                    tiltXY = fifty + hundred * angleXY / range;
                    tiltYZ = fifty + hundred * angleYZ / range;
                    clampSel(tiltYZ, overYZ, 0.0f, hundred);
                    state.mfTiltYZ = tiltYZ;
                    clampSel(tiltXY, overXY, 0.0f, hundred);
                    state.mfTiltXY = tiltXY;
                }
                padApplyExtensionDeadzones(c, &state, 0);
                padStateUpdateMotionButtons(&state);
                memcpy(&gWiiRemoteStates[c->mChannel], &state, sizeof(sWiiRemoteState));
            }
        }
        memcpy(&c->mState, &gWiiRemoteStates[c->mChannel], sizeof(sWiiRemoteState));
        gAccelSampleCounts[c->mChannel] = 0;
        gNunchukAccelSampleCounts[c->mChannel] = 0;
        f32 totalDist = 0.0f;
        if (count != 0) {
            for (u32 i = 0; i < count; i++) {
                sKpadSample& sample = gKpadSamples[c->mChannel][i];
                s8 err = sample.wpad_err;
                if (err == -1 || err == -2 || err == -3 || err == -4) {
                    continue;
                }
                sVector4& entry = gAccelSamples[c->mChannel][gAccelSampleCounts[c->mChannel]];
                entry.x = 50.0f + 50.0f * sample.acc.x / 3.0f;
                entry.y = 50.0f + 50.0f * sample.acc.y / 3.0f;
                entry.z = 50.0f + 50.0f * sample.acc.z / 3.0f;
                gAccelSampleCounts[c->mChannel]++;
                if (sample.dev_type == 1) {
                    sVector4& nunchuk = gNunchukAccelSamples[c->mChannel][gNunchukAccelSampleCounts[c->mChannel]];
                    nunchuk.x = 50.0f + 50.0f * sample.ex.fs.acc.x / 3.0f;
                    nunchuk.y = 50.0f + 50.0f * sample.ex.fs.acc.y / 3.0f;
                    nunchuk.z = 50.0f + 50.0f * sample.ex.fs.acc.z / 3.0f;
                    gNunchukAccelSampleCounts[c->mChannel]++;
                }
                totalDist += sample.dist;
            }
            c->mMeanDist = totalDist / (f32)count;
        }
        sRemoteGoneMask &= ~(CHANNEL0_BIT >> c->mChannel);
        c->mConnectionState = 0;
        gLinkTimers[c->mChannel].mLastTick = OSGetTick();
        gLinkTimers[c->mChannel].mMilliseconds = 0.0f;
    } else {
        sRemoteGoneMask |= CHANNEL0_BIT >> c->mChannel;
        if (c->mConnectionState == 0) {
            u32 tick = OSGetTick();
            gLinkTimers[c->mChannel].mMilliseconds += (f32)(tick - gLinkTimers[c->mChannel].mLastTick) / (f32)(OS_TIMER_CLOCK / 1000);
            if (gLinkTimers[c->mChannel].mMilliseconds >= 500.0f) {
                c->mConnectionState = 4;
                c->mDeviceKind = -1;
                gLinkTimers[c->mChannel].mMilliseconds = 0.0f;
            }
        } else {
            c->mConnectionState = 4;
            c->mDeviceKind = -1;
        }
        gLinkTimers[c->mChannel].mLastTick = OSGetTick();
    }
    c->mState.mHeldButtons |= c->mExtraButtons;
    if (c->mConnectionState == 0 && (c->mState.mTrig & 0x8000)) {
        homeButtonOnPress();
    }
    if (c->mMotorRequest[2] != 0 && !gHomeMenuUp) {
        u32 phase = ((OSGetTick() / (OS_TIMER_CLOCK / 1000)) & 0x3F) << 2;
        if (c->mMotorRequest[0] >= phase) {
            if (c->mMotorRequest[0] != 0) {
                WPADControlMotor(c->mChannel, 1);
            }
        } else {
            WPADControlMotor(c->mChannel, 0);
        }
        c->mMotorRequest[3] = 0;
    }
    return c->mConnectionState;
}

}

cFreelist* gHardwarePadFreelist;                        // freelist "cHardwarePad"
u8 gWiiRemoteLibraryUp;                                // set once the Wii Remote library is up

static inline void initPadState(sWiiRemoteState* state) {
    state->mfAccSpeed = 0.0f;
    state->mStickButtons = 0;
    state->mNunchukStickButtons = 0;
    state->mbDevType3 = 1;
}

extern "C" {

int padIsExtensionAttached(cWiiRemote*) {
    return 1;
}

int padIsRemoteAttached(cWiiRemote*) {
    return 1;
}

// Readings of padReadInput: a button group is 100 while a bit is set, 0 otherwise; a controller of the other kind reads 0.
static inline f32 padButton(const cWiiRemote* c, bool classic, u16 mask) {
    if ((c->mState.mbDevType3 != 0) == classic) {
        if (c->mState.mHeldButtons & mask) {
            return 100.0f;
        }
        return 0.0f;
    }
    return 0.0f;
}

// a bit of a byte of the direction buttons (Wii Remote only)
static inline f32 directionBit(const cWiiRemote* c, const u8* byte, u8 mask) {
    if (c->mState.mbDevType3 == 0) {
        if ((*byte & mask) > 0) {
            return 100.0f;
        }
        return 0.0f;
    }
    return 0.0f;
}

// any of the direction buttons (Wii Remote only)
static inline f32 directionAny(const cWiiRemote* c, const u8* byte) {
    if (c->mState.mbDevType3 == 0) {
        if (*byte != 0) {
            return 100.0f;
        }
        return 0.0f;
    }
    return 0.0f;
}

// the middle of an axis plus a third of the (Wii Remote only) acceleration times it
static inline f32 tilt(const cWiiRemote* c, const f32* acc) {
    if (c->mState.mbDevType3 != 0) {
        return 50.0f;
    }
    f32 half = 50.0f;
    return half + half * *acc / 3.0f;
}

// readings 0..100 (50 is the middle of an axis); 0 outside the 61 inputs and for the other controller kind (Classic Controller flag set)
f32 padReadInput(void* handle, int input) {
    cWiiRemote* c = (cWiiRemote*)handle;
    switch (input) {
    case 0: return padButton(c, false, 0x0800);
    case 1: return padButton(c, false, 0x0400);
    case 2: return padButton(c, false, 0x0200);
    case 3: return padButton(c, false, 0x0100);
    case 4: return padButton(c, false, 0x1000);
    case 5: return padButton(c, false, 0x8000);
    case 6: return padButton(c, false, 0x0010);
    case 7: return padButton(c, false, 0x0001);
    case 8: return padButton(c, false, 0x0002);
    case 9: return padButton(c, false, 0x0004);
    case 10: return padButton(c, false, 0x0008);
    case 11: {
        f32 half = 50.0f;
        f32 scale = half * gPadStickScale;
        f32 v = scale * c->mState.mPos.x + half;
        v = clampInPlace(v, 0.0f, 100.0f);
        if (c->mState.mbDevType3 != 0) {
            return half;
        }
        return v;
    }
    case 12: {
        f32 half = 50.0f;
        f32 scale = half * gPadStickScale;
        f32 v = scale * c->mState.mPos.y + half;
        v = clampInPlace(v, 0.0f, 100.0f);
        if (c->mState.mbDevType3 != 0) {
            return half;
        }
        return v;
    }
    case 13:
        if (c->mState.mbDevType3 == 0) {
            if (c->mState.mDpdValid != 0) {
                return c->mState.mfDist;
            }
            return 1.0f;
        }
        return 0.0f;
    case 14:
        if (c->mState.mbDevType3 != 0) {
            return 0.0f;
        }
        return 50.0f * c->mState.mHorizon.x + 50.0f;
    case 15:
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return 50.0f * c->mState.mHorizon.y + 50.0f;
    case 16: return tilt(c, &c->mState.mvAcc.x);
    case 17: return tilt(c, &c->mState.mvAcc.y);
    case 18: return tilt(c, &c->mState.mvAcc.z);
    case 19:
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return c->mState.mfTiltXY;
    case 20:
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return c->mState.mfTiltYZ;
    case 21: return directionBit(c, &c->mState.mStickButtons, 1);
    case 22: return directionBit(c, &c->mState.mStickButtons, 2);
    case 23: return directionBit(c, &c->mState.mStickButtons, 4);
    case 24: return directionBit(c, &c->mState.mStickButtons, 8);
    case 25: return directionAny(c, &c->mState.mStickButtons);
    case 26: return tilt(c, &c->mState.mvNunchukAcc.x);
    case 27: return tilt(c, &c->mState.mvNunchukAcc.y);
    case 28: return tilt(c, &c->mState.mvNunchukAcc.z);
    case 29:
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return c->mState.mfNunchukTiltXY;
    case 30:
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return c->mState.mfNunchukTiltYZ;
    case 31: return directionBit(c, &c->mState.mNunchukStickButtons, 1);
    case 32: return directionBit(c, &c->mState.mNunchukStickButtons, 2);
    case 33: return directionBit(c, &c->mState.mNunchukStickButtons, 4);
    case 34: return directionBit(c, &c->mState.mNunchukStickButtons, 8);
    case 35: return directionAny(c, &c->mState.mNunchukStickButtons);
    case 36: return directionAny(c, &c->mState.mNunchukScaledStickButtons);
    case 37: {
        f32 v = 72.0f + (f32)c->mState.mNunchukStickX;
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return (50.0f / 72.0f) * v;
    }
    case 38: {
        f32 v = 72.0f - (f32)c->mState.mNunchukStickY;
        if (c->mState.mbDevType3 != 0) {
            return 50.0f;
        }
        return (50.0f / 72.0f) * v;
    }
    case 39: return padButton(c, false, 0x2000);
    case 40: return padButton(c, false, 0x4000);
    case 41: {
        f32 v = 72.0f + (f32)c->mState.mClassicStickLX;
        if (c->mState.mbDevType3 != 0) {
            return (50.0f / 72.0f) * v;
        }
        return 50.0f;
    }
    case 42: {
        f32 v = 72.0f - (f32)c->mState.mClassicStickLY;
        if (c->mState.mbDevType3 != 0) {
            return (50.0f / 72.0f) * v;
        }
        return 50.0f;
    }
    case 43: {
        f32 v = 59.0f + (f32)c->mState.mClassicStickRX;
        if (c->mState.mbDevType3 != 0) {
            return 0.84745765f * v;
        }
        return 50.0f;
    }
    case 44: {
        f32 v = 59.0f - (f32)c->mState.mClassicStickRY;
        if (c->mState.mbDevType3 != 0) {
            return 0.84745765f * v;
        }
        return 50.0f;
    }
    case 45: {
        f32 trigger = (f32)c->mState.mClassicTriggerL;
        if (c->mState.mbDevType3 != 0) {
            f32 v = 0.6666667f * trigger;
            return clampInPlace(v, 0.0f, 100.0f);
        }
        return 0.0f;
    }
    case 46: {
        f32 trigger = (f32)c->mState.mClassicTriggerR;
        if (c->mState.mbDevType3 != 0) {
            f32 v = 0.6666667f * trigger;
            return clampInPlace(v, 0.0f, 100.0f);
        }
        return 0.0f;
    }
    case 47: return padButton(c, true, 0x0100);
    case 48: return padButton(c, true, 0x0200);
    case 49: return padButton(c, true, 0x0001);
    case 50: return padButton(c, true, 0x0002);
    case 51: return padButton(c, true, 0x0004);
    case 52: return padButton(c, true, 0x0008);
    case 53: return padButton(c, true, 0x0010);
    case 54: return padButton(c, true, 0x0020);
    case 55: return padButton(c, true, 0x0040);
    case 56: return padButton(c, true, 0x0100);
    case 57: return padButton(c, true, 0x0200);
    case 58: return padButton(c, true, 0x0400);
    case 59: return padButton(c, true, 0x0800);
    case 60: return padButton(c, true, 0x1000);
    }
    return 0.0f;
}

int padGetHeldButtons(cWiiRemote* controller) {
    return controller->mState.mHeldButtons;
}

// with round set, the corners are pulled in on a circle
void padApplyStickDeadzone(s8* px, s8* py, f32 outer, f32 inner, int threshold, int round) {
    int x = *px;
    int y = *py;
    int signX;
    int signY;
    if (x >= 0) {
        signX = 1;
    } else {
        signX = -1;
        x = -x;
    }
    if (y >= 0) {
        signY = 1;
    } else {
        signY = -1;
        y = -y;
    }
    int dead = (s8)threshold;
    if (x <= dead) {
        x = 0;
    } else {
        x -= dead;
    }
    if (y <= dead) {
        y = 0;
    } else {
        y -= dead;
    }
    if (x == 0 && y == 0) {
        *py = 0;
        *px = 0;
        return;
    }
    f32 fx = (f32)x;
    f32 fy = (f32)y;
    if (inner * fy <= inner * fx) {
        f32 edge = inner * fx + fy * (outer - inner);
        if (inner * outer < edge) {
            fx = fx * (inner * outer) / edge;
            fy = fy * (inner * outer) / edge;
        }
    } else {
        f32 edge = inner * fy + fx * (outer - inner);
        if (inner * outer < edge) {
            fx = fx * (inner * outer) / edge;
            fy = fy * (inner * outer) / edge;
        }
    }
    if (round != 0) {
        f32 angle = (f32)atan2(fy, fx);
        f32 corner = (f32)sqrt(outer * outer / 2.0f);
        f32 across = std::fabs(angle - 0.7853982f) / 0.7853982f;
        f32 fromCorner = 1.0f - across;
        f32 cornerRatio = corner / inner;
        f32 scale = fromCorner * (cornerRatio - 1.0f) + 1.0f;
        fx *= scale;
        fy *= scale;
    }
    int rx;
    if (fx > 0.0f) {
        rx = (int)(0.5f + fx);
    } else {
        rx = (int)(fx - 0.5f);
    }
    *px = signX * rx;
    int ry;
    if (fy > 0.0f) {
        ry = (int)(0.5f + fy);
    } else {
        ry = (int)(fy - 0.5f);
    }
    *py = signY * ry;
}

void byteDecrementClamped(u8* value, u8 decrement, u8 limit) {
    u8 current = *value;
    if (current <= decrement) {
        *value = 0;
        return;
    }
    current -= decrement;
    *value = current;
    if (current > limit) {
        *value = limit;
    }
}

void padApplyExtensionDeadzones(void*, sWiiRemoteState* state, int) {
    if (state->mDevType == 1) {
        padApplyStickDeadzone(&state->mNunchukStickX, &state->mNunchukStickY, 72.0f, 40.0f, 15, 1);
    }
    if (state->mDevType == 2) {
        padApplyStickDeadzone(&state->mClassicStickLX, &state->mClassicStickLY, 72.0f, 40.0f, 15, 1);
        padApplyStickDeadzone(&state->mClassicStickRX, &state->mClassicStickRY, 59.0f, 31.0f, 15, 1);
        byteDecrementClamped(&state->mClassicTriggerL, 0x32, 0x96);
        byteDecrementClamped(&state->mClassicTriggerR, 0x32, 0x96);
    }
}

int padIsDevType3(void* handle) {
    return ((cWiiRemote*)handle)->mState.mbDevType3 != 0;
}

}

extern "C" {

void padEnableDpd(void* object) {
    KPADEnableDPD(0);
    ((cWiiRemote*)object)->mbDpdEnabled = 1;
}

void padDisableDpd(void* object) {
    KPADDisableDPD(0);
    ((cWiiRemote*)object)->mbDpdEnabled = 0;
}

int padIsDpdEnabled(void* object) {
    return ((cWiiRemote*)object)->mbDpdEnabled;
}

void wpadDisconnectChannels1To3() {
    WPADDisconnect(1);
    WPADDisconnect(2);
    WPADDisconnect(3);
}

int padCreateFreelist(u32 count) {
    int ok = 1;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, sizeof(cWiiRemote), count, 0, "cHardwarePad", 10);
    }
    gHardwarePadFreelist = pool;
    if (!pool) {
        ok = 0;
    }
    return ok;
}

void padDestroyFreelist() {
    if (gHardwarePadFreelist) {
        freelistDestroy(gHardwarePadFreelist, 1);
        gHardwarePadFreelist = 0;
    }
}

cWiiRemote* padConstructController(cWiiRemote* controller, u8 channel) {
    controller->mChannel = channel;
    initPadState(&controller->mState);
    controller->mDisconnectFrames = 0;
    controller->mReconnectFrames = 0;
    controller->mExtraButtons = 0;
#if BUILD_VERSION >= BW2_EU
    controller->mHomeButtonOnlyMask = 0;
#else
    controller->mbHomeButtonOnly = 0;
#endif
    memset(&controller->mState, 0, sizeof(sWiiRemoteState));
    padResetController(controller);
    return controller;
}

void padResetController(cWiiRemote* controller) {
    f32 z;
    f32 y;
    controller->mMotorRequest[0] = 0;
    controller->mMotorRequest[1] = 0;
    controller->mMotorRequest[2] = 0;
    controller->mMotorRequest[3] = 0;
    controller->mConnectionState = 4;
    if (padIsRemoteAttached(controller) == 0) {
        controller->mConnectionState = 4;
    }
    if (padIsExtensionAttached(controller) == 0) {
        controller->mConnectionState = 4;
    }
    f32 x = kVec3Zero.x;
    y = kVec3Zero.y;
    z = kVec3Zero.z;
    controller->mAcceleration.x = x;
    controller->mAcceleration.y = y;
    controller->mAcceleration.z = z;
    padEnableDpd(controller);
}

cWiiRemote* padDestructController(cWiiRemote* controller, int deleteFlag) {
    if (controller) {
        padSetMotorRequest(controller, 0, 0);
        padDisableDpd(controller);
        if (deleteFlag > 0) {
            freelistRelease(gHardwarePadFreelist, controller);
        }
    }
    return controller;
}

void padSetMotorRequest(cWiiRemote* controller, u8 a, u8 b) {
    controller->mMotorRequest[0] = b;
    controller->mMotorRequest[1] = a;
    controller->mMotorRequest[2] = 1;
}

}

