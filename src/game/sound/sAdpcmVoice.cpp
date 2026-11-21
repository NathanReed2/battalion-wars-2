// The ADPCM voice, cMonoAdpcmStream and cSampleLoader, the second half of the sample-data stream engine
// ("SampleDataStreamEngine ARAM Heap"; cStreamPlayer.cpp has the rest).
#include "game/cSampleLoader.h"
#include "game/cStreamPlayer.h"
#include "game/cStereoAdpcmStream.h"
#include "game/cMonoAdpcmStream.h"
#include "game/cVariationFileProvider.h"
#include "game/cMusicPlaylist.h"
#include "game/cStreamLists.h"
#include "game/cPoolSort.h"
#include "game/sAdpcmVoice.h"
#include "game/sAllocHeader.h"
#include "game/gamefile_calls.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/cSample.h"
#include "game/net/game_calls.h"
#include "game/net/os_types.h"
#include "game/net/libc.h"
#include "game/engine_core_calls.h"
#include "game/frame_time.h"
#include "revolution/AX.h"
#include "revolution/MIX.h"
#include "revolution/OS.h"
#include "revolution/WENC.h"
#include "revolution/WPAD.h"
#include "game/gameLoop_calls.h"
#include "game/sHeapArena.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/soundEngine.h"

int operator==(const cFxStringBuf& a, const cFxStringBuf& b);

// OSNanosecondsToTicks of the SDK (revolution/OS/OSTime.h)
#define NANOSECONDS_TO_TICKS(nsec) (((nsec) * (OS_TIMER_CLOCK / 125000)) / 8000)

typedef void (*AXOutCallback)();
typedef void (*StreamCallback)(void*);
typedef void (*WPADCallback)(s32 channel, s32 result);

// AX voice functions the SDK headers do not declare.
extern "C" {
void AXSetVoiceType(AXVPB* vpb, u16 type);
void AXSetVoiceEndAddr(AXVPB* vpb, u32 address);
void AXSetVoiceLoopAddr(AXVPB* vpb, u32 address);
void AXSetVoiceAdpcm(AXVPB* vpb, const AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* vpb, const AXPBADPCMLOOP* loop);
void AXSetVoiceRmtOn(AXVPB* vpb, u16 on);
void AXSetVoiceRmtMix(AXVPB* vpb, const AXPBRMTMIX* mix);
void AXSetVoiceSrcType(AXVPB* vpb, u32 type);
void AXSetVoiceSrc(AXVPB* vpb, const AXPBSRC* src);
struct WENCInfo;
void MIXInitChannel(AXVPB* vpb, u32 mode, int input, int auxA, int auxB, int auxC, int pan, int span, int fader);
double pow(double x, double y);
double log10(double x);
char* strncat(char*, const char*, unsigned long);
int sprintf(char* buffer, const char* format, ...);
}

// Functions of other files.
extern "C" {
u16 AXGetMasterVolume();
void soundSetListenerMatrix(int, void*);
void soundSampleSetName(cSample*, void*);
int soundSampleCopyHeaderAndData(cSample*, void*, void*, void (*)(sSampleRead*), sSampleRead*);
}

extern u8 gSoundSlotsPaused;                                     // set while the audio is suspended (soundEngine)
extern s32 gCurrentMemoryFrame;                                    // heap of the level being set up (1 or 2)

// This unit's functions, for the ones that come before their definition.
extern "C" {
int streamCopyBlock(u32 address, const void* source, u32 size, StreamCallback callback, void* argument);
}

// difference-form clamp (cMath::ClampInl): the upper bound first, then the lower
static inline f32 clamp(f32 x, f32 lo, f32 hi) {
    if ((hi - x) < 0.0f) {
        x = hi;
    }
    if ((x - lo) < 0.0f) {
        x = lo;
    }
    return x;
}

static inline f32 Min(f32 a, f32 b) {
    return a <= b ? a : b;
}

static inline f32 Max(f32 a, f32 b) {
    return a >= b ? a : b;
}

extern f32 gMasterVolume;
extern cStreamPlayer* gStreamPlayer;
void* gSampleLoader;                 // the sample loader (a cSampleLoader)
u32 gStreamUnusedWord;                   // not referenced

inline cStreamReadRange::cStreamReadRange() {}

static inline void createStreamPool(void* owner, cFixedPoolListBase& pool, int count, u32 elementSize) {
    cMemTag heap;
    heap.mValue = heapGetAllocationHeap(owner);
    pool.mAlignment = 0x10;
    pool.mElementSize = (sizeof(sPoolNode) + elementSize + pool.mAlignment) & ~pool.mAlignment;
    u32 bytes = count * pool.mElementSize;
    heapAlignTop(pool.mAlignment, heap.mValue, 10);
    char* block = (char*)operator new[](bytes, heap, 0);
    pool.mpNodes = (sPoolNode*)block;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            poolNodeInit(node, (sPoolNode*)(block + pool.mElementSize), (sPoolNode*)(block - pool.mElementSize), &pool,
                        elementSize);
        }
        i++;
        block += pool.getElementSize();
    }
    pool.mRing.mFree.mpPrev = node;
    pool.mRing.mFree.mpNext = pool.mpNodes;
    pool.mRing.mFree.mpNext->mpPrev = &pool.mRing.mFree;
    pool.mRing.mFree.mpPrev->mpNext = &pool.mRing.mFree;
    pool.mRing.mUsed.mpNext = &pool.mRing.mUsed;
    pool.mRing.mUsed.mpPrev = &pool.mRing.mUsed;
    pool.mRing.mpBegin = &pool.mRing.mFree;
    pool.mRing.mpEnd = &pool.mRing.mFree;
    pool.mTotal = count;
    pool.mCount = 0;
}

static inline void* operator new(unsigned long size, cFixedPoolListBase& list) {
    return list.alloc(size);
}

static inline u32 voiceStepOf(const sAdpcmVoice* voice) {
    return voice->mStep;
}

sAdpcmVoice::sAdpcmVoice(u32 step, u32 start)
    : mVoice(0), mField58(0), mField5C(0), mPhase(0), mReload(0), mVolume(0), mFlags(1), mMixDirty(0) {
    u32 base = start + OS_BASE_CACHED;
    mStep = step;
    mByte[0] = base;
    mByte[1] = base + mStep;
    mByte[2] = base + mStep * 2;
    mByte[3] = base + mStep * 3;
    mNibble[0] = base * 2 + 2;
    mNibble[1] = (base + mStep) * 2;
    mNibble[2] = (base + mStep * 2) * 2;
    mNibble[3] = (base + mStep * 3) * 2 - 1;
    mLoopPredScale = 0;
    mLoopYn1 = 0;
    mLoopYn2 = 0;
    mLastPosition = mNibble[3];
    mMixLevel[0] = 0x8000;
    mMixLevel[1] = 0x8000;
    mMixLevel[2] = 0x8000;
    mMixLevel[3] = 0x8000;
}

extern "C" int streamCopyBlock(u32 address, const void* source, u32 size, StreamCallback callback, void* argument) {
    void* destination = (void*)(address + OS_BASE_CACHED);
    memcpy(destination, source, size);
    DCFlushRange(destination, size);
    if (callback) {
        callback(argument);
    }
    return 1;
}

// The 20 halfwords of an AXPBADPCM block (16 coefficients, gain, predictor/scale, two history samples), copied one by one
static inline void copyAdpcmParams(u16* dst, const u16* src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = src[6];
    dst[7] = src[7];
    dst[8] = src[8];
    dst[9] = src[9];
    dst[10] = src[10];
    dst[11] = src[11];
    dst[12] = src[12];
    dst[13] = src[13];
    dst[14] = src[14];
    dst[15] = src[15];
    dst[16] = src[16];
    dst[17] = src[17];
    dst[18] = src[18];
    dst[19] = src[19];
}

// sample rate at +8, coefficients from +0x1C of the DSPADPCM header; returns 0 when the header size disagrees with the block size
extern "C" int adpcmVoiceAcquireAndSetUp(sAdpcmVoice* voice, const void* data, int header, int pan) {
    const u8* dspHeader = (const u8*)data;
    int ok = 1;
    voice->mVoice = AXAcquireVoice(0x1F, adpcmVoiceDropCallback, 0);
    if (voice->mVoice) {
        MIXInitChannel(voice->mVoice, 0, 0, -0x388, -0x388, -0x388, pan, 0x7F, voice->mVolume);
        AXPBADDR address;
        address.loopFlag = 1;
        address.format = 0;
        address.loopAddressHi = voice->mNibble[0] >> 16;
        address.loopAddressLo = voice->mNibble[0];
        address.endAddressHi = (voice->mNibble[2] - 1) >> 16;
        address.endAddressLo = voice->mNibble[2] - 1;
        address.currentAddressHi = voice->mNibble[0] >> 16;
        address.currentAddressLo = voice->mNibble[0];
        f32 ratio = 65536.0f * ((f32)*(u32*)(dspHeader + 8) / 32000.0f);
        u16* adpcm = (u16*)voice->mAdpcm;
        const u16* coefficients = (const u16*)(dspHeader + 0x1C);
        copyAdpcmParams(adpcm, coefficients);
        u32 ratioFixed = (u32)ratio;
        AXPBSRC src;
        src.ratioHi = ratioFixed >> 16;
        src.ratioLo = ratioFixed;
        src.currentAddressFrac = 0;
        src.last_samples[0] = 0;
        src.last_samples[1] = 0;
        src.last_samples[2] = 0;
        src.last_samples[3] = 0;
        u32 nibbles = *(u32*)(dspHeader + 4);
        u32 size = ((nibbles + 0x1F) >> 1) & ~0xF;
        voice->mField5C = size;
        if (nibbles / 2 != size) {
            ok = 0;
        }
        AXSetVoiceType(voice->mVoice, 1);
        AXSetVoiceAddr(voice->mVoice, &address);
        AXSetVoiceAdpcm(voice->mVoice, (AXPBADPCM*)voice->mAdpcm);
        adpcmVoiceUpdateRemoteMix(voice);
        adpcmVoiceApplyFader(voice);
        AXSetVoiceSrcType(voice->mVoice, 1);
        AXSetVoiceSrc(voice->mVoice, &src);
        voice->mLoopPredScale = header;
        voice->mLoopYn1 = 0;
        voice->mLoopYn2 = 0;
        AXSetVoiceAdpcmLoop(voice->mVoice, (AXPBADPCMLOOP*)&voice->mLoopPredScale);
        voice->mMixDirty = 0;
    }
    return ok;
}

extern "C" void adpcmVoiceReadHeader(sAdpcmVoice*, const void*, int) {}

extern "C" void adpcmVoiceSetUpFirstPartLoop(sAdpcmVoice* voice, u32 offset) {
    AXSetVoiceType(voice->mVoice, 0);
    AXSetVoiceEndAddr(voice->mVoice, (voice->mByte[2] + offset) * 2 - 1);
    AXSetVoiceLoopAddr(voice->mVoice, voice->mByte[0] * 2 + 2);
    AXSetVoiceAdpcmLoop(voice->mVoice, (AXPBADPCMLOOP*)&voice->mLoopPredScale);
    voice->mPhase = 1;
}

extern "C" void adpcmVoiceSetUpSecondPartLoop(sAdpcmVoice* voice, u32 offset) {
    AXSetVoiceType(voice->mVoice, 1);
    AXSetVoiceEndAddr(voice->mVoice, (voice->mByte[1] + offset) * 2 - 1);
    AXSetVoiceLoopAddr(voice->mVoice, voice->mByte[2] * 2 + 2);
    voice->mPhase = 2;
}

extern "C" void adpcmVoiceSetEndAndReloadAdpcm(sAdpcmVoice* voice) {
    AXSetVoiceType(voice->mVoice, 1);
    AXSetVoiceEndAddr(voice->mVoice, voice->mByte[2] * 2 - 1);
    if (voice->mReload) {
        voice->mReload = 0;
        AXSetVoiceAdpcm(voice->mVoice, (AXPBADPCM*)voice->mAdpcm);
    }
}

extern "C" void adpcmVoiceSetUpLastPartLoop(sAdpcmVoice* voice) {
    AXPBADPCMLOOP loop;
    loop.loop_pred_scale = voice->mField58;
    loop.loop_yn1 = 0;
    loop.loop_yn2 = 0;
    AXSetVoiceAdpcmLoop(voice->mVoice, &loop);
    AXSetVoiceType(voice->mVoice, 1);
    AXSetVoiceEndAddr(voice->mVoice, voice->mByte[3] * 2 - 1);
    AXSetVoiceLoopAddr(voice->mVoice, voice->mByte[0] * 2 + 2);
}

extern "C" void adpcmVoiceSetLoopPredScale(sAdpcmVoice* voice, u16 value) {
    if (voice->mVoice) {
        AXPBADPCMLOOP loop = {value, 0, 0};
        AXSetVoiceAdpcmLoop(voice->mVoice, &loop);
    }
}

extern "C" void adpcmVoiceUpdate(sAdpcmVoice* voice) {
    if (voice->mVoice) {
        u32 current = *(u32*)&voice->mVoice->pb.addr.currentAddressHi;
        if (voice->mPhase == 1) {
            if (current < voice->mLastPosition) {
                voice->mPhase = 0;
                adpcmVoiceSetEndAndReloadAdpcm(voice);
            }
        } else if (voice->mPhase == 2) {
            if (current > voice->mNibble[1]) {
                voice->mPhase = 3;
                AXSetVoiceAdpcmLoop(voice->mVoice, (AXPBADPCMLOOP*)&voice->mLoopPredScale);
                AXSetVoiceType(voice->mVoice, 0);
            }
        } else if (voice->mPhase == 3) {
            if (current > voice->mNibble[2]) {
                voice->mPhase = 1;
                adpcmVoiceSetUpLastPartLoop(voice);
            }
        }
        voice->mLastPosition = current;
        if (voice->mMixDirty) {
            adpcmVoiceUpdateRemoteMix(voice);
            adpcmVoiceApplyFader(voice);
        }
    }
}

extern "C" void adpcmVoiceSetVolume(sAdpcmVoice* voice, f32 volume) {
    voice->mVolume = (int)(10.0f * volume);
    if (voice->mVoice) {
        MIXSetFader(voice->mVoice, voice->mVolume);
    }
}

extern "C" void adpcmVoiceDropCallback(void* voice) {}

extern "C" void adpcmVoiceSetMixLevel(sAdpcmVoice* voice, u16 index, u32 level) {
    if (index < 4) {
        u32 clamped = level < 0x8000 ? level : 0x8000;
        voice->mMixLevel[index] = (u16)clamped != 0 ? clamped : 0;   // the lower bound of the clamp (subfic/subfe/and)
        voice->mMixDirty = 1;
    }
}

extern "C" void adpcmVoiceUpdateRemoteMix(sAdpcmVoice* voice) {
    if (!(voice->mFlags & 2)) {
        AXSetVoiceRmtOn(voice->mVoice, 0);
    } else if (!(voice->mMixLevel[0] | voice->mMixLevel[1] | voice->mMixLevel[2] | voice->mMixLevel[3])) {
        AXSetVoiceRmtOn(voice->mVoice, 0);
    } else {
        AXPBRMTMIX mix;
        memset(&mix, 0, sizeof(mix));
        for (int i = 0; i < 4; i++) {
            switch (i) {
            case 0:
                mix.vMain0 = voice->mMixLevel[0];
                break;
            case 1:
                mix.vMain1 = voice->mMixLevel[1];
                break;
            case 2:
                mix.vMain2 = voice->mMixLevel[2];
                break;
            case 3:
                mix.vMain3 = voice->mMixLevel[3];
                break;
            }
        }
        AXSetVoiceRmtOn(voice->mVoice, 1);
        AXSetVoiceRmtMix(voice->mVoice, &mix);
    }
}

extern "C" void adpcmVoiceApplyFader(sAdpcmVoice* voice) {
    if (voice->mFlags & 1) {
        MIXSetFader(voice->mVoice, voice->mVolume);
    } else {
        MIXSetFader(voice->mVoice, -1000);
    }
}

extern "C" void monoStreamWaitBlock(cMonoStreamBlock* block) {
    if (block->mBusy) {
        u32 start = OSGetTick();
        while (block->mBusy) {
            if ((f32)(OSGetTick() - start) / (f32)OS_TIMER_CLOCK >= 1.5f) {
                block->mBusy = 0;
                break;
            }
        }
    }
}

cMonoAdpcmStream::cMonoAdpcmStream(u32 step, u32 start) : mFile(), mPlayed(0), mVoice(step, start), mField9C(0), mQueue(0) {
}

// makes the two pools (20 blocks and 20 ranges)
void cMonoAdpcmStream::createPools() {
    heapAlignTop(0x20, 0, 10);
    createStreamPool(this, mBlocks, 0x14, 0x2C);
    createStreamPool(this, mRanges, 0x14, 0x10);
}

void cMonoAdpcmStream::destroyPools() {}

// the per-frame state machine
void cMonoAdpcmStream::update() {
    switch (mState) {
    case 1:
        switch (mCommand) {
        case 1: {
            cMonoStreamBlock* block = mQueue;
            if (!block) {
                break;
            }
            if (block->mRequest) {
                if (isStreamingRequestFinished(block->mRequest)) {
                    if (monoStreamSetUpVoiceAndCopyBlock(this, block)) {
                        mCommand = 0;
                    }
                }
            } else if (block->mRange) {
                monoStreamQueueBlockRead(this, block);
            }
            break;
        }
        case 2:
            monoStreamStop(this);
            break;
        case 0:
            break;
        }
        break;
    case 4:
        if (mCommand == 2) {
            monoStreamStop(this);
        } else if (mVoice.mVoice) {
            monoStreamReleaseStartedBlocks(this);
            monoStreamCopyReadyBlocks(this);
            u32 current = *(u32*)&mVoice.mVoice->pb.addr.currentAddressHi;
            if (current < mFieldA0) {
                monoStreamQueueNextPart(this, 1);
            } else if (current >= mVoice.mNibble[1] && mFieldA0 < mVoice.mNibble[1]) {
                monoStreamQueueNextPart(this, 0);
            }
            mFieldA0 = current;
        }
        break;
    case 5:
        monoStreamStop(this);
        break;
    case 2:
        if (mCommand == 2) {
            monoStreamStop(this);
        }
        break;
    case 3:
        break;
    }
}

extern "C" void monoStreamStop(cMonoAdpcmStream* self) {
    self->mField9C = self->mVoice.mField5C;
    if (self->mVoice.mVoice) {
        AXSetVoiceState(self->mVoice.mVoice, 0);
        MIXReleaseChannel(self->mVoice.mVoice);
        AXFreeVoice(self->mVoice.mVoice);
        self->mVoice.mVoice = 0;
    }
    self->mPlayed = 0;
    self->mField9C = 0;
    self->mVoice.mField5C = 0;
    if (self->mFile[0] > 0) {
        closeGameFile(self->mFile[0]);
        self->mFile[0] = 0;
    }
    if (self->mFile[1] > 0) {
        closeGameFile(self->mFile[1]);
        self->mFile[1] = 0;
    }
    self->mState = 0;
    monoStreamReleaseBlocks(self);
}

extern "C" void monoStreamPause(cMonoAdpcmStream* self) {
    self->mPaused = 1;
    if (self->mVoice.mVoice) {
        AXSetVoiceState(self->mVoice.mVoice, 0);
    }
}

extern "C" void monoStreamResume(cMonoAdpcmStream* self) {
    self->mPaused = 0;
    if (self->mVoice.mVoice) {
        if (!self->mHold) {
            AXSetVoiceState(self->mVoice.mVoice, 1);
        }
    }
}

int cMonoAdpcmStream::open(const char* dir, const char* name) {
    if (mFile[0] > 0) {
        return 0;
    }
    mFile[0] = openGameFile(dir, name, 0x4001);
    if (mFile[0] < 0) {
        mFile[0] = 0;
        return 0;
    }
    u32 size = mVoice.mStep * 2;
    u32 fileSize = getGameFileSize(mFile[0]);
    if (size > fileSize - 0x60) {
        size = fileSize - 0x60;
    }
    monoStreamQueueBlock(this, mFile[0], 0, size, mVoice.mByte[0], 0);
    mPlayed = 0;
    mState = 1;
    return 1;
}

int cMonoAdpcmStream::openNext(const char* dir, const char* name) {
    if (mFile[1] != 0) {
        return 0;
    }
    mFile[1] = openGameFile(dir, name, 0x4001);
    if (mFile[1] < 0) {
        mFile[1] = 0;
        return 0;
    }
    return 1;
}

void cMonoAdpcmStream::setVolume(f32 volume) {
    adpcmVoiceSetVolume(&mVoice, volume);
}

extern "C" void monoStreamCopyReadyBlocks(cMonoAdpcmStream* self) {
    cMonoStreamBlock* block = self->mQueue;
    int stop = 0;
    int ready = 0;
    for (; block && !stop; block = block->mNext) {
        if (block->mRequest) {
            if (isStreamingRequestFinished(block->mRequest)) {
                ready = 1;
            } else {
                stop = 1;
            }
        } else if (block->mRange) {
            monoStreamQueueBlockRead(self, block);
            stop = 1;
            ready = 0;
        } else {
            ready = 1;
        }
        if (ready) {
            block->mCall.mBlock = block;
            block->mCall.mOwner = self;
            if (block->mField24) {
                self->mFile[0] = self->mFile[1];
                self->mFile[1] = 0;
                u8* header = (u8*)block->mRequest->mData;
                adpcmVoiceReadHeader(&self->mVoice, header, header[0x60]);
            }
            block->mBusy = 1;
            if (streamCopyBlock(block->mField10, block->mData, (block->mSize + 0x1F) & ~0x1F,
                             (StreamCallback)monoStreamFinishBlockCopy, &block->mCall)) {
                ready = 0;
            } else {
                block->mBusy = 0;
            }
        }
    }
}

extern "C" void monoStreamQueueBlockRead(cMonoAdpcmStream* self, cMonoStreamBlock* block) {
    block->mRequest = queueFileRead(block->mRange->mFile, block->mRange->mStart, block->mRange->mEnd);
    if (block->mRequest) {
        if (block->mRange->mStart == 0) {
            block->mData = (u8*)block->mRequest->mData + 0x60;
        } else {
            block->mData = (u8*)block->mRequest->mData;
        }
    }
}

extern "C" int monoStreamSetUpVoiceAndCopyBlock(cMonoAdpcmStream* self, cMonoStreamBlock* block) {
    u8* header = (u8*)block->mRequest->mData;
    if (!adpcmVoiceAcquireAndSetUp(&self->mVoice, header, header[0x60], 0x40)) {
        if (self->mFile[0] > 0) {
            getGameFile(self->mFile[0]);
            monoStreamStop(self);
            return 0;
        }
    }
    block->mCall.mBlock = block;
    block->mCall.mOwner = self;
    self->mField9C = block->mSize;
    self->mFieldA0 = self->mVoice.mNibble[0];
    int state = self->mState;
    self->mState = 2;
    block->mBusy = 1;
    self->mHold = 1;
    if (streamCopyBlock(block->mField10, block->mData, (block->mSize + 0x1F) & ~0x1F, monoStreamBlockCopiedCallback, &block->mCall)) {
        return 1;
    }
    block->mBusy = 0;
    self->mState = state;
    return 0;
}

// flag = the half of the ring that was played (0 or 1)
extern "C" void monoStreamQueueNextPart(cMonoAdpcmStream* self, u32 flag) {
    u32 offset = self->mField9C;
    u32 start;
    u32 remaining;
    start = self->mVoice.mByte[flag];
    remaining = self->mVoice.mField5C - offset;
    if (remaining >= self->mVoice.mStep) {
        monoStreamQueueBlock(self, self->mFile[0], offset + 0x60, voiceStepOf(&self->mVoice), start, 0);
        self->mField9C += self->mVoice.mStep;
        self->mPlayed = 0;
        return;
    }
    if (self->mFlag || self->mFile[1]) {
        if (remaining == 0) {
            return;
        }
        if (flag == 0) {
            monoStreamQueueBlock(self, self->mFile[0], offset + 0x60, remaining, self->mVoice.mByte[2], 0);
            if (self->mFile[1] == 0) {
                monoStreamQueueBlock(self, self->mFile[0], 0x60, self->mVoice.mStep, self->mVoice.mByte[0], 0);
            } else {
                monoStreamQueueBlock(self, self->mFile[1], 0, self->mVoice.mStep, self->mVoice.mByte[0], 1);
            }
            self->mField9C = self->mVoice.mStep;
            adpcmVoiceSetUpFirstPartLoop(&self->mVoice, remaining);
        } else if (flag == 1) {
            monoStreamQueueBlock(self, self->mFile[0], offset + 0x60, remaining, self->mVoice.mByte[1], 0);
            if (self->mFile[1] == 0) {
                monoStreamQueueBlock(self, self->mFile[0], 0x60, self->mVoice.mStep, self->mVoice.mByte[2], 0);
            } else {
                monoStreamQueueBlock(self, self->mFile[1], 0, self->mVoice.mStep, self->mVoice.mByte[2], 1);
            }
            self->mField9C = self->mVoice.mStep;
            adpcmVoiceSetUpSecondPartLoop(&self->mVoice, remaining);
        }
        self->mPlayed = 0;
    } else {
        if (remaining) {
            monoStreamQueueBlock(self, self->mFile[0], offset + 0x60, remaining, start, 0);
            self->mPlayed = 0;
        }
        if (self->mPlayed < self->mVoice.mStep * 3) {
            monoStreamQueueBlock(self, 0, 0, self->mVoice.mStep - remaining, start + remaining, 0);
            self->mField9C = self->mVoice.mField5C;
            self->mPlayed += self->mVoice.mStep - remaining;
        }
    }
}

extern "C" void monoStreamAppendBlock(cMonoAdpcmStream* self, cMonoStreamBlock* block) {
    cMonoStreamBlock* last = self->mQueue;
    if (!last) {
        self->mQueue = block;
        return;
    }
    while (last->mNext) {
        last = last->mNext;
    }
    last->mNext = block;
}

// the first block of a file skips its 0x60 header bytes in the copy; silence when there is no file
extern "C" void monoStreamQueueBlock(cMonoAdpcmStream* self, int file, u32 offset, u32 size, u32 start, int flag) {
    u32 end;
    int skip = 0;
    cMonoStreamBlock* block = new (self->mBlocks) cMonoStreamBlock;
    if (block) {
        block->mField10 = start;
        block->mSize = size;
        block->mStarted = 0;
        block->mBusy = 0;
        block->mData = 0;
        block->mNext = 0;
        block->mRange = 0;
        block->mRequest = 0;
        block->mField24 = flag;
        if (file) {
            if (offset == 0) {
                skip = 0x60;
            }
            end = size + skip;
            block->mRequest = queueFileRead(file, offset, end);
            if (!block->mRequest) {
                block->mRange = new (self->mRanges) cStreamReadRange;
                if (block->mRange) {
                    block->mRange->mFile = file;
                    block->mRange->mStart = offset;
                    block->mRange->mEnd = end;
                } else {
                    block->mRequest = 0;
                    block->mData = gStreamPlayer->mSilence;
                }
            } else {
                block->mData = (u8*)block->mRequest->mData + skip;
            }
        } else {
            block->mRequest = 0;
            block->mData = gStreamPlayer->mSilence;
        }
        monoStreamAppendBlock(self, block);
    }
}

extern "C" void monoStreamReleaseStartedBlocks(cMonoAdpcmStream* self) {
    int more = 1;
    while (more) {
        if (self->mQueue && self->mQueue->mStarted) {
            if (self->mQueue->mRequest) {
                releaseStreamingRequest(self->mQueue->mRequest);
                self->mQueue->mRequest = 0;
            }
            if (self->mQueue->mRange) {
                delete self->mQueue->mRange;
                self->mQueue->mRange = 0;
            }
            cMonoStreamBlock* block = self->mQueue;
            self->mQueue = block->mNext;
            delete block;
        } else {
            more = 0;
        }
    }
}

extern "C" void monoStreamReleaseBlocks(cMonoAdpcmStream* self) {
    while (self->mQueue) {
        monoStreamWaitBlock(self->mQueue);
        if (self->mQueue->mRequest) {
            releaseStreamingRequest(self->mQueue->mRequest);
            self->mQueue->mRequest = 0;
        }
        if (self->mQueue->mRange) {
            delete self->mQueue->mRange;
            self->mQueue->mRange = 0;
        }
        cMonoStreamBlock* block = self->mQueue;
        self->mQueue = block->mNext;
        delete block;
    }
}

extern "C" void monoStreamBlockCopiedCallback(void* arg) {
    sStreamBlockCall1* call = (sStreamBlockCall1*)arg;
    monoStreamFinishBlockCopy(call);
    if (call) {
        call->mOwner->mHold = 0;
        if (call->mOwner->mVoice.mVoice && !call->mOwner->mPaused) {
            AXSetVoiceState(call->mOwner->mVoice.mVoice, 1);
        }
        call->mOwner->mState = 4;
    }
}

static inline void setMixerVolume(AXVPB* voice, int level) {
    if (voice) {
        MIXSetFader(voice, level);
    }
}

extern "C" void monoStreamFinishBlockCopy(sStreamBlockCall1* call) {
    if (call) {
        if (call->mBlock) {
            call->mBlock->mStarted = 1;
            call->mBlock->mBusy = 0;
        }
        if (call->mOwner) {
            if (call->mOwner->mVoice.mPhase != 3) {
                if (call->mBlock->mField10 == call->mOwner->mVoice.mByte[0]) {
                    adpcmVoiceSetLoopPredScale(&call->mOwner->mVoice, *(u8*)call->mBlock->mData);
                }
            } else {
                call->mOwner->mVoice.mField58 = *(u8*)call->mBlock->mData;
            }
            if (call->mOwner->mPlayed >= call->mOwner->mVoice.mStep * 3) {
                call->mOwner->mState = 5;
                if (call->mOwner->mVoice.mVoice) {
                    setMixerVolume(call->mOwner->mVoice.mVoice, -960);
                }
            }
        }
    }
}

void cMonoAdpcmStream::updateVoices() {
    if (mState == 4) {
        adpcmVoiceUpdate(&mVoice);
    }
}

void cMonoAdpcmStream::setVoiceFlags(int flags) {
    mVoice.mFlags = flags;
    mVoice.mMixDirty = 1;
}

int cMonoAdpcmStream::getVoiceFlags() {
    return mVoice.mFlags;
}

void cMonoAdpcmStream::setMixLevel(u16 index, u16 level) {
    adpcmVoiceSetMixLevel(&mVoice, index, level);
}

u16 cMonoAdpcmStream::getMixLevel(u16 index) {
    return mVoice.mMixLevel[index];
}

cSampleLoader::cSampleLoader() : mHeapSize(0), mHeapStart(0) {}

cSampleLoader::~cSampleLoader() {
    mAllocator.freeAll();
    mAllocator.destroy();
}

extern "C" void sampleLoaderCreate(u32 size) {
    if (!gSampleLoader) {
        gSampleLoader = new cSampleLoader;
        sampleLoaderInitHeap((cSampleLoader*)gSampleLoader, size);
    }
}

extern "C" void sampleLoaderDestroy() {
    if (gSampleLoader) {
        delete (cSampleLoader*)gSampleLoader;
        gSampleLoader = 0;
    }
}

extern "C" void sampleLoaderInitHeap(cSampleLoader* loader, u32 size) {
    loader->mHeapSize = size;
    heapAlignTop(0x20, gCurrentMemoryFrame, 4);
    loader->mHeapStart = (u32)heapAlloc(loader->mHeapSize, gCurrentMemoryFrame, 4);
    if (loader->mHeapStart) {
        sampleLoaderInitAllocator(loader);
    }
}

extern "C" void* sampleLoaderAlloc(void* loader, u32 size) {
    if (size == 0) {
        return 0;
    }
    u32 address = ((cSampleLoader*)loader)->mAllocator.allocate(size);
    return (void*)(address == (u32)-1 ? 0 : address);
}

extern "C" bool sampleLoaderInitAllocator(cSampleLoader* loader) {
    return loader->mAllocator.init(0x100, loader->mHeapStart, loader->mHeapStart + loader->mHeapSize, gCurrentMemoryFrame,
                                   "SampleDataStreamEngine ARAM Heap");
}

extern "C" u32 sampleLoaderGetUsed(void* loader) {
    return ((cSampleLoader*)loader)->mAllocator.getUsed();
}

extern "C" void sampleLoaderPollRead(void* loader) {
    cSampleLoader* self = (cSampleLoader*)loader;
    if (self->mRead.mActive) {
        wakeFileThread();
        sampleReadPoll(&self->mRead);
    }
}

extern "C" int sampleLoaderIsReading(void* loader) {
    return ((cSampleLoader*)loader)->mRead.mActive;
}

extern "C" int sampleLoaderStartRead(void* loader, cSample* sample, void* buffer, const char* path, const char* name) {
    if (((cSampleLoader*)loader)->mRead.mActive) {
        return 0;
    }
    int file = openGameFile(path, name, 0x4001);
    if (file < 0) {
        return 0;
    }
    if (!sampleLoaderStartReadFile((cSampleLoader*)loader, sample, buffer, file, 1)) {
        closeGameFile(file);
        return 0;
    }
    return 1;
}

extern "C" int sampleLoaderStartReadFile(cSampleLoader* loader, cSample* sample, void* buffer, int file, int ownsFile) {
    if (loader->mRead.mActive) {
        return 0;
    }
    return sampleReadBegin(&loader->mRead, file, getGameFileSize(file), sample, buffer, ownsFile);
}

sSampleRead::sSampleRead() {
    sampleReadReset(this);
}

sSampleRead::~sSampleRead() {}

extern "C" void sampleReadReset(sSampleRead* read) {
    read->mActive = 0;
    read->mOwnsFile = 0;
    read->mStarted = 0;
    read->mDone = 0;
    read->mRequest = 0;
    read->mSample = 0;
    read->mBuffer = 0;
    read->mFile = -1;
}

extern "C" int sampleReadBegin(sSampleRead* read, int file, u32 size, cSample* sample, void* buffer, int ownsFile) {
    cStreamingBufferAllocation* request = queueFileRead(file, 0, size);
    if (!request) {
        return 0;
    }
    cGameFile* gameFile = getGameFile(file);
    soundSampleSetDataSize(sample, size - 0x60);
    soundSampleSetName(sample, (u8*)gameFile + 0x6C);
    read->mOwnsFile = ownsFile;
    read->mBuffer = buffer;
    read->mSample = sample;
    read->mRequest = request;
    read->mFile = file;
    read->mActive = 1;
    return 1;
}

extern "C" void sampleReadPoll(sSampleRead* read) {
    if (read->mActive && read->mRequest->mFinished) {
        if (!read->mStarted) {
            read->mStarted = 1;
            if (!soundSampleCopyHeaderAndData(read->mSample, read->mRequest->mData, read->mBuffer, sampleReadDoneCallback, read)) {
                read->mStarted = 0;
            }
        } else if (read->mDone) {
            soundSampleMarkReady(read->mSample);
            sampleReadFinish(read);
        }
    }
}

extern "C" void sampleReadFinish(sSampleRead* read) {
    if (read->mRequest) {
        releaseStreamingRequest(read->mRequest);
        read->mRequest = 0;
    }
    if (read->mOwnsFile && read->mFile >= 0) {
        closeGameFile(read->mFile);
    }
    sampleReadReset(read);
}

extern "C" void sampleReadDoneCallback(sSampleRead* read) {
    if (read) {
        read->mDone = 1;
    }
}
