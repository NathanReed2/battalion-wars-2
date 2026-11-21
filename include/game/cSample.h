// A sound sample of the audio engine.
// cSoundBase refers to up to five of them and builds its own for the cached variations.
#ifndef GAME_CSAMPLE_H
#define GAME_CSAMPLE_H

#include "game/gtypes.h"

// cSample::mFlags
enum {
    SAMPLE_READY = 0x1,         // the data is resident
    SAMPLE_LOADING = 0x2,       // set when the header is read, cleared with SAMPLE_READY set
    SAMPLE_LOOPED = 0x4,        // a loop: played without random pitch or volume
    SAMPLE_HEADER = 0x8,        // set with the copy of the file's header
    SAMPLE_INVALID = 0x10       // unusable: cSoundBase::updateSamples drops it
};

class cSample {
public:
    cSample();                                  // DSP header cleared, no data
    ~cSample();
    static void* operator new(unsigned long);   // memory from the level's heap
    static void* operator new[](unsigned long);
    static void operator delete(void*);         // empty
    static void operator delete[](void*);       // empty

  u8 pad_00[0x60];
  char mName[0x20];        // the constructor clears the first byte; the stream builds the variation files from it
  u32 mFlags;
  u32 mDataSize;           // the data's length in bytes, set from the file header
  void* mData;             // the sample's data (cSoundBase::slotBuffer)
  f32 mDuration;
};

#endif
