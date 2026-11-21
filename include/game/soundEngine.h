// The functions of soundEngine.cpp that other files call.
#ifndef GAME_SOUNDENGINE_H
#define GAME_SOUNDENGINE_H

#include "game/gtypes.h"
#include "game/sAdpcmVoice.h"

class cFreelist;
class cStreamedAudioPlayerBase;

struct sVector4;

class cSample;
struct sSampleBank;
struct sVoiceSlot;

struct sVoice;

extern "C" {
void soundSetVoiceVolume(u32 handle, f32 volume);
void soundVoiceSetSlotVolume(sVoice* voice, f32 volume);
void soundCreateDefaultPlayer();
int soundAcquireAXVoiceForSlot(int slot, f32 volume);
sVoiceSlot* soundGetSlot(int slot);
void soundSlotSetLoopFlag(int, int);
void soundApplyAXOutputMode(int);
void soundBankReadSampleData(sSampleBank* bank, int file);
void soundCancelFadeOut();
void soundPauseSlot(int slot);
void soundProgramAXVoice(int slot, AXVPB* vpb, u32);
void soundResumeSlot(int slot);
void soundSetFullGainVolume(f32 volume);
void soundSetSlotPitch(int slot, f32 pitch);
void soundSetSlotSample(cSample* sample, u32 data, int slot);
void soundSetSlotSampleRate(u32, int);
void soundSetSlotVolumeAndPan(int slot, f32 volume, f32 pan);
void soundSetSlotVolumePanAndSpread(int slot, f32 volume, f32 pan, f32 spread);
void soundSetVolume14Bit(f32 volume);
void soundSlotClearBusy(int slot);
void soundSlotReleaseVoice(int slot, int lock);
void soundSlotRouteToWiimoteSpeaker(int slot, f32 volume);
void soundSlotSetVoice(int slot, sVoice* voice);
void soundSlotSetVoiceFaderMin(int slot);
void soundSlotStartAXVoice(int slot, int, int);
void soundSlotStopAXVoice(int slot);
void soundStartFadeOut(int value);
void soundUpdate();
void soundUpdateThunk();
void soundVoiceSetSlot(sVoice* voice, int slot);
f32 soundGetNearestListenerDistance(const sVector4* position);
int soundFindSlotForVoice(sVoice* voice);
int soundInit();
int soundVoiceGetPan(const sVoice* voice, f32* pan, f32* spread);
int soundVoiceIsSlotVolumeSet(sVoice* voice);
u32 soundGetSoundMode();
void soundVoiceAttachSample(sVoice*, cSample*);
void soundAXVoiceCallback(void* block);
void soundAllocateZeroBuffer();
void soundAramHeapFreeAll();
void soundBankDestroyAll();
void soundBankForgetSampleData(sSampleBank* bank);
void soundFreeStoppedAXVoices();
void soundPauseSlots();
void soundReset(int all);
void soundResumeSlots();
void soundSampleMarkReady(cSample* sample);
void soundSampleSetDataSize(cSample* sample, u32 size);
void soundStopAllAXVoices();
void soundStopIdleAXVoices();
void soundUpdateWiimoteSpeakerMix();
void soundVoiceClearSlot(sVoice* voice);
void soundVoiceEnd(sVoice* voice);
void soundVoiceEndAll();
void soundVoiceMarkEnded(sVoice* voice);
void soundVoiceUpdateGain(sVoice* voice);
void soundVoiceUpdateSlotVolumeAndPan(sVoice* voice);
void soundClearOwnerHandle(void* handle);
void soundSetVolume(f32 volume);
void soundPause();
void soundResume();
cSample* soundFindSample(const char* name);
int soundIsVoiceLooped(u32 handle);
int soundVolumeToTenthsDB(f32 volume);
u32 soundReleaseVoice(u32 handle, int);
u32 soundStartVoice(sVoice* voice, u32 tag, void* owner, cSample* sample, const sVector4* position, const f32* falloff, u32 flags, void (*callback)(void*), int userData, int, f32 gainScale, f32, f32, f32 remoteVolume);
void soundPinVoicePosition(u32 handle);
void soundSetListenerCount(u32 count);
}

extern cFreelist* gVoiceFreelist;  // the voice pool
extern cStreamedAudioPlayerBase* gAudioPlayer;  // the audio player (the instance its constructor sets)
extern u8 kVoicePoolNoReserve;  // nonzero: 0 elements stay reserved when a voice is taken, else 2

extern "C" {
// this unit
void soundSampleSetDspHeader(cSample* sample, void* __restrict source);
void soundSetSampleFilter(void* filter);
void soundVoiceSetPitch(u32 handle, f32 pitch);  // (voice, pitch)
}

#endif
