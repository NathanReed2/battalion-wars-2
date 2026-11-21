// The audio engine (sample banks, voices, the AX mixer slots) and the sound-file loader.
#include "game/version.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/cGameFile.h"
#include "game/sVoice.h"
#include "game/sVoiceSlot.h"
#include "game/sAxChannel.h"
#include "game/sSampleBank.h"
#include "game/sDspHeader.h"
#include "game/cSample.h"
#include "game/cBlockAllocator.h"
#include "game/cMatrix4x4.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cCompoundFileLoader.h"
#include "game/gamefile_calls.h"
#include "game/net/libc.h"
#include "game/net/placement_new.h"
#include "game/kuju_ps.h"
#include "game/gx_fifo.h"
#include "game/cViewer.h"
#include "game/sUV16.h"
#include "revolution/GX.h"
#include "game/sGraphicsState.h"
#include "game/sLanguageText.h"
#include "game/msl_math_calls.h"
#include "game/gxTevCache.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "revolution/GX.h"
#include "revolution/AI.h"
#include "revolution/AX.h"
#include "revolution/DVD.h"
#include "revolution/MTX.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/sHeapArena.h"
#include "game/engine_core_calls.h"
#include "game/camera_fade_calls.h"
#include "game/texture_layer_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/wiimoteSpeaker.h"
#include "game/soundEngine.h"
#include "game/net/cBackgroundThread.h"
#include "game/drawState.h"
#include "game/sSprite.h"
#include "game/video.h"
#include "game/cHardwarePad.h"

extern "C" {
void OSReport(const char*, ...);
// AX / MIX functions the SDK headers do not declare.
void AXSetVoiceSrcRatio(AXVPB* vpb, f32 ratio);
void MIXInitChannel(AXVPB* vpb, u32 mode, int input, int auxA, int auxB, int auxC, int pan, int span, int fader);
void MIXUpdateSettings();
int stricmp(const char* a, const char* b);
char* strrchr(const char* string, int c);
double log10(double x);
int strnicmp(const char* a, const char* b, int length);
char* strstr(const char* haystack, const char* needle);
int printf(const char* format, ...);
int AICheckInit();
void MIXInit();
void MIXSetPan(AXVPB* vpb, int pan);
void MIXSetSPan(AXVPB* vpb, int span);
void AXSetVoiceType(AXVPB* vpb, u16 type);
void AXSetVoiceAdpcm(AXVPB* vpb, const AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* vpb, const AXPBADPCMLOOP* loop);
void AXSetVoiceSrcType(AXVPB* vpb, u32 type);
void AXSetVoiceSrc(AXVPB* vpb, AXPBSRC* src);
}

// Functions of other files.
extern "C" {
// only delete[] calls this (soundBankDestruct)
void __destroy_new_array3(void* array, void (*destructor)(void*, int), void (*deleteArray)(void*), int);
void MIXReleaseChannel(AXVPB* vpb);
void MIXSetFader(AXVPB* vpb, int volume);
void MIXSetSoundMode(u32 mode);
}

extern f32 gScreenSize[];
extern u8 kColourByteBlack[4];                      // the clear colour
extern s32 gDrawLayerCount;                        // number of draw layers
extern GXRenderModeObj* gRenderMode;               // the render mode in use

extern f32 gScreenSizeCopy[];                      // [1]: the font's vertical position (the screen's first value)
extern s32 gCurrentMemoryFrame;                        // heap of the level being set up (1 or 2)
extern u32 gFrameCounter;
extern f32 gVideoFrameSeconds;
extern u32 gRetracesPerFrame;

u32 gListenerCount = 1;                           // number of listeners
f32 gSoundFade = 1.0f;
cMatrix4x4 gListenerViewMatrices[2];                     // the listeners' view matrices
sVoiceSlot gVoiceSlots[96];
cBlockAllocator gSampleAramHeap;
f32 gAxVoicePitches[228];                          // the pitch last given to each AX voice
// The release history of the voices.
struct sVoiceRecord {
  sVoice* mpVoice;
  u32 mTag;
  cSample* mpSample;
  u32 mTime;
};
sVoiceRecord gVoiceReleaseHistory[32];
// unused
u32 sSoundUnused1;
u32 sSoundUnused2;
#if BUILD_VERSION >= BW2_JP
u32 sSoundUnusedJ1;
u32 sSoundUnusedJ2;
#endif
cStreamedAudioPlayerBase* gAudioPlayer;                     // the audio player (the instance its constructor sets)
u32 sSoundUnused3;
u32 sSoundUnused4;
u32 sSoundUnused5;
u32 sSoundUnused6;
u32 sSoundUnused7;
u32 sSoundUnused8;
u32 sSoundUnused9;
u8 sDefaultAudioPlayerStorage[8];                             // storage of the default audio player (soundCreateDefaultPlayer constructs it)
cFreelist* gSampleBankFreelist;                        // "Sample Banks"
sSampleBank* sSampleBankList;                      // the loaded banks, newest first
void* sSampleFilter;
u32 sVoiceReleaseHistoryIndex;                               // next entry of the release history
cFreelist* gVoiceFreelist;                        // the voice pool
sVoice* sLiveVoiceList;                           // the live voices, newest first
u8 gSoundGamePaused;
f32 sVolume14Bit;
f32 sMasterVolume;
f32 sFullGainVolume;
f32 sGroupVolumeCurrent;
f32 sGroupVolumeTarget;
const cMatrix4x4* sListenerMatrices[2];              // the listeners' matrices
int sAxOutputMode;
void* sZeroBuffer;
u32 sZeroBufferPhysicalAddress;
u8 kVoicePoolNoReserve;                                // nonzero: the voice pool takes from its first list (read by the units that play voices)
int sVoiceSlotCursor;
sAxChannel* sAxChannels;                       // 96 AX voice records
u8 sFadeOutActive;
s32 sFadeOutFrames;
s32 sFadeOutElapsed;
u8 gSoundSlotsPaused;
u32 sPauseCount;
u8 sSoundForceMixMode;

static inline f32 Min(f32 a, f32 b) {
    return (a - b) >= 0.0f ? b : a;
}

// the larger and the smaller of a and b by their difference
static inline f32 largerOf(f32 a, f32 b) {
    f32 d = a - b;
    return d >= 0.0f ? a : b;
}

static inline f32 smallerOf(f32 a, f32 b) {
    f32 d = a - b;
    return d >= 0.0f ? b : a;
}

// The volume of the voices without VOICE_FULL_GAIN moves towards the target, a quarter of a frame's duration at a time
static inline void stepGroupVolume(const f32& target) {
    f32 current = sGroupVolumeCurrent;
    if (current != target) {
        f32 step = 0.5f * (gVideoFrameSeconds * (f32)gRetracesPerFrame) / 0.25f;
        if (current > target) {
            sGroupVolumeCurrent = largerOf(current - step, sGroupVolumeTarget);
        } else {
            sGroupVolumeCurrent = smallerOf(sGroupVolumeTarget, current + step);
        }
    }
}

static inline sVoice* voiceOf(u32 handle) {
    return (sVoice*)handle;
}

// A voice that keeps playing where it is takes a copy of its position (the owner's may go away).
static inline void pinPosition(sVoice* voice) {
    if (voice->mpPosition) {
        u32 flags = voice->mFlags;
        psCopyVec4(&voice->mPosition, voice->mpPosition);
        voice->mpPosition = &voice->mPosition;
        voice->mFlags = flags | VOICE_PINNED;
    }
}

// The loader's sample filter: says by the name of a sample whether it is left out.
class cSampleFilter {
public:
    virtual int skips(const char* name) = 0;
};

cStreamedAudioPlayerBase::cStreamedAudioPlayerBase() {
    mValue = 0;
    gAudioPlayer = this;
}

cStreamedAudioPlayerBase::~cStreamedAudioPlayerBase() {
    gAudioPlayer = 0;
}

extern "C" void soundCreateDefaultPlayer() {
    new (sDefaultAudioPlayerStorage) cStreamedAudioPlayerBase;
}

bool cStreamedAudioPlayerBase::playStereoStream(const char*, const char*) {
    return false;
}

void cStreamedAudioPlayerBase::startStereoVoices() {}

void cStreamedAudioPlayerBase::stopStereo() {}

int cStreamedAudioPlayerBase::isStereoReady() {
    return 1;
}

int cStreamedAudioPlayerBase::isStereoFinished() {
    return 1;
}

void cStreamedAudioPlayerBase::pauseAll() {}

void cStreamedAudioPlayerBase::pauseStereoA() {}

void cStreamedAudioPlayerBase::pauseMonoAndStereoA() {}

void cStreamedAudioPlayerBase::resumeAll() {}

void cStreamedAudioPlayerBase::pauseStereoAndStopMono() {}

void cStreamedAudioPlayerBase::resumeStereo() {}

int cStreamedAudioPlayerBase::pushPauseAll() {
    return -1;
}

int cStreamedAudioPlayerBase::pushPauseStereoA() {
    return -1;
}

int cStreamedAudioPlayerBase::pushPauseMonoAndStereoA() {
    return -1;
}

int cStreamedAudioPlayerBase::pushResumeAll() {
    return -1;
}

int cStreamedAudioPlayerBase::pushPauseStereoAndStopMono() {
    return -1;
}

int cStreamedAudioPlayerBase::pushResumeStereo() {
    return -1;
}

void cStreamedAudioPlayerBase::removePausedState(s8) {}

float cStreamedAudioPlayerBase::getVolumeScale() {
    return 1.0f;
}

// ---- sample banks ----

extern "C" {

int soundBankCreateFreelist(u32 count) {
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, 0xC, count, 0, "Sample Banks", 10);
    }
    gSampleBankFreelist = pool;
    if (pool) {
        sSampleBankList = 0;
        return 1;
    }
    return 0;
}

void soundSetSampleFilter(void* filter) {
    sSampleFilter = filter;
}

static inline int nextChunk(int file, cChunkHeader* header) {
    return gameFileReadChunkHeader(&file, header);
}

void gameFileReadNextChunkWords(int file, cChunkHeader* header, void* buffer) {
    nextChunk(file, header);
    readGameFileWords(file, buffer, header->mSize);
}

void soundBankReadSampleTable(sSampleBank* bank, int file) {
    u32 count;
    cChunkHeader header;
    gameFileReadNextChunkWords(file, &header, &count);
    u32 n = count;
    bank->mCount = n;
    bank->mpSamples = new cSample[n];
    soundBankReadSampleData(bank, file);
}

sSampleBank* soundBankConstruct(sSampleBank* bank, int file) {
    bank->mCount = 0;
    bank->mpSamples = 0;
    soundBankReadSampleTable(bank, file);
    bank->mpNext = sSampleBankList;
    sSampleBankList = bank;
    return bank;
}

}

extern "C" sSampleBank* soundBankDestruct(sSampleBank* bank, int deleteBank) {
    if (bank) {
        if (bank->mpSamples) {
            soundBankForgetSampleData(bank);
            delete[] bank->mpSamples;
            bank->mpSamples = 0;
        }
        bank->mCount = 0;
        sSampleBank* prev = sSampleBankList;
        if (prev == bank) {
            sSampleBankList = bank->mpNext;
        } else {
            while (prev && prev->mpNext != bank) {
                prev = prev->mpNext;
            }
            if (prev->mpNext == bank) {
                prev->mpNext = bank->mpNext;
            }
        }
        if (deleteBank > 0) {
            freelistRelease(gSampleBankFreelist, bank);
        }
    }
    return bank;
}

extern "C" {

cSample* soundBankFindSample(sSampleBank* bank, const char* name) {
    for (u32 i = 0; i < bank->mCount; i++) {
        if (stricmp(name, bank->mpSamples[i].mName) == 0) {
            return &bank->mpSamples[i];
        }
    }
    return 0;
}

cSample* soundFindSample(const char* name) {
    cSample* sample = 0;
    for (sSampleBank* bank = sSampleBankList; bank && !sample; bank = bank->mpNext) {
        sample = soundBankFindSample(bank, name);
    }
    return sample;
}

void soundBankDestroyAll() {
    sSampleBank* bank = sSampleBankList;
    while (bank) {
        sSampleBank* next = bank->mpNext;
        soundBankDestruct(bank, 1);
        bank = next;
    }
    sSampleBankList = 0;
}

// ---- voices ----

int soundVoiceCreateFreelist(u32 count) {
    int ok = 1;
    cFreelist* pool = (cFreelist*)findFreeSlot();
    if (pool) {
        pool = freelistCreate(pool, sizeof(sVoice), count, 0, "Sound Instances", 10);
    }
    gVoiceFreelist = pool;
    if (pool) {
        sLiveVoiceList = 0;
    }
    if (!pool) {
        ok = 0;
    }
    return ok;
}

void soundPinVoicePosition(u32 handle) {
    sVoice* voice = voiceOf(handle);
    sVector4* position;
    sVector4* source;
    if (voice->mFlags & VOICE_PINNED) {
        return;
    }
    u32 flags = voice->mFlags;
    if ((source = voice->mpPosition) != 0) {
        position = &voice->mPosition;
        psCopyVec4(position, source);
        voice->mpPosition = position;
        voice->mFlags = flags | VOICE_PINNED;
    }
}

void soundClearOwnerHandle(void* handle) {
    sVoice* voice = (sVoice*)handle;
    if (voice->mpOwner && *voice->mpOwner == (u32)voice) {
        *voice->mpOwner = 0;
    }
}

int soundIsVoiceLooped(u32 handle) {
#if BUILD_VERSION >= BW2_EU
    // EU: a voice whose sample was freed (poisoned 0xDEADBEEF) counts as having none
    sVoice* voice = voiceOf(handle);
    if (voice->mpSample == (cSample*)0xDEADBEEF) {
        voice->mpSample = 0;
    }
    cSample* sample = voice->mpSample;
#else
    cSample* sample = voiceOf(handle)->mpSample;
#endif
    if (sample == 0) {
        return 0;
    }
    return (sample->mFlags >> 2) & 1;
}

f32 soundGetNearestListenerDistance(const sVector4* position) {
    f32 nearest = 3.402823466e+38f;
    for (u32 i = 0; i < gListenerCount; i++) {
        const cMatrix4x4* listener = sListenerMatrices[i];
        if (listener) {
            sVector4 delta = psSub3(*position, *(const sVector4*)listener->m[3]);
            f32 distance = psLengthSq3(&delta);
            nearest = Min(distance, nearest);
        }
    }
    return sqrt(nearest);
}

void soundVoiceComputeListenerPan(const sVoice* __restrict voice, f32* pan, f32* spread) {
    sVector4 local;
    const cMatrix4x4* listener = &gListenerViewMatrices[0];
    if (voice->mpPosition) {
        psXformPoint(&local, voice->mpPosition, listener);
    } else {
        psCopyVec4(&local, &gOrigin);
    }
    if (local.x * local.x + local.z * local.z > 0.01f) {
        f32 angle = (f32)atan2(local.x, local.z);
        *pan = (f32)sin(angle);
        if (spread) {
            *spread = (f32)cos(angle);
        }
    } else {
        *pan = 0.0f;
        if (spread) {
            *spread = 1.0f;
        }
    }
}

void soundVoiceComputeMultiListenerPan(const sVoice* voice, f32* pan, f32* spread) {
    const cMatrix4x4* listener;
    const sVector4* position;
    f32 distance[2];
    f32 angle[2];
    f32 total = 0.0f;
    f32 mixed = 0.0f;
    u32 count = gListenerCount;
    for (u32 i = 0; i < count; i++) {
        sVector4 local;
        listener = &gListenerViewMatrices[(int)i];
        if ((position = voice->mpPosition) != 0) {
            psXformPoint(&local, position, listener);
        } else {
            psCopyVec4(&local, &gOrigin);
        }
        f32 squared = local.x * local.x + local.z * local.z;
        distance[i] = squared;
        total += squared;
        if (squared > 0.01f) {
            angle[i] = (f32)atan2(local.x, local.z);
        } else {
            angle[i] = 0.0f;
        }
    }
    for (u32 i = 0; i < count; i++) {
        mixed += (total - distance[i]) / total * angle[i];
    }
    *pan = (f32)sin(mixed);
    if (spread) {
        *spread = (f32)cos(mixed);
    }
}

void soundInitEmptyDspHeader(sDspHeader* header) {
    header->mSampleCount = 0;
    header->mNibbleCount = 0;
    header->mSampleRate = 44100;
    header->mLoopFlag = 0;
    header->mFormat = 0;
    header->mLoopStart = 2;
    header->mLoopEnd = 2;
    header->mCurrentAddress = 2;
    header->mGain = 0;
    header->mPredScale = 0;
    header->mHist1 = 0;
    header->mLoopPredScale = 0;
    header->mLoopHist1 = 0;
    header->mLoopHist2 = 0;
    for (int i = 0; i < 16; i++) {
        header->mCoef[i] = 0;
        header->mPad[i] = 0;   // clears 16 words, past the end of the header
    }
}

}

void* cSample::operator new(unsigned long size) {
    return heapAlloc(size, gCurrentMemoryFrame, 10);
}

void* cSample::operator new[](unsigned long size) {
    return heapAlloc(size, gCurrentMemoryFrame, 10);
}

void cSample::operator delete(void*) {}

void cSample::operator delete[](void*) {}

cSample::cSample() {
    soundInitEmptyDspHeader((sDspHeader*)this);
    mFlags = 0;
    mDataSize = 0;
    mData = 0;
    mDuration = 0.0f;
    mName[0] = 0;
}

cSample::~cSample() {}

// The 0x30-byte header at the start of a sound file ("DSPH").
struct sSoundFileHeader {
  u32 mTag;
  u8 pad_04[4];
  char mName[0x24];
  u32 mDataSize;
};

extern "C" {

void soundSampleSetName(cSample* sample, const char* name) {
    sample->mName[31] = 0;
    strncpy(sample->mName, name, 31);
    if (strrchr(sample->mName, '.')) {
        *strrchr(sample->mName, '.') = 0;
    }
}

void soundSampleSetDataSize(cSample* sample, u32 size) {
    sample->mDataSize = size;
}

void soundSampleSetData(cSample* sample, void* data) {
    if (data) {
        sample->mData = (void*)((u32)data - OS_BASE_CACHED);
    } else {
        sample->mData = 0;
    }
}

void soundSampleSetDuration(cSample* sample, f32 duration) {
    sample->mDuration = duration;
}

int soundSampleReadFileHeader(cSample* sample, int file) {
    sSoundFileHeader header;
    sample->mFlags = SAMPLE_LOADING;
    soundSampleSetData(sample, 0);
    gameFileReadSwap2WordsAt0And28(file, (u8*)&header, sizeof(header));
    if (header.mTag != 'DSPH') {
        getGameFile(file);
        return 0;
    }
    soundSampleSetName(sample, header.mName);
    u32 size = header.mDataSize;
    soundSampleSetDataSize(sample, (size - 0x41) & ~0x1F);
    return size;
}

int soundSampleCopyData(cSample* sample, void* source, void* buffer, void (*done)(void*), void* arg) {
    if (!buffer) {
        return 0;
    }
    soundSampleSetData(sample, buffer);
    memcpy(buffer, source, sample->mDataSize);
    DCFlushRange(buffer, sample->mDataSize);
    if (done) {
        done(arg);
    }
    if (!done) {
        soundSampleMarkReady(sample);
    }
    return 1;
}

int soundSampleCopyHeaderAndData(cSample* sample, void* source, void* buffer, void (*done)(void*), void* arg) {
    if (!buffer) {
        return 0;
    }
    soundSampleSetDspHeader(sample, source);
    return soundSampleCopyData(sample, (u8*)source + 0x60, buffer, done, arg);
}

void soundSampleSetDspHeader(cSample* sample, void* __restrict source) {
    sDspHeader* header = (sDspHeader*)sample;
    *header = *(sDspHeader*)source;
    if (header->mLoopFlag) {
        sample->mFlags |= SAMPLE_LOOPED;
    } else {
        sample->mFlags &= ~SAMPLE_LOOPED;
    }
    sample->mFlags |= SAMPLE_HEADER;
    soundSampleSetDuration(sample, 1.75f * (f32)sample->mDataSize / (f32)header->mSampleRate);
}

void soundSampleMarkReady(cSample* sample) {
    sample->mFlags = (sample->mFlags | SAMPLE_READY) & ~SAMPLE_LOADING;
}

void soundBankReadSampleData(sSampleBank* bank, int file) {
    if (bank->mCount) {
        for (u32 i = 0; i < bank->mCount; i++) {
            cSample* sample = &bank->mpSamples[i];
            int size = soundSampleReadFileHeader(sample, file);
            if (!size) {
                bank->mCount = 0;
                return;
            }
            int skip = 0;
            if (sSampleFilter) {
                skip = ((cSampleFilter*)sSampleFilter)->skips(sample->mName);
            }
            if (skip) {
                sample->mFlags = 0;
                sample->mFlags |= SAMPLE_INVALID;
                seekGameFileBy(file, size);
            } else {
                u32 total = size + 0x100;
                void* block = arenaPushBlock(0x44535032, total, 10);
                if (block) {
                    memset(block, 0, total);
                    void* data = (void*)(((u32)block + 0x3F) & ~0x3F);
                    readGameFile(file, data, size);
                    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
                    void* buffer = heapAlloc(sample->mDataSize, gCurrentMemoryFrame, 4);
                    soundSampleCopyHeaderAndData(sample, data, buffer, 0, 0);
                    arenaPopBlock(0x44535032, 10);
                } else {
                    seekGameFileBy(file, size);
                }
            }
        }
    }
}

void soundBankForgetSampleData(sSampleBank* bank) {
    for (u32 i = 0; i < bank->mCount; i++) {
        soundSampleSetData(&bank->mpSamples[i], 0);
        soundSampleSetDataSize(&bank->mpSamples[i], 0);
    }
}

}

// ---- voice release and update ----

extern "C" {

void soundVoiceMarkEnded(sVoice* voice) {
    voice->mFlags |= VOICE_ENDED;
}

u32 soundStartVoice(sVoice* voice, u32 tag, void* owner, cSample* sample, const sVector4* position, const f32* falloff, u32 flags,
                void (*callback)(void*), int userData, int, f32 gainScale, f32, f32, f32 remoteVolume) {
    voice->mTag = tag;
    voice->mFlags = flags;
    voice->mPitch = -999.0f;
    voice->mGainScale = gainScale;
    voice->mpOwner = (u32*)owner;
    voice->mpCallback = (void (*)(sVoice*, int))callback;
    voice->mPanSweep = 0.0f;
    voice->mUserData = userData;
    voice->mSlot = -1;
    voice->mSlotVolumeSet = 0;
    voice->mRemoteVolume = remoteVolume;
    voice->mMixFlags = 1;
    voice->mpSample = sample;
    if (flags & VOICE_SLOT1_VOLUME_ONLY) {
        voice->mVolume = gAudioPlayer->getVolumeScale();
    } else {
        cStreamedAudioPlayerBase* player = gAudioPlayer;
        voice->mVolume = player->getVolumeScale() * player->getVolume();
    }
    voice->mPosition.x = 0.0f;
    voice->mPosition.y = 0.0f;
    voice->mPosition.z = 0.0f;
    voice->mPosition.w = 0.0f;
    voice->mLastDistance = 0.0f;
    voice->mNear = falloff ? falloff[0] : 0.0f;
    voice->mFar = falloff ? falloff[1] : 0.0f;
    voice->mpPosition = (sVector4*)position;
    if ((voice->mFlags & (VOICE_FOLLOW_LISTENER | VOICE_FADE_BY_DISTANCE | VOICE_DOPPLER | VOICE_PINNED)) && !position) {
        voice->mpPosition = &voice->mPosition;
    }
    if ((voice->mFlags & VOICE_PINNED) && voice->mpPosition) {
        psCopyVec4(&voice->mPosition, voice->mpPosition);
        voice->mpPosition = &voice->mPosition;
    }
    if (sSoundForceMixMode) {
        voice->mMixFlags = (voice->mMixFlags & ~1) | 2;
    } else {
        if (voice->mFlags & VOICE_MIX_CLEAR_1) {
            voice->mMixFlags &= ~1;
        }
        if (voice->mFlags & VOICE_MIX_SET_2) {
            voice->mMixFlags |= 2;
        }
    }
    soundVoiceUpdateGain(voice);
    int level = OSDisableInterrupts();
    voice->mpNext = sLiveVoiceList;
    sLiveVoiceList = voice;
    if (voice->mAttenuation > 0.0f) {
        voice->mSlot = soundFindSlotForVoice(voice);
    }
    if (voice->mSlot >= 0) {
        sVoiceSlot* slot = soundGetSlot(voice->mSlot);
        soundSetSlotSampleRate(((sDspHeader*)sample)->mSampleRate, voice->mSlot);
        soundSetSlotSample(sample, (u32)sample->mData, voice->mSlot);
        soundSlotSetVoice(voice->mSlot, voice);
        soundSlotSetLoopFlag(voice->mSlot, (voice->mFlags >> 3) & 1);
        soundVoiceSetPitch((u32)voice, 1.0f);
        soundSetSlotVolumePanAndSpread(voice->mSlot, 0.0f, 0.0f, 1.0f);
        if (slot) {
            slot->mVolumeDirty = 1;
        }
        soundSlotStartAXVoice(voice->mSlot, 0, 0);
        slot->mPaused = 0;
        if (voice->mMixFlags & 2) {
            soundSlotRouteToWiimoteSpeaker(voice->mSlot, voice->mRemoteVolume);
        }
        soundVoiceUpdateSlotVolumeAndPan(voice);
        soundResumeSlot(voice->mSlot);
    } else if (!(voice->mpSample->mFlags & SAMPLE_LOOPED)) {
        soundVoiceMarkEnded(voice);
    }
    OSRestoreInterrupts(level);
    return (u32)voice;
}

u32 soundReleaseVoice(u32 handle, int) {
    sVoice* voice = voiceOf(handle);
    if (voice) {
        int level = OSDisableInterrupts();
        pinPosition(voice);
        if (voice->mSlot >= 0) {
            sVoiceSlot* slot = soundGetSlot(voice->mSlot);
            soundSlotStopAXVoice(voice->mSlot);
            if (slot->mpVoice && soundIsVoiceLooped((u32)slot->mpVoice)) {
                soundSlotReleaseVoice(voice->mSlot, 0);
            }
        } else {
            soundVoiceEnd(voice);
        }
        OSRestoreInterrupts(level);
    }
    return handle;
}

void soundVoiceEndAll() {
    int level = OSDisableInterrupts();
    sVoice* voice = sLiveVoiceList;
    while (voice) {
        sVoice* next = voice->mpNext;
        soundVoiceEnd(voice);
        voice = next;
    }
    sLiveVoiceList = 0;
    OSRestoreInterrupts(level);
}

void soundAssignSlotToLoudestLoopedVoice() {
    f32 loudest = -1.0f;
    if (!gSoundGamePaused) {
        sVoice* best = 0;
        for (sVoice* voice = sLiveVoiceList; voice; voice = voice->mpNext) {
            if (voice->mSlot < 0 && (voice->mpSample->mFlags & SAMPLE_LOOPED) && voice->mAttenuation > 0.0f && voice->mGain > loudest) {
                best = voice;
                loudest = voice->mGain;
            }
        }
        if (best) {
            int level = OSDisableInterrupts();
            best->mSlot = soundFindSlotForVoice(best);
            if (best->mSlot >= 0) {
                soundSetSlotSampleRate(((sDspHeader*)best->mpSample)->mSampleRate, best->mSlot);
                soundSetSlotSample(best->mpSample, (u32)best->mpSample->mData, best->mSlot);
                best->mFlags &= ~VOICE_ENDED;
                soundSlotSetVoice(best->mSlot, best);
                soundSlotSetLoopFlag(best->mSlot, (best->mFlags >> 3) & 1);
                soundVoiceAttachSample(best, best->mpSample);
                soundVoiceSetPitch((u32)best, 1.0f);
                soundSetSlotVolumePanAndSpread(best->mSlot, 0.0f, 0.0f, 1.0f);
                soundGetSlot(best->mSlot)->mVolumeDirty = 1;
                soundSlotStartAXVoice(best->mSlot, 0, 0);
                soundGetSlot(best->mSlot)->mPaused = 0;
            }
            OSRestoreInterrupts(level);
        }
    }
}

void soundVoiceSetPositionPointer(sVoice* voice, sVector4* position) {
    voice->mpPosition = position;
}

void soundVoiceEnd(sVoice* voice) {
    if (voice->mpCallback) {
        voice->mpCallback(voice, voice->mUserData);
    }
    for (u32 i = 0; i < 0x60; i++) {
        sVoiceSlot* slot = soundGetSlot(i);
        if (slot->mpVoice == voice) {
            slot->mpVoice = 0;
        }
    }
    for (sVoice** link = &sLiveVoiceList; *link;) {
        if (*link == voice) {
            *link = voice->mpNext;
        } else {
            link = &(*link)->mpNext;
        }
    }
    voice->mpPosition = 0;
    sVoiceRecord* record = &gVoiceReleaseHistory[sVoiceReleaseHistoryIndex];
    record->mpVoice = voice;
    record->mTag = voice->mTag;
    record->mpSample = voice->mpSample;
    record->mTime = gFrameCounter;
    sVoiceReleaseHistoryIndex++;
    if (sVoiceReleaseHistoryIndex >= 0x20) {
        sVoiceReleaseHistoryIndex = 0;
    }
    freelistRelease(gVoiceFreelist, voice);
}

void soundVoiceSetPitch(u32 handle, f32 pitch) {
    sVoice* voice = voiceOf(handle);
    if (pitch != voice->mPitch) {
        u32 flags = voice->mFlags;
        voice->mPitch = pitch;
        voice->mFlags = flags | VOICE_PITCH_DIRTY;
    }
}

void soundVoiceApplyPitch(sVoice* voice, f32 pitch) {
    if (voice->mSlot >= 0) {
        soundSetSlotPitch(voice->mSlot, pitch);
        voice->mFlags &= ~VOICE_PITCH_DIRTY;
    }
}

// empty
void soundVoiceAttachSample(sVoice*, cSample*) {}

void soundSetListenerMatrix(int index, const cMatrix4x4* matrix) {
    cMatrix4x4& view = gListenerViewMatrices[index];
    view.m[0][0] = matrix->m[0][0];
    view.m[0][1] = matrix->m[1][0];
    view.m[0][2] = matrix->m[2][0];
    view.m[0][3] = 0.0f;
    view.m[1][0] = matrix->m[0][1];
    view.m[1][1] = matrix->m[1][1];
    view.m[1][2] = matrix->m[2][1];
    view.m[1][3] = 0.0f;
    view.m[2][0] = matrix->m[0][2];
    view.m[2][1] = matrix->m[1][2];
    view.m[2][2] = matrix->m[2][2];
    view.m[2][3] = 0.0f;
    sListenerMatrices[index] = matrix;
    psXformDir3Reuse(view.m[3], matrix->m[3], &view);
    view.m[3][3] = matrix->m[3][3];
    view.m[3][0] = -view.m[3][0];
    view.m[3][1] = -view.m[3][1];
    view.m[3][2] = -view.m[3][2];
}

// voice is const
int soundVoiceGetPan(const sVoice* voice, f32* pan, f32* spread) {
    switch (voice->mFlags & VOICE_PAN_MASK) {
    case VOICE_PAN_SWEEP:
        *pan = sin(1.5707964f * voice->mPanSweep);
        *spread = 1.0f;
        return 1;
    case VOICE_FOLLOW_LISTENER:
        if (gListenerCount == 1) {
            soundVoiceComputeListenerPan(voice, pan, spread);
        } else {
            soundVoiceComputeMultiListenerPan(voice, pan, spread);
        }
        return 1;
    case VOICE_PAN_LEFT:
        *pan = -1.0f;
        return 1;
    case VOICE_PAN_RIGHT:
        *pan = 1.0f;
        return 1;
    default:
        *pan = 0.0f;
        return 0;
    }
}

void soundVoiceUpdateGain(sVoice* voice) {
    if ((voice->mFlags & VOICE_FADE_BY_DISTANCE) && voice->mpPosition) {
        f32 distance = soundGetNearestListenerDistance(voice->mpPosition);
        if (distance < voice->mNear) {
            voice->mAttenuation = 1.0f;
        } else if (distance > voice->mFar) {
            voice->mAttenuation = 0.0f;
        } else {
            f32 t = (voice->mFar - distance) / (voice->mFar - voice->mNear);
            voice->mAttenuation = t * t;
        }
    } else {
        voice->mAttenuation = 1.0f;
    }
    if (voice->mFlags & VOICE_FULL_GAIN) {
        voice->mGain = 1.0f;
    } else {
        voice->mGain = voice->mAttenuation * voice->mGainScale;
    }
}

void soundVoicesUpdate() {
    sVoice* voice = sLiveVoiceList;
    int level = OSDisableInterrupts();
    while (voice) {
        sVoice* next = voice->mpNext;
        if (voice->mFlags & VOICE_ENDED) {
            if (voice->mpPosition) {
                psCopyVec4(&voice->mPosition, voice->mpPosition);
                voice->mpPosition = &voice->mPosition;
                voice->mFlags |= VOICE_PINNED;
            }
            soundVoiceEnd(voice);
        } else {
            soundVoiceUpdateGain(voice);
        }
        voice = next;
    }
    OSRestoreInterrupts(level);
}

int soundVoiceGetDistanceChangePitch(sVoice* voice, f32* pitch) {
    if ((voice->mFlags & VOICE_DOPPLER) && voice->mpPosition) {
        f32 distance = soundGetNearestListenerDistance(voice->mpPosition);
        f32 change = voice->mLastDistance - distance;
        f32 rate = gVideoFrameSeconds;
        f32 count = (f32)gRetracesPerFrame;
        f32 span = rate * count;
        f32 scale = change / (2000.0f * span);
        *pitch = clampByOd(1.0f + scale, 0.8f, 1.2f);
        voice->mLastDistance = distance;
        return 1;
    }
    *pitch = 1.0f;
    return 0;
}

// the clamp with each select written into hi
static inline f32 clampIf(f32 x, f32 lo, f32 hi) {
    f32 d = hi - x;
    if (d >= 0.0f) {
        hi = x;
    }
    d = hi - lo;
    if (d < 0.0f) {
        hi = lo;
    }
    return hi;
}

void soundSetVoiceVolume(u32 handle, f32 volume) {
    sVoice* voice = voiceOf(handle);
    volume *= gAudioPlayer->getVolumeScale();
    voice->mVolume = clampIf(volume, 0.0f, 2.0f);
}

static inline f32 clampByOdIf(f32 x, f32 lo, f32 hi) { f32 d = hi - x; x = d >= 0.0f ? x : hi; if (x < lo) { x = lo; } return x; }
void soundVoiceSetSlotVolume(sVoice* voice, f32 volume) {
    voice->mSlotVolumeSet = 1;
    f32 zero = 0.0f;
    soundSetSlotVolumeAndPan(voice->mSlot, clampByOdIf(volume, zero, 2.0f), 0.0f);
}

void soundVoiceUpdateSlotVolumeAndPan(sVoice* voice) {
    f32 pan;
    f32 spread = 1.0f;
    if (voice->mSlot >= 0) {
        sVoiceSlot* slot = soundGetSlot(voice->mSlot);
        if (slot) {
            int hasPan;
            switch (sAxOutputMode) {
            default:
                hasPan = soundVoiceGetPan(voice, &pan, &spread);
                break;
            case 4:
                hasPan = soundVoiceGetPan(voice, &pan, &spread);
                break;
            case 0:
                hasPan = soundVoiceGetPan(voice, &pan, 0);
                break;
            case 1:
                hasPan = soundVoiceGetPan(voice, &pan, 0);
                break;
            case 2:
                pan = 0.0f;
                hasPan = 0;
                break;
            }
            if (hasPan || (voice->mFlags & VOICE_FADE_BY_DISTANCE) || slot->mVolumeDirty) {
                if (soundVoiceIsSlotVolumeSet(voice) == 0) {
                    if (voice->mFlags & VOICE_FULL_GAIN) {
                        f32 volume = sFullGainVolume;
                        soundSetSlotVolumeAndPan(voice->mSlot, volume, 0.0f);
                    } else {
                        f32 attenuation = voice->mAttenuation;
                        if (attenuation == 1.0f) {
                            spread = 1.0f;
                        }
                        soundSetSlotVolumePanAndSpread(voice->mSlot, attenuation * sGroupVolumeCurrent, pan, spread);
                    }
                }
                slot->mVolumeDirty = 0;
            }
            if (!(voice->mMixFlags & 1)) {
                soundSlotSetVoiceFaderMin(voice->mSlot);
            }
        }
    }
}

void soundVoiceClearSlot(sVoice* voice) {
    voice->mSlot = -1;
}

void soundVoiceSetSlot(sVoice* voice, int slot) {
    voice->mSlot = slot;
}

void soundVoiceTakeOverSlot(sVoice* voice, sVoice* old) {
    if (old == 0 || voice == 0) {
        return;
    } else {
        if (voice->mFlags & VOICE_ENDED) {
            return;
        }
        voice->mSlot = old->mSlot;
        soundSlotSetVoice(voice->mSlot, voice);
        soundSlotStopAXVoice(old->mSlot);
        old->mSlot = -1;
        if (!(old->mpSample->mFlags & SAMPLE_LOOPED)) {
            soundVoiceMarkEnded(old);
        }
    }
}

int soundVoiceIsSlotVolumeSet(sVoice* voice) {
    return voice->mSlotVolumeSet;
}

// ---- the mixer ----

int soundInit() {
    for (u32 i = 0; i < 2; i++) {
        soundSetListenerMatrix(i, &gIdentityMatrix);
    }
    soundSetVolume14Bit(1.0f);
    soundSetVolume(1.0f);
    soundSetFullGainVolume(1.0f);
    memset(gVoiceSlots, 0, sizeof(gVoiceSlots));
    sVoiceSlotCursor = 0;
    gSampleAramHeap.init(0x180, 0x4F100, 0x54F100, 0, "cSampleEngine ARAM Heap");
    soundBankCreateFreelist(0x10);
    sAxChannels = (sAxChannel*)heapAlloc(0x2880, gCurrentMemoryFrame, 4);
    memset(sAxChannels, 0, 0x2880);
    soundVoiceCreateFreelist(200);
    if (!AICheckInit()) {
        AIInit(0);
        AXInitEx(1);
    }
    MIXInit();
    if (soundGetSoundMode() == 1) {
        soundApplyAXOutputMode(0);
    } else {
        soundApplyAXOutputMode(2);
    }
    soundAllocateZeroBuffer();
    sFadeOutActive = 0;
    return 1;
}

void soundAllocateZeroBuffer() {
    heapAlignTop(0x40, 0, 4);
    sZeroBuffer = heapAlloc(0x100, 0, 4);
    memset(sZeroBuffer, 0, 0x100);
    DCFlushRange(sZeroBuffer, 0x100);
    sZeroBufferPhysicalAddress = (u32)sZeroBuffer - OS_BASE_CACHED;
}

void soundReset(int all) {
    soundVoiceEndAll();
    if (all == 0) {
        soundStopIdleAXVoices();
    } else {
        soundResumeSlots();
        soundStopAllAXVoices();
        soundBankDestroyAll();
        soundAramHeapFreeAll();
    }
    sVoiceReleaseHistoryIndex = 0;
}

void soundStopAllAXVoices() {
    for (int i = 0; i < 0x60; i++) {
        soundSlotStopAXVoice(i);
    }
    memset(gVoiceSlots, 0, sizeof(gVoiceSlots));
    sVoiceSlotCursor = 0;
}

void soundStopIdleAXVoices() {
    sVoiceSlot* slot = gVoiceSlots;
    for (int i = 0; i < 0x60; i++, slot++) {
        if (slot->mBusy == 0) {
            soundSlotStopAXVoice(i);
            memset(slot, 0, sizeof(sVoiceSlot));
        }
    }
    sVoiceSlotCursor = 0;
}

void soundAramHeapFreeAll() {
    gSampleAramHeap.freeAll();
}

// else the slot of the quietest voice when quieter than this voice (it takes it over); -1 for none
int soundFindSlotForVoice(sVoice* voice) {
    int slot;
    f32 quietest;
    int n;
    int quietestSlot;
    sVoice* quietestVoice;
    quietest = 10000.0f;
    slot = sVoiceSlotCursor;
    quietestSlot = -1;
    quietestVoice = 0;
    for (n = 0; n < 0x60; n++) {
        sVoiceSlot* entry = &gVoiceSlots[slot];
        if (entry->mBusy == 0) {
            sVoice* holder = entry->mpVoice;
            if (holder == 0) {
                sVoiceSlotCursor = slot + 1;
                if (sVoiceSlotCursor == 0x60) {
                    sVoiceSlotCursor = 0;
                }
                if (soundAcquireAXVoiceForSlot(slot, voice->mGain) != -1) {
                    return slot;
                }
            }
            if (holder != 0 && holder->mGain < quietest) {
                quietest = holder->mGain;
                quietestSlot = sVoiceSlotCursor;
                quietestVoice = holder;
            }
        }
        slot = sVoiceSlotCursor + 1;
        sVoiceSlotCursor = slot;
        if (slot == 0x60) {
            sVoiceSlotCursor = 0;
            slot = 0;
        }
    }
    if (quietest < voice->mGain) {
        if (quietestVoice == 0) {
            return -1;
        }
        soundVoiceTakeOverSlot(voice, quietestVoice);
        return quietestSlot;
    }
    return -1;
}

int soundAcquireAXVoiceForSlot(int slot, f32 volume) {
    u32 priority = (u32)(30.0f * clampByOd(volume, 0.05f, 1.0f));
    priority = priority < 30 ? priority : 30;
    priority = priority > 1 ? priority : 1;
    sAxChannel* channel = &sAxChannels[slot];
    if (channel->mpVoice) {
        return -1;
    }
    channel->mpVoice = AXAcquireVoice(priority, soundAXVoiceCallback, slot);
    if (channel->mpVoice) {
        MIXInitChannel(channel->mpVoice, 0, 0, -960, -960, -960, 0, 0, -960);
        gVoiceSlots[slot].mVolumeDirty = 1;
        return slot;
    }
    return -1;
}

void soundSlotReleaseVoice(int slot, int lock) {
    int level = 0;
    if (lock) {
        level = OSDisableInterrupts();
    }
    sVoiceSlot* entry = &gVoiceSlots[slot];
    if (entry->mpVoice) {
        soundVoiceMarkEnded(entry->mpVoice);
        entry->mpVoice = 0;
    }
    if (lock) {
        OSRestoreInterrupts(level);
    }
}

void soundSlotClearBusy(int slot) {
    gVoiceSlots[slot].mBusy = 0;
}

sVoiceSlot* soundGetSlot(int slot) {
    return &gVoiceSlots[slot];
}

// empty
void soundSlotSetLoopFlag(int, int) {}

void soundSlotStartAXVoice(int slot, int, int) {
    int level = OSDisableInterrupts();
    sAxChannel* channel = &sAxChannels[slot];
    AXVPB* vpb = channel->mpVoice;
    if (vpb) {
        soundProgramAXVoice(slot, vpb, channel->mHeader.mSampleRate);
        AXSetVoiceState(vpb, 1);
    }
    OSRestoreInterrupts(level);
}

void soundSlotStopAXVoice(int slot) {
    AXVPB* vpb = sAxChannels[slot].mpVoice;
    if (vpb) {
        AXSetVoiceState(vpb, 0);
    }
}

void soundSetSlotPitch(int slot, f32 pitch) {
    sAxChannel* channel = &sAxChannels[slot];
    AXVPB* vpb = channel->mpVoice;
    if (vpb) {
        AXSetVoiceSrcRatio(vpb, pitch * ((f32)channel->mHeader.mSampleRate / 32000.0f));
    }
    gAxVoicePitches[slot] = pitch;
}

// pan -1..1 becomes 0..126, surround mode keeps 63
void soundSetSlotVolumeAndPan(int slot, f32 volume, f32 pan) {
    sVoice* voice = gVoiceSlots[slot].mpVoice;
    f32 level;
    if (voice) {
        f32 voiceVolume = voice->mVolume;
        level = volume * (gSoundFade * voiceVolume);
    } else {
        level = volume * gSoundFade;
    }
    gVoiceSlots[slot].mLevel = level;
    f32 panValue;
    if (sAxOutputMode == 2) {
        panValue = 63.0f;
    } else {
        panValue = 63.0f * (1.0f + pan);
    }
    int interrupts = OSDisableInterrupts();
    if (sAxChannels[slot].mpVoice) {
        MIXSetFader(sAxChannels[slot].mpVoice, soundVolumeToTenthsDB(level));
        MIXSetPan(sAxChannels[slot].mpVoice, (u8)panValue);
        MIXSetSPan(sAxChannels[slot].mpVoice, 0x7F);
    }
    OSRestoreInterrupts(interrupts);
}

void soundSetSlotVolumePanAndSpread(int slot, f32 volume, f32 pan, f32 spread) {
    sVoice* voice = gVoiceSlots[slot].mpVoice;
    if (voice) {
        f32 level;
        f32 spreadValue;
        f32 panValue;
        level = gSoundFade * (volume * (voice->mVolume * sMasterVolume));
        panValue = 63.0f * (1.0f + pan);
        spreadValue = 63.0f * (1.0f + spread);
        gVoiceSlots[slot].mLevel = level;
        int interrupts = OSDisableInterrupts();
        if (sAxChannels[slot].mpVoice) {
            MIXSetFader(sAxChannels[slot].mpVoice, soundVolumeToTenthsDB(level));
            MIXSetPan(sAxChannels[slot].mpVoice, (u8)panValue);
            MIXSetSPan(sAxChannels[slot].mpVoice, (u8)spreadValue);
        }
        OSRestoreInterrupts(interrupts);
    }
}

void soundSlotSetVoice(int slot, sVoice* voice) {
    gVoiceSlots[slot].mpVoice = voice;
}

void soundFreeStoppedOneShotAXVoices() {
    int i;
    int level = OSDisableInterrupts();
    for (i = 0; i < 0x60; i++) {
        sVoiceSlot* slot = &gVoiceSlots[i];
        if (slot && slot->mBusy == 0 && slot->mpVoice && soundIsVoiceLooped((u32)slot->mpVoice) == 0 && slot->mPaused == 0) {
            sAxChannel* channel = &sAxChannels[i];
            AXVPB* vpb = channel->mpVoice;
            if (vpb && vpb->pb.state != 1) {
                MIXReleaseChannel(vpb);
                AXFreeVoice(vpb);
                channel->mpVoice = 0;
                soundSlotReleaseVoice(i, 0);
            }
        }
    }
    OSRestoreInterrupts(level);
}

void soundUpdate() {
    soundVoicesUpdate();
    sGroupVolumeTarget = 1.0f;
    if (sFullGainVolume > 0.0f) {
        for (int i = 0; i < 0x60; i++) {
            sVoice* voice = gVoiceSlots[i].mpVoice;
            if (voice && (voice->mFlags & VOICE_FULL_GAIN)) {
                sGroupVolumeTarget = 0.5f;
                break;
            }
        }
    }
    stepGroupVolume(sGroupVolumeTarget);
    f32 fade;
    if (sFadeOutActive) {
        s32 elapsed = sFadeOutElapsed + 1;
        sFadeOutElapsed = elapsed;
        fade = 1.0f - (f32)elapsed / (f32)sFadeOutFrames;
    } else {
        fade = 1.0f;
    }
    gSoundFade = fade;
    sVoiceSlot* slot = gVoiceSlots;
    for (int i = 0; i < 0x60; i++, slot++) {
        sVoice* voice = slot->mpVoice;
        if (voice) {
            if (voice->mAttenuation <= 0.0f) {
                if (soundIsVoiceLooped((u32)voice) == 0) {
                    soundSlotReleaseVoice(i, 1);
                } else {
                    soundSlotStopAXVoice(i);
                    soundVoiceClearSlot(voice);
                    slot->mpVoice = 0;
                }
            } else {
                soundVoiceUpdateSlotVolumeAndPan(voice);
                stepGroupVolume(sGroupVolumeTarget);
                if (slot->mPaused) {
                    soundSetSlotPitch(i, 0.0f);
                } else {
                    f32 factor = 0.0f;
                    f32 pitch = voice->mPitch;
                    if (soundVoiceGetDistanceChangePitch(voice, &factor)) {
                        pitch *= factor;
                        voice->mFlags |= VOICE_PITCH_DIRTY;
                    }
                    if (voice->mFlags & VOICE_PITCH_DIRTY) {
                        soundVoiceApplyPitch(voice, pitch);
                    }
                }
            }
        }
    }
    soundAssignSlotToLoudestLoopedVoice();
    soundFreeStoppedOneShotAXVoices();
    soundFreeStoppedAXVoices();
}

void soundFreeStoppedAXVoices() {
    if (sAxChannels) {
        int i;
        int level = OSDisableInterrupts();
        for (i = 0; i < 0x60; i++) {
            sVoiceSlot* slot = &gVoiceSlots[i];
            bool paused = false;
            if (slot) {
                if (slot->mPaused) {
                    paused = true;
                }
            }
            if (!paused) {
                sAxChannel* channel = &sAxChannels[i];
                if (channel) {
                    AXVPB* vpb = channel->mpVoice;
                    if (vpb && vpb->pb.state != 1) {
                        MIXReleaseChannel(vpb);
                        AXFreeVoice(vpb);
                        channel->mpVoice = 0;
                    }
                }
            }
        }
        OSRestoreInterrupts(level);
    }
}

void soundSetVolume14Bit(f32 volume) {
    u16 level = (u16)(16383.0f * clampByOd(volume, 0.0f, 1.0f));
    sVolume14Bit = (f32)level;
}

void soundSetVolume(f32 volume) {
    sMasterVolume = clampInPlace(volume, 0.0f, 1.0f);
    for (int i = 0; i < 0x60; i++) {
        sVoice* voice = gVoiceSlots[i].mpVoice;
        if (voice && !(voice->mFlags & VOICE_FULL_GAIN)) {
            gVoiceSlots[i].mVolumeDirty = 1;
        }
    }
}

void soundSetFullGainVolume(f32 volume) {
    sFullGainVolume = clampInPlace(volume, 0.0f, 1.0f);
    for (int i = 0; i < 0x60; i++) {
        sVoice* voice = gVoiceSlots[i].mpVoice;
        if (voice && (voice->mFlags & VOICE_FULL_GAIN)) {
            gVoiceSlots[i].mVolumeDirty = 1;
        }
    }
}

void soundSetListenerCount(u32 count) {
    gListenerCount = count;
}

void soundApplyAXOutputMode(int) {
    u32 mode = soundGetSoundMode();
    if (mode == 1) {
        sAxOutputMode = 0;
        AXSetMode(0);
        MIXSetSoundMode(1);
    } else if (mode == 2) {
        sAxOutputMode = 4;
        AXSetMode(2);
        MIXSetSoundMode(3);
    } else {
        sAxOutputMode = 2;
        MIXSetSoundMode(0);
        AXSetMode(0);
    }
}

u32 soundGetSoundMode() {
    u8 mode = SCGetSoundMode();
    return mode;
}

void soundResumeSlot(int slot) {
    sVoiceSlot* entry = &gVoiceSlots[slot];
    if (entry) {
        if (entry->mpVoice) {
            entry->mpVoice->mFlags |= VOICE_PITCH_DIRTY;
        }
        if (entry->mPaused == 1) {
            AXVPB* vpb = sAxChannels[slot].mpVoice;
            if (vpb) {
                AXSetVoiceState(vpb, 1);
            }
            entry->mPaused = 0;
        }
    }
}

void soundPauseSlot(int slot) {
    int level = OSDisableInterrupts();
    sAxChannel* channel = &sAxChannels[slot];
    AXVPB* vpb = channel->mpVoice;
    if (vpb) {
        u32 current = *(u32*)&vpb->pb.addr.currentAddressHi;
        u32 margin = (u32)(0.006f * (f32)channel->mHeader.mSampleRate);
        u32 end = *(u32*)&vpb->pb.addr.endAddressHi;
        u32 limit = end - margin;
        if (vpb->pb.state == 1) {
            if (current >= channel->mData && current < limit) {
                gVoiceSlots[slot].mPaused = 1;
            }
            AXSetVoiceState(vpb, 0);
        }
    }
    OSRestoreInterrupts(level);
}

void soundPause() {
    sPauseCount++;
    soundPauseSlots();
}

void soundResume() {
    u32 count = sPauseCount;
    if (count != 0) {
        count--;
        sPauseCount = count;
    }
    if (count == 0) {
        soundResumeSlots();
    }
}

void soundPauseSlots() {
    sVoiceSlot* slot = gVoiceSlots;
    for (int i = 0; i < 0x60; i++, slot++) {
        if (slot && slot->mpVoice) {
            soundPauseSlot(i);
        }
    }
    gSoundSlotsPaused = 1;
}

void soundResumeSlots() {
    sVoiceSlot* slot = gVoiceSlots;
    for (int i = 0; i < 0x60; i++, slot++) {
        if (slot && slot->mpVoice) {
            soundResumeSlot(i);
        }
    }
    gSoundSlotsPaused = 0;
}

void soundSlotRouteToWiimoteSpeaker(int slot, f32 volume) {
    AXVPB* vpb = sAxChannels[slot].mpVoice;
    if (vpb) {
        wiimoteSpeakerRouteVoice(vpb, 0, volume);
    }
}

void soundSlotSetVoiceFaderMin(int slot) {
    AXVPB* vpb = sAxChannels[slot].mpVoice;
    if (vpb) {
        mixSetVoiceFaderMin(vpb);
    }
}

// empty
void soundSetSlotSampleRate(u32, int) {}

void soundSetSlotSample(cSample* sample, u32 data, int slot) {
    sAxChannels[slot].mHeader = *(sDspHeader*)sample;
    sAxChannels[slot].mData = data;
}

void soundStartFadeOut(int value) {
    sFadeOutActive = 1;
    sFadeOutFrames = value;
    sFadeOutElapsed = 0;
}

void soundUpdateThunk() {
    soundUpdate();
}

void soundCancelFadeOut() {
    sFadeOutActive = 0;
    gSoundFade = 1.0f;
}

void soundUpdateWiimoteSpeakerMix() {
    u32 flags;
    int any = 0;
    for (int i = 0; i < 0x60; i++) {
        sVoiceSlot* slot = soundGetSlot(i);
        if (slot && slot->mpVoice && slot->mPaused == 0) {
            flags = slot->mpVoice->mMixFlags;
            if (flags & 2) {
                any = 1;
                wiimote_speaker_unmute(0);
            }
            if (!(flags & 1)) {
                soundSlotSetVoiceFaderMin(i);
            }
        }
    }
    if (any == 0) {
        wiimote_speaker_mute(0);
    }
    MIXUpdateSettings();
}

void soundAXVoiceCallback(void* block) {
    int slot = ((AXVPB*)block)->userContext;
    sVoice* voice = soundGetSlot(slot)->mpVoice;
    if (voice) {
        soundVoiceSetSlot(voice, -1);
        if (soundIsVoiceLooped((u32)voice) == 0) {
            soundSlotReleaseVoice(slot, 0);
        } else {
            sVoiceSlot* entry = &gVoiceSlots[slot];
            if (entry->mpVoice) {
                soundVoiceClearSlot(entry->mpVoice);
            }
            entry->mpVoice = 0;
        }
    } else if (gVoiceSlots[slot].mBusy) {
        soundSlotClearBusy(slot);
    }
    sAxChannels[slot].mpVoice = 0;
}

void soundProgramAXVoice(int slot, AXVPB* vpb, u32) {
    u32 data;
    sAxChannel* channel = &sAxChannels[slot];
    AXPBADDR addr;
    AXPBADPCM adpcm;
    AXPBADPCMLOOP loop;
    AXPBSRC src;
    addr.loopFlag = channel->mHeader.mLoopFlag;
    addr.format = channel->mHeader.mFormat;
    data = channel->mData;
    if (addr.loopFlag) {
        loop.loop_pred_scale = channel->mHeader.mLoopPredScale;
        loop.loop_yn1 = channel->mHeader.mLoopHist1;
        loop.loop_yn2 = channel->mHeader.mLoopHist2;
    }
    u32 loopAddress = channel->mHeader.mLoopStart + data * 2;
    addr.loopAddressHi = loopAddress >> 16;
    addr.loopAddressLo = loopAddress;
    u32 endAddress = channel->mHeader.mLoopEnd + data * 2;
    addr.endAddressHi = endAddress >> 16;
    addr.endAddressLo = endAddress;
    u32 currentAddress = channel->mHeader.mCurrentAddress + data * 2;
    addr.currentAddressHi = currentAddress >> 16;
    addr.currentAddressLo = currentAddress;
    for (int i = 0; i < 16; i++) {
        (&adpcm.a[0][0])[i] = channel->mHeader.mCoef[i];
    }
    adpcm.gain = channel->mHeader.mGain;
    adpcm.pred_scale = channel->mHeader.mPredScale;
    adpcm.yn1 = channel->mHeader.mHist1;
    adpcm.yn2 = channel->mHeader.mHist2;
    u32 ratio = (u32)(65536.0f * ((f32)channel->mHeader.mSampleRate / 32000.0f));
    src.ratioHi = ratio >> 16;
    src.ratioLo = ratio;
    src.currentAddressFrac = 0;
    src.last_samples[0] = 0;
    src.last_samples[1] = 0;
    src.last_samples[2] = 0;
    src.last_samples[3] = 0;
    AXSetVoiceType(vpb, 0);
    AXSetVoiceAddr(vpb, &addr);
    AXSetVoiceAdpcm(vpb, &adpcm);
    AXSetVoiceAdpcmLoop(vpb, &loop);
    AXSetVoiceSrcType(vpb, 1);
    AXSetVoiceSrc(vpb, &src);
}

int soundVolumeToTenthsDB(f32 volume) {
    f32 level;
    if (volume < 0.0001f) {
        level = -900.0f;
    } else {
        f32 db = 200.0f * (f32)log10(volume);
        f32 offset = db - 60.0f;
        level = clampByOd(offset, -960.0f, 0.0f);
    }
    return (int)level;
}

}
