// The state of one AX voice that plays an ADPCM stream, with the AXPBADPCM
// block (AXSetVoiceAdpcm) and the AXPBADPCMLOOP block (AXSetVoiceAdpcmLoop).
#ifndef GAME_SADPCMVOICE_H
#define GAME_SADPCMVOICE_H

#include "game/gtypes.h"

class cMonoAdpcmStream;
class cMonoStreamBlock;
class cSample;
class cSampleLoader;
struct sSampleRead;
struct sStreamBlockCall1;

typedef struct _AXVPB AXVPB;

struct sAdpcmVoice {
    sAdpcmVoice(u32 step, u32 start);       // start is the ARAM address
  u32 mStep;                   // the constructor's second argument; the offsets below are multiples of it
  u32 mByte[4];               // start + n * mStep: the four parts of the stream in memory
  u32 mNibble[4];              // the same in nibbles: 2 * start + 2, then 2 * mByte[n], the last one minus 1
  AXVPB* mVoice;
  u8 mAdpcm[0x28];
  u16 mLoopPredScale;
  u16 mLoopYn1;
  u16 mLoopYn2;
  u8 pad_56[2];
  u32 mField58;
  u32 mField5C;
  int mPhase;                  // 0-3, the buffer being played
  u32 mLastPosition;           // the current address at the last update
  u8 mReload;
  u8 pad_69[3];
  int mVolume;
  u32 mFlags;                  // bit 0: audible
  u16 mMixLevel[4];
  u8 mMixDirty;
  u8 pad_7D[3];
};

extern "C" {
bool sampleLoaderInitAllocator(cSampleLoader* loader);
int adpcmVoiceAcquireAndSetUp(sAdpcmVoice* voice, const void* data, int header, int pan);
int monoStreamSetUpVoiceAndCopyBlock(cMonoAdpcmStream* self, cMonoStreamBlock* block);
int sampleLoaderStartReadFile(cSampleLoader* loader, cSample* sample, void* buffer, int file, int ownsFile);
int sampleReadBegin(sSampleRead* read, int file, u32 size, cSample* sample, void* buffer, int ownsFile);
void adpcmVoiceApplyFader(sAdpcmVoice* voice);
void adpcmVoiceDropCallback(void* voice);
void adpcmVoiceSetLoopPredScale(sAdpcmVoice* voice, u16 value);
void adpcmVoiceSetMixLevel(sAdpcmVoice* voice, u16 index, u32 level);
void adpcmVoiceSetUpFirstPartLoop(sAdpcmVoice* voice, u32 offset);
void adpcmVoiceSetUpSecondPartLoop(sAdpcmVoice* voice, u32 offset);
void adpcmVoiceSetVolume(sAdpcmVoice* voice, f32 volume);
void adpcmVoiceUpdate(sAdpcmVoice* voice);
void adpcmVoiceUpdateRemoteMix(sAdpcmVoice* voice);
void adpcmVoiceReadHeader(sAdpcmVoice*, const void*, int);
void monoStreamAppendBlock(cMonoAdpcmStream* self, cMonoStreamBlock* block);
void monoStreamBlockCopiedCallback(void* arg);
void monoStreamCopyReadyBlocks(cMonoAdpcmStream* self);
void monoStreamFinishBlockCopy(sStreamBlockCall1* call);
void monoStreamPause(cMonoAdpcmStream* self);
void monoStreamQueueBlock(cMonoAdpcmStream* self, int file, u32 offset, u32 size, u32 start, int flag);
void monoStreamQueueBlockRead(cMonoAdpcmStream* self, cMonoStreamBlock* block);
void monoStreamQueueNextPart(cMonoAdpcmStream* self, u32 flag);
void monoStreamReleaseBlocks(cMonoAdpcmStream* self);
void monoStreamReleaseStartedBlocks(cMonoAdpcmStream* self);
void monoStreamResume(cMonoAdpcmStream* self);
void monoStreamStop(cMonoAdpcmStream* self);
void monoStreamWaitBlock(cMonoStreamBlock* block);
void sampleLoaderCreate(u32 size);
void sampleLoaderDestroy();
void sampleLoaderInitHeap(cSampleLoader* loader, u32 size);
void sampleReadDoneCallback(sSampleRead* read);
void sampleReadFinish(sSampleRead* read);
void sampleReadPoll(sSampleRead* read);
void sampleReadReset(sSampleRead* read);
int sampleLoaderIsReading(void* loader);  // (loader) busy
int sampleLoaderStartRead(void* loader, cSample* sample, void* buffer, const char* path, const char* name);
u32 sampleLoaderGetUsed(void* loader);  // (loader) the bytes of its heap in use
void sampleLoaderPollRead(void* loader);
void* sampleLoaderAlloc(void* loader, u32 size);
}

extern void* gSampleLoader;  // the sample loader (sAdpcmVoice)

#endif
