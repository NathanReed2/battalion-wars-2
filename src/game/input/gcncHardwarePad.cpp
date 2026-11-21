// gcncHardwarePad: the GameCube controller port.
#include "game/gcncHardwarePad.h"
#include "game/cFreelist.h"
#include "game/sprite_calls.h"
#include "game/sFreelistSlot.h"
#include "game/net/os_types.h"
#include "game/msl_math_calls.h"
#include "revolution/PAD.h"
#include "MSL/cmath"
#include "MSL/assert.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 count);
double __fabs(double value);                                            // what fabs() maps to (MSL math.h)
}

extern const sVector3 kVec3Zero;

#define PAD_ALL_CHANNELS 0xF0000000                                     // the four channel bits
#define PAD_CHAN0_BIT 0x80000000                                        // the SDK's names (Pad.h)

// ---- statics ----

PADStatus gcncHardwarePad::sStatus[4];
sPadRumble gcncHardwarePad::sRumble[4];
cFreelist* gcncHardwarePad::sPool;
u8 gcncHardwarePad::sComboMode;
// the static initialiser sets this one
const u32 gcncHardwarePad::sHalfSecondTicks = (u32)(OS_TIMER_CLOCK * 0.5f);
u32 gcncHardwarePad::sMissingMask;

// Makes the freelist of count pads in a free slot of the freelist table; false when the table is full.
bool gcncHardwarePad::CreatePool(int count) {
    bool ok = true;
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(gcncHardwarePad), count, 0, "gcncHardwarePad", 10);
    }
    sPool = freelist;
    if (!freelist) {
        ok = false;
    }
    return ok;
}

void gcncHardwarePad::DestroyPool() {
    if (sPool) {
        freelistDestroy(sPool, 1);
        sPool = 0;
    }
}

gcncHardwarePad::gcncHardwarePad(u8 channel) {
    mChannel = channel;
    mComboTime = 0;
    mLastTick = 0;
    mExtraButtons = 0;
    memset(&mStatus, 0, sizeof(mStatus));
    Reset();
}

void gcncHardwarePad::Reset() {
    mRumbleStrength = 0;
    mRumbleLowStrength = 0;
    mRumbleRequested = 0;
    mbRumbleHard = 0;
    mState = 4;
    if (!IsEnabled()) {
        mState = 4;
    }
    if (!IsConnected()) {
        mState = 4;
    }
    mAcceleration = kVec3Zero;
}

void gcncHardwarePad::Init() {
    PADReset(PAD_ALL_CHANNELS);
    memset(sStatus, 0, sizeof(sStatus));
    memset(sRumble, 0, sizeof(sRumble));
    CreatePool(4);
}

void gcncHardwarePad::Shutdown() {
    Recalibrate();
    DestroyPool();
}

void gcncHardwarePad::Recalibrate() {
    PADRecalibrate(PAD_ALL_CHANNELS);
    StopRumble();
}

void gcncHardwarePad::StopRumble() {
    u32 commands[4] = {0, 0, 0, 0};
    PADControlAllMotors(commands);
    memset(sRumble, 0, sizeof(sRumble));
}

// Per frame. Channel 0 reads all four pads and keeps the good entries; every pad then copies its channel's entry, times
// the reset combo (START + B + X, or START + A with both triggers over 100) and drives its rumble motor.
int gcncHardwarePad::Update() {
    u32 delta;
    if (mChannel == 0) {
        sMissingMask = 0;
        PADStatus status[4] __attribute__((aligned(32)));
        PADRead(status);
        for (int i = 0; i < 4; i++) {
            if (status[i].triggerLeft > 190) {
                status[i].button |= 0x40;
            }
            if (status[i].triggerRight > 190) {
                status[i].button |= 0x20;
            }
        }
        ClampStatus(status, 1);
        for (int i = 0; i < 4; i++) {
            switch (status[i].err) {
            case 0:
                memcpy(&sStatus[i], &status[i], sizeof(PADStatus));
                break;
            case -1:
                sMissingMask |= PAD_CHAN0_BIT >> i;
                break;
            case PAD_ERR_NOT_READY:
            case PAD_ERR_TRANSFER:
                assert(!"pad transfer error");
                break;
            }
        }
    }
    if (sMissingMask & (PAD_CHAN0_BIT >> mChannel)) {
        mState = 4;
        PADReset(PAD_CHAN0_BIT >> mChannel);
    } else {
        mState = 0;
    }
    memcpy(&mStatus, &sStatus[mChannel], sizeof(PADStatus));
    mStatus.button |= mExtraButtons;
    if (mState == 0) {
        u8 mode = sComboMode;
        int triggers = mode ? 0 : 1;
        u32 combo;
        if (mode) {
            combo = 0x1100;
            if (mStatus.triggerLeft > 100 && mStatus.triggerRight > 100) {
                triggers = 1;
            }
        } else {
            combo = 0x1600;
        }
        if (combo == (mStatus.button & combo) && triggers) {
            if (mComboTime == 0) {
                mComboTime = 1;
                mLastTick = OSGetTick();
            } else {
                u32 now = OSGetTick();
                mComboTime += now - mLastTick;
                mLastTick = now;
            }
        } else {
            mComboTime = 0;
            mLastTick = 0;
        }
    }
    if (mRumbleRequested) {
        int pulse = 0;
        u32 ms = OSGetTick() / (OS_TIMER_CLOCK / 1000);
        if (mRumbleStrength) {
            f32 elapsed = 0.0f;
            delta = ms - sRumble[mChannel].mStartMs;
            if (delta) {
                elapsed = (f32)delta / 100.0f;
            }
            if ((255.0f - (f32)mRumbleStrength) / 255.0f < elapsed) {
                pulse = 1;
            }
        }
        if (!pulse) {
            if (sRumble[mChannel].mCount > 0 && sRumble[mChannel].mCount < 1) {
                PADControlMotor(mChannel, 1);
                sRumble[mChannel].mCount++;
            } else {
                PADControlMotor(mChannel, 0);
                sRumble[mChannel].mCount = 0;
            }
        } else {
            PADControlMotor(mChannel, 1);
            sRumble[mChannel].mStartMs = ms;
            sRumble[mChannel].mCount++;
        }
        mRumbleRequested = 0;
        mbRumbleHard = 0;
    }
    return mState;
}

bool gcncHardwarePad::IsConnected() {
    return true;
}

bool gcncHardwarePad::IsEnabled() {
    return true;
}

// Buttons 0..3 and 4..7 are the sticks and the analog inputs (0..100), 8..19 the keys (0 or 100).
f32 gcncHardwarePad::GetButtonValue(int button) {
    switch (button) {
    case 0:
        return (50.0f / 72.0f) * (72.0f + (f32)mStatus.stickX);
    case 1:
        return (50.0f / 72.0f) * (72.0f - (f32)mStatus.stickY);
    case 2:
        return (59.0f + (f32)mStatus.substickX) * (50.0f / 59.0f);
    case 3:
        return (59.0f - (f32)mStatus.substickY) * (50.0f / 59.0f);
    case 4:
        return 0.6666667f * (f32)mStatus.triggerLeft;
    case 5:
        return 0.6666667f * (f32)mStatus.triggerRight;
    case 6:
        return (f32)mStatus.analogA * (100.0f / 255.0f);
    case 7:
        return (f32)mStatus.analogB * (100.0f / 255.0f);
    case 8:
        return (mStatus.button & 0x0001) ? 100.0f : 0.0f;
    case 9:
        return (mStatus.button & 0x0002) ? 100.0f : 0.0f;
    case 10:
        return (mStatus.button & 0x0004) ? 100.0f : 0.0f;
    case 11:
        return (mStatus.button & 0x0008) ? 100.0f : 0.0f;
    case 12:
        return (mStatus.button & 0x0010) ? 100.0f : 0.0f;
    case 13:
        return (mStatus.button & 0x0020) ? 100.0f : 0.0f;
    case 14:
        return (mStatus.button & 0x0040) ? 100.0f : 0.0f;
    case 15:
        return (mStatus.button & 0x0100) ? 100.0f : 0.0f;
    case 16:
        return (mStatus.button & 0x0200) ? 100.0f : 0.0f;
    case 17:
        return (mStatus.button & 0x0400) ? 100.0f : 0.0f;
    case 18:
        return (mStatus.button & 0x0800) ? 100.0f : 0.0f;
    case 19:
        return (mStatus.button & 0x1000) ? 100.0f : 0.0f;
    }
    return 0.0f;
}

u16 gcncHardwarePad::GetButtons() {
    return mStatus.button;
}

// Nintendo's ClampStick in floats: dead zone min, the octagon of the gate (max, inner) and, when circular, a pull
// towards the circle.
void gcncHardwarePad::ClampStick(s8* px, s8* py, s8 min, int circular, f32 max, f32 inner) {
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
    if (x <= min) {
        x = 0;
    } else {
        x -= min;
    }
    if (y <= min) {
        y = 0;
    } else {
        y -= min;
    }
    if (x == 0 && y == 0) {
        *py = 0;
        *px = 0;
        return;
    }
    f32 fx = (f32)x;
    f32 fy = (f32)y;
    if (inner * fy <= inner * fx) {
        f32 d = inner * fx + fy * (max - inner);
        if (inner * max < d) {
            fx = fx * (inner * max) / d;
            fy = fy * (inner * max) / d;
        }
    } else {
        f32 d = inner * fy + fx * (max - inner);
        if (inner * max < d) {
            fx = fx * (inner * max) / d;
            fy = fy * (inner * max) / d;
        }
    }
    if (circular) {
        f32 angle = (f32)atan2(fy, fx);
        f32 diagonal = (f32)sqrt(max * max / 2.0f);
        f32 absAngleDelta = std::fabs(angle - 0.7853982f);
        f32 delta = 1.0f - absAngleDelta / 0.7853982f;
        f32 diagonalOverInner = diagonal / inner;
        f32 scale = delta * (diagonalOverInner - 1.0f) + 1.0f;
        fx *= scale;
        fy *= scale;
    }
    int rx = fx > 0.0f ? (int)(0.5f + fx) : (int)(fx - 0.5f);
    *px = signX * rx;
    int ry = fy > 0.0f ? (int)(0.5f + fy) : (int)(fy - 0.5f);
    *py = signY * ry;
}

// Nintendo's ClampTrigger: nothing below min, then up to max.
void gcncHardwarePad::ClampTrigger(u8* value, u8 min, u8 max) {
    if (*value <= min) {
        *value = 0;
        return;
    }
    *value -= min;
    if (*value > max) {
        *value = max;
    }
}

void gcncHardwarePad::ClampStatus(PADStatus* status, int circular) {
    for (int i = 0; i < 4; i++) {
        if (status->err == 0) {
            ClampStick(&status->stickX, &status->stickY, 15, circular, 72.0f, 40.0f);
            ClampStick(&status->substickX, &status->substickY, 15, circular, 59.0f, 31.0f);
            ClampTrigger(&status->triggerLeft, 30, 150);
            ClampTrigger(&status->triggerRight, 30, 150);
        }
        status++;
    }
}
