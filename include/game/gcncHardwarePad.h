// A GameCube controller port as the engine sees it (gcncHardwarePad): one object per channel from the freelist
// "gcncHardwarePad", made in cControllerState and read by the cheat code reader (cCheatCodeReader) and the
// UI.
#ifndef GAME_GCNCHARDWAREPAD_H
#define GAME_GCNCHARDWAREPAD_H

#include "game/gtypes.h"
#include "game/sVector3.h"
#include "game/cFreelist.h"
#include "revolution/PAD.h"

// What the freelist's slot holds per channel while a rumble is going.
struct sPadRumble {
  u32 mStartMs;
  s32 mCount;
};

class gcncHardwarePad {
public:
    gcncHardwarePad(u8);                                                // channel 0..3
    void Reset();
    int Update();                                                       // 0 when the pad answered, 4 when not
    bool IsConnected();                                                 // returns 1
    bool IsEnabled();                                                 // returns 1
    f32 GetButtonValue(int);                                            // button 0..19 -> 0..100
    u16 GetButtons();
    void ClampStatus(PADStatus*, int);                                 // dead zones of the four pads; circular

    static bool CreatePool(int);                                        // count of pads
    static void DestroyPool();
    static void Init();
    static void Shutdown();
    static void Recalibrate();
    static void StopRumble();
    static void ClampStick(s8*, s8*, s8, int, f32, f32);                // x, y, min, circular, max, inner
    static void ClampTrigger(u8*, u8, u8);                              // value, min, max
    static void operator delete(void* p) {                              // gives the element back to the pool
        if (p) {
            freelistRelease(sPool, p);
        }
    }

  sVector3 mAcceleration;                                         // set from the zero vector by reset
  PADStatus mStatus;                                      // the channel's last good PADStatus (12 bytes copied)
  u32 mExtraButtons;                                       // or-ed into mStatus.button by update
  u8 mRumbleStrength;                                      // 255 - it = share of the pulse that stays off
  u8 mRumbleLowStrength;
  u8 mRumbleRequested;                                     // update drives the motor and clears it
  u8 mbRumbleHard;
  u8 mChannel;
  u8 pad_21[3];
  s32 mState;                                              // 4 until the pad answers (reset), 0 when it did
  s32 mComboTime;                                          // ticks the reset combo was held
  u32 mLastTick;

    static PADStatus sStatus[4];                                       // PADRead's good entries, by channel
    static sPadRumble sRumble[4];
    static cFreelist* sPool;
    static u8 sComboMode;
    static const u32 sHalfSecondTicks;                                        // timer clock / 2, set at start-up
    static u32 sMissingMask;                                            // bit per pad that answered "none"
};

#endif
