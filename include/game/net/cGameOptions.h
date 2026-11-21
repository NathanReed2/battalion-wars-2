// Game options block (16 bytes): three volume bytes, a flag half word (16:9 and sound mode bits) and two words. One lives
// in the save-data object and one in each save profile.
#ifndef GAME_CGAMEOPTIONS_H
#define GAME_CGAMEOPTIONS_H

#include "game/gtypes.h"

class cGameOptions {
public:
    cGameOptions();
    void init(bool apply);
    void applyVolume0();            // (volume byte to float)
    void applyVolume1();
    void applyVolume2();
    void reserved0();
    void reserved1();
    void reserved2();
    void refreshRumble();
    void reserved4();
    void reserved5();
    void readAspect();
    void applyAspect();
    void applyRumble();
    void readSoundMode();
    void applySound();
    void resetLanguage();
    void applyAll();

    u8 soundMode() const {
        if (mFlags & 0x20) {
            return 2;
        }
        return (mFlags >> 4) & 1;
    }

  u8 mVolume0;         // 25 by default
  u8 mVolume1;
  u8 mVolume2;
    union {
        u16 mFlags;                 // 0x08 16:9, 0x10 stereo, 0x20 surround (3 by default)
        struct {
            u16 pad : 7;
            u16 mbNoAutoFollow : 1;    // bit 8 (0x100) of the flags
            u16 pad2 : 2;
            u16 surround : 1;
            u16 stereo : 1;
            u16 wide : 1;
            u16 low : 3;
        } mBits;
    };
  u32 mLanguage;                   // language
  u32 mRumble;         // Lua SetFieldToggle / GetFieldToggle
};

#endif
