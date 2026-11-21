// Base of the two ADPCM stream voices (cStereoAdpcmStream: two voices, cMonoAdpcmStream: one). Vtable holds the destructor and
// eleven null slots.
#ifndef GAME_CADPCMSTREAM_H
#define GAME_CADPCMSTREAM_H

#include "game/gtypes.h"
#include "game/cMemTag.h"
#include "game/sAllocHeader.h"

extern cMemTag gGameTag;

class cAdpcmStream {
public:
    cAdpcmStream();
    virtual ~cAdpcmStream();
    virtual void createPools() = 0;
    virtual void destroyPools() = 0;
    virtual void update() = 0;
    virtual void updateVoices() = 0;
    virtual void setVolume(f32) = 0;
    virtual void setVoiceFlags(int) = 0;
    virtual int getVoiceFlags() = 0;
    virtual void setMixLevel(u16, u16) = 0;
    virtual u16 getMixLevel(u16) = 0;
    static void* operator new(unsigned long size) {    // as cStreamPlayer's
        void* block = heapAllocWithHeader(gGameTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  int mState;                                  // 4: playing, 0: stopped
  int mCommand;                                // 1: start, 2: stop
  u8 mFlag;                                    // set by's argument
  u8 mPaused;                                  // sets, clears
  u8 mHold;                                    // set while the first blocks load; resume leaves a held voice paused
};

#endif
