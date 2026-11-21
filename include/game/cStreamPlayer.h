// The stream player: one mono stream and two stereo ones (the
// first stereo one carries the ambience, the second the music),
// and a stack of the sources that asked for pause or hold.
#ifndef GAME_CSTREAMPLAYER_H
#define GAME_CSTREAMPLAYER_H

#include "game/cMemTag.h"
#include "game/sAllocHeader.h"

class cMusicPlaylist;

class cAdpcmStream;
class cFxStringBuf;
class cStereoStreamBlock;
struct sPoolNode;
struct sStreamBlockCall;

extern cMemTag gGameTag;

class cMonoAdpcmStream;
class cStereoAdpcmStream;

class cStreamPlayer {
public:
    cStreamPlayer();
    virtual ~cStreamPlayer();
    static void* operator new(unsigned long size) {
        void* block = heapAllocWithHeader(gGameTag.mValue, size, 0);
        ((sAllocHeader*)block)[-1].mConstructed = 1;
        return block;
    }
    static void operator delete(void* object) {
        heapMarkBlockReleased(object);
    }

  cMonoAdpcmStream* mMono;
  cStereoAdpcmStream* mStereoA;
  cStereoAdpcmStream* mStereoB;
  f32 mVolume;
  f32 mAmbienceVolume;
  f32 mField18;
  s8 mStack[8];                                // the flags of the pause requests, indexed by priority
  u8 mDepth;
  f32 mField28;
  f32 mField2C;
  u8* mSilence;                               // 0x5000 zeroed bytes: what a block without a read plays
};

extern "C" {
void streamPlayerSetStereoBVolume(cStreamPlayer*, f32);
int streamPlayerIsStereoAReady(cStreamPlayer* player);  // the base's slot 22 returns it (the player is ready)
void audioResume();
void audioSuspend();
f32 streamVolumeToDecibels(cStreamPlayer* player, f32 volume);
int heapGetAllocationHeap(void* object);
int stereoStreamCopyBlock(cStereoAdpcmStream* self, cStereoStreamBlock* block);
int stereoStreamOpenFiles(cStereoAdpcmStream* stream, cFxStringBuf file1, cFxStringBuf file2, f32 startPercent);
int stereoStreamSetUpVoices(cStereoAdpcmStream* self, cStereoStreamBlock* block);
int streamPlayerIsStereoAFinished(cStreamPlayer* player);
int streamPlayerPauseAllPush(cStreamPlayer* player);
int streamPlayerPauseMonoStereoAPush(cStreamPlayer* player);
int streamPlayerPauseStereoAPush(cStreamPlayer* player);
int streamPlayerPauseStereoStopMonoPush(cStreamPlayer* player);
int streamPlayerPlayStereoB(cStreamPlayer* player, cFxStringBuf file1, cFxStringBuf file2);
int streamPlayerPushPausedState(cStreamPlayer* player);
int streamPlayerResumeAllPush(cStreamPlayer* player);
int streamPlayerResumeStereoPush(cStreamPlayer* player);
void nameTableAdvanceGlobal();
void poolNodeInit(sPoolNode* node, sPoolNode* next, sPoolNode* prev, void* owner, u32 size);
void stereoStreamAppendBlock(cStereoAdpcmStream* self, cStereoStreamBlock* block);
void stereoStreamBlockCopiedCallback(void* arg);
void stereoStreamCopyReadyBlocks(cStereoAdpcmStream* self);
void stereoStreamFinishBlockCopy(sStreamBlockCall* call);
void stereoStreamPause(cStereoAdpcmStream* self);
void stereoStreamQueueBlock(cStereoAdpcmStream* self, int fileLeft, int fileRight, u32 offset, int size, u32 aramLeft, u32 aramRight, int flag);
void stereoStreamQueueBlockReads(cStereoAdpcmStream* self, cStereoStreamBlock* block);
void stereoStreamQueueNextPart(cStereoAdpcmStream* self, u32 flag);
void stereoStreamReleaseBlocks(cStereoAdpcmStream* self);
void stereoStreamReleaseStartedBlocks(cStereoAdpcmStream* self);
void stereoStreamResume(cStereoAdpcmStream* self);
void stereoStreamStartVoices(cStereoAdpcmStream* self);
void stereoStreamStop(cStereoAdpcmStream* self);
void streamPlayerAXCallback();
void streamPlayerApplyPausedMask(cStreamPlayer* player, int flags);
void streamPlayerCreateStreams(cStreamPlayer* player);
void streamPlayerPauseAll(cStreamPlayer* player);
void streamPlayerPauseAllBase(cStreamPlayer* player);
void streamPlayerPauseMonoStereoA(cStreamPlayer* player);
void streamPlayerPauseMonoStereoABase(cStreamPlayer* player);
void streamPlayerPauseStereoABase(cStreamPlayer* player);
void streamPlayerPauseStereoStopMono(cStreamPlayer* player);
void streamPlayerPauseStereoStopMonoBase(cStreamPlayer* player);
void streamPlayerPlayStereoADeferred(cStreamPlayer* player, const char* path, const char* name, int flag);
void streamPlayerRemovePausedState(cStreamPlayer* player, s8 depth);
void streamPlayerResetPauseStack(cStreamPlayer* player);
void streamPlayerResumeAll(cStreamPlayer* player);
void streamPlayerResumeAllBase(cStreamPlayer* player);
void streamPlayerResumeStereo(cStreamPlayer* player);
void streamPlayerResumeStereoBase(cStreamPlayer* player);
void streamPlayerSetMonoVolume(cStreamPlayer* player, f32 volume);
void streamPlayerSetStereoBCallback(cStreamPlayer* player, void (*callback)());
void streamPlayerStartStereoAVoices(cStreamPlayer* player);
void streamPlayerStopAll(cStreamPlayer* player);
void streamPlayerStopStereoA(cStreamPlayer* player);
void streamPlayerUpdate(cStreamPlayer* player);
void streamPlayerUpdateFade(cStreamPlayer* player, int flag);
void streamPlayerUpdateStereoBDuck(cStreamPlayer* player);
void streamRequestStart(cAdpcmStream* stream, int flag);
void streamRequestStop(cAdpcmStream* stream);
void streamPlayerSetStereoAVolumeDb(void* object, f32 value);
int streamPlayerIsMonoFinished(void* sound);
int streamPlayerStartMono(void* sound, const char* file1, const char* file2, int a);
void streamPlayerStopMono(void* sound);
void streamPlayerSetStereoAVolume(cStreamPlayer* player, f32 volume);  // sets the ambience volume
int soundPlayStereoStreamA(void* sound, const char* file1, const char* file2, int a, int mode);
void soundCreateSampleLoader(u32 size);
void soundInitStreamPlayer();
void soundResetAll(int arg);
void soundSetListenerMatrix0(void* object);
void soundSetListenerMatrix1(void* object);
void soundSetViewListenerCount(int count);
void soundUpdateAll(int arg);
void streamPlayerEndMission();
void streamPlayerStartMission();
int streamPlayerIsStereoBFinished(void* sound);
int streamPlayerRestartStereoB(void* sound, const char* file1, const char* file2, f32 startPercent, int a);  // returns the open result as it is
void streamPlayerStopStereoB(void* sound);
}

extern cMusicPlaylist* gMusicPlaylist;

#endif
