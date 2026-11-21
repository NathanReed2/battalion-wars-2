// An ADPCM stream over one voice.
#ifndef GAME_CMONOADPCMSTREAM_H
#define GAME_CMONOADPCMSTREAM_H

#include "game/cAdpcmStream.h"
#include "game/sAdpcmVoice.h"
#include "game/cStreamLists.h"

class cMonoAdpcmStream : public cAdpcmStream {
public:
    cMonoAdpcmStream(u32 step, u32 start);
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
    virtual ~cMonoAdpcmStream();

  int mFile[2];
  u32 mPlayed;
  sAdpcmVoice mVoice;
  u32 mField9C;
    u32 mFieldA0;
    cMonoStreamBlock* mQueue;
    cMonoStreamBlockList mBlocks;
    cStreamReadRangeList mRanges;
};

#endif
