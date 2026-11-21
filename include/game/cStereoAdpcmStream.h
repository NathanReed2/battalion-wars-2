// An ADPCM stream over two voices: blocks of the two files are read into a
// chain of cStereoStreamBlock and copied to ARAM for the voices.
#ifndef GAME_CSTEREOADPCMSTREAM_H
#define GAME_CSTEREOADPCMSTREAM_H

#include "game/cAdpcmStream.h"
#include "game/sAdpcmVoice.h"
#include "game/cStreamLists.h"

class cStereoAdpcmStream : public cAdpcmStream {
public:
    cStereoAdpcmStream(u32 step, u32 startLeft, u32 startRight);
    virtual ~cStereoAdpcmStream();
    virtual void createPools();                                   // makes the two pools
    virtual void destroyPools();
    virtual void update();                                   // the per-frame state machine
    virtual void updateVoices();
    virtual void setVolume(f32 volume);
    virtual void setVoiceFlags(int flags);
    virtual int getVoiceFlags();
    virtual void setMixLevel(u16 index, u16 level);
    virtual u16 getMixLevel(u16 index);
    virtual int open(const char* dir, const char* name);
    virtual int openNext(const char* dir, const char* name);

  int mFile[4];                                // game file handles: 0 none
  u32 mPlayed;
  u32 mField24;
  u8 mField28;
  u8 mField29;
  u8 mField2A;
  sAdpcmVoice mVoiceLeft;
    sAdpcmVoice mVoiceRight;
  u32 mField12C;
  u32 mField130;
  cStereoStreamBlock* mQueue;                       // chain of the blocks in flight, oldest first
  cStereoStreamBlockList mBlocks;
  cStreamReadRangeList mRanges;
  void (*mCallback)();
};

#endif
