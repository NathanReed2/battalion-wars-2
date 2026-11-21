// The game's sample-data stream engine ("SampleDataStreamEngine ARAM Heap"): ADPCM streams over AX voices (music and
// voice-over, cStereoAdpcmStream and cMonoAdpcmStream), the player that owns them (cStreamPlayer) and the sample loader
// (cSampleLoader). The file reader and the name table are cVariationFileProvider and cMusicPlaylist, the Wii remote
// speaker wiimoteSpeaker.
#include "game/cStreamPlayer.h"
#include "game/cMonoStreamBlockList.h"
#include "game/cStereoAdpcmStream.h"
#include "game/cMonoAdpcmStream.h"
#include "game/cSampleLoader.h"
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
#include "game/fxString.h"
#include "game/wiimoteSpeaker.h"

int operator==(const cFxStringBuf& a, const cFxStringBuf& b);

// OSNanosecondsToTicks of the SDK (revolution/OS/OSTime.h)
#define NANOSECONDS_TO_TICKS(nsec) (((nsec) * (OS_TIMER_CLOCK / 125000)) / 8000)

typedef void (*AXOutCallback)();
typedef void (*StreamCallback)(void*);
typedef void (*WPADCallback)(s32 channel, s32 result);

// AX voice functions the SDK headers do not declare.
extern "C" {
void AXSetVoiceAdpcm(AXVPB* vpb, const AXPBADPCM* adpcm);
void AXSetVoiceAdpcmLoop(AXVPB* vpb, const AXPBADPCMLOOP* loop);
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
int soundSampleCopyHeaderAndData(cSample*, void*, void*, void (*)(sSampleRead*), sSampleRead*);
}

extern u8 gSoundSlotsPaused;                                     // set while the audio is suspended (soundEngine)
extern s32 gCurrentMemoryFrame;                                    // heap of the level being set up (1 or 2)

// This unit's functions that other functions call before their definition.
extern "C" {
void fxStringNarrow(const cFxStringBuf* text, char* out, int size);
}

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

f32 gMasterVolume = 1.0f;
f32 gCoVoiceVolume = 1.0f;
f32 gMusicVolume = 1.0f;
f32 gSfxVolume = 1.0f;
f32 gStreamDuckLevel = 1.0f;
s8 gPauseAllHandle = -1;
cStreamPlayer* gStreamPlayer;
cMusicPlaylist* gMusicPlaylist;
AXOutCallback gAXPreviousCallback;
u16 gSavedAuxAReturnVolume;
u16 gSavedAuxBReturnVolume;
u16 gSavedAuxCReturnVolume;
u16 gSavedMasterVolume;
u8 gSoundPausedBeforeHomeMenu;
extern void* gSampleLoader;

extern "C" void stereoStreamWaitBlock(cStereoStreamBlock* block) {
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

cStereoAdpcmStream::cStereoAdpcmStream(u32 step, u32 startLeft, u32 startRight)
    : mFile(), mPlayed(0), mField24(0), mField28(0), mField29(0), mField2A(0), mVoiceLeft(step, startLeft),
      mVoiceRight(step, startRight), mField12C(0), mField130(0), mQueue(0), mCallback(0) {
}

cAdpcmStream::~cAdpcmStream() {}

cStereoStreamBlockList::~cStereoStreamBlockList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cStereoStreamBlockList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cStereoStreamBlock* element = (cStereoStreamBlock*)mRing.mpBegin;
        delete element;
    }
}

cStereoStreamBlock::~cStereoStreamBlock() {}

cStreamReadRangeList::~cStreamReadRangeList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cStreamReadRangeList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cStreamReadRange* element = (cStreamReadRange*)mRing.mpBegin;
        delete element;
    }
}

cStreamReadRange::~cStreamReadRange() {}

// Makes the nodes of a stream pool list in a block of the heap and links them all into the free ring (the same code as
// createFixedPool)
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

// makes the two pools (20 blocks and 26 ranges)
void cStereoAdpcmStream::createPools() {
    heapAlignTop(0x20, 0, 10);
    createStreamPool(this, mBlocks, 0x14, 0x3C);
    createStreamPool(this, mRanges, 0x1A, 0x10);
}

extern "C" int heapGetAllocationHeap(void* object) {
    return ((sAllocHeader*)object)[-1].mHeap;
}

extern "C" void poolNodeInit(sPoolNode* node, sPoolNode* next, sPoolNode* prev, void* owner, u32 size) {
    node->mpNext = next;
    node->mpPrev = prev;
    node->mpOwner = owner;
    node->mSize = size;
}

u32 cStereoStreamBlockList::getElementSize() {
    return mElementSize;
}

u32 cStreamReadRangeList::getElementSize() {
    return mElementSize;
}

void cStereoAdpcmStream::destroyPools() {}

// the per-frame state machine
void cStereoAdpcmStream::update() {
    switch (mState) {
    case 1:
        switch (mCommand) {
        case 1: {
            cStereoStreamBlock* block = mQueue;
            if (!block) {
                break;
            }
            int leftReady = 0;
            int rightReady = 0;
            if (block->mRequest[0]) {
                if (isStreamingRequestFinished(block->mRequest[0])) {
                    leftReady = 1;
                }
            } else if (block->mRange[0]) {
                stereoStreamQueueBlockReads(this, block);
            }
            if (block->mRequest[1]) {
                if (isStreamingRequestFinished(block->mRequest[1])) {
                    rightReady = 1;
                }
            } else if (block->mRange[1]) {
                stereoStreamQueueBlockReads(this, block);
            }
            if (leftReady && rightReady) {
                if (mField28) {
                    if (mField24) {
                        if (stereoStreamSetUpVoices(this, block)) {
                            block->mStarted = 1;
                            stereoStreamReleaseStartedBlocks(this);
                            stereoStreamQueueBlock(this, mFile[0], mFile[1], mField24, mVoiceLeft.mStep * 2, mVoiceLeft.mByte[0],
                                        mVoiceRight.mByte[0], 0);
                            mField12C = mField24;
                            mField24 = 0;
                        }
                    } else if (stereoStreamCopyBlock(this, block)) {
                        mCommand = 0;
                    }
                } else if (stereoStreamSetUpVoices(this, block)) {
                    if (stereoStreamCopyBlock(this, block)) {
                        mCommand = 0;
                    }
                }
            }
            break;
        }
        case 2:
            stereoStreamStop(this);
            break;
        case 0:
            break;
        }
        break;
    case 4:
        if (mCommand == 2) {
            stereoStreamStop(this);
        } else if (mVoiceRight.mVoice) {
            stereoStreamReleaseStartedBlocks(this);
            stereoStreamCopyReadyBlocks(this);
            u32 current = *(u32*)&mVoiceRight.mVoice->pb.addr.currentAddressHi;
            if (current < mField130) {
                stereoStreamQueueNextPart(this, 1);
            } else if (current >= mVoiceRight.mNibble[1] && mField130 < mVoiceRight.mNibble[1]) {
                stereoStreamQueueNextPart(this, 0);
            }
            mField130 = current;
        }
        break;
    case 5:
        stereoStreamStop(this);
        break;
    case 2:
        if (mCommand == 2) {
            stereoStreamStop(this);
        }
        break;
    case 3:
        break;
    }
}

extern "C" void stereoStreamStop(cStereoAdpcmStream* self) {
    self->mField12C = self->mVoiceRight.mField5C;
    if (self->mVoiceLeft.mVoice) {
        AXSetVoiceState(self->mVoiceLeft.mVoice, 0);
        MIXReleaseChannel(self->mVoiceLeft.mVoice);
        AXFreeVoice(self->mVoiceLeft.mVoice);
        self->mVoiceLeft.mVoice = 0;
    }
    if (self->mVoiceRight.mVoice) {
        AXSetVoiceState(self->mVoiceRight.mVoice, 0);
        MIXReleaseChannel(self->mVoiceRight.mVoice);
        AXFreeVoice(self->mVoiceRight.mVoice);
        self->mVoiceRight.mVoice = 0;
    }
    self->mPlayed = 0;
    self->mField12C = 0;
    self->mVoiceLeft.mField5C = 0;
    self->mVoiceRight.mField5C = 0;
    if (self->mFile[0] > 0) {
        closeGameFile(self->mFile[0]);
        self->mFile[0] = 0;
    }
    if (self->mFile[1] > 0) {
        closeGameFile(self->mFile[1]);
        self->mFile[1] = 0;
    }
    if (self->mFile[2] > 0) {
        closeGameFile(self->mFile[2]);
        self->mFile[2] = 0;
    }
    if (self->mFile[3] > 0) {
        closeGameFile(self->mFile[3]);
        self->mFile[3] = 0;
    }
    self->mState = 0;
    stereoStreamReleaseBlocks(self);
}

extern "C" void stereoStreamPause(cStereoAdpcmStream* self) {
    self->mPaused = 1;
    if (self->mVoiceRight.mVoice) {
        AXSetVoiceState(self->mVoiceRight.mVoice, 0);
    }
    if (self->mVoiceLeft.mVoice) {
        AXSetVoiceState(self->mVoiceLeft.mVoice, 0);
    }
}

extern "C" void stereoStreamResume(cStereoAdpcmStream* self) {
    self->mPaused = 0;
    if (!self->mHold) {
        if (self->mVoiceRight.mVoice) {
            AXSetVoiceState(self->mVoiceRight.mVoice, 1);
        }
        if (self->mVoiceLeft.mVoice) {
            AXSetVoiceState(self->mVoiceLeft.mVoice, 1);
        }
    }
}

// the first pair of files when none is open, else the second; a positive start percentage skips that share (a multiple of 0x20 bytes)
extern "C" int stereoStreamOpenFiles(cStereoAdpcmStream* stream, cFxStringBuf file1, cFxStringBuf file2, f32 startPercent) {
    char dir[0xFF];
    char path[0xFF];
    fxStringNarrow(&file1, dir, 0xFF);
    stream->mField2A = 0;
    if (stream->mFile[0] > 0 || stream->mFile[1] > 0) {
        if (stream->mFile[2] > 0) {
            closeGameFile(stream->mFile[2]);
        }
        if (stream->mFile[3] > 0) {
            closeGameFile(stream->mFile[3]);
        }
        stream->mFile[2] = 0;
        stream->mFile[3] = 0;
        fxStringNarrow(&file2, path, 0xFA);
        if (!fxString16EndsWith(file2, cFxStringBuf(".adp"))) {
            strncat(path, "_L.adp", 6);
        }
        stream->mFile[2] = openGameFile(dir, path, 0x4001);
        path[strlen(path) - 5] = 'R';
        stream->mFile[3] = openGameFile(dir, path, 0x4001);
        if (stream->mFile[2] < 0 || stream->mFile[3] < 0) {
            if (stream->mFile[2] > 0) {
                closeGameFile(stream->mFile[2]);
            }
            if (stream->mFile[3] > 0) {
                closeGameFile(stream->mFile[3]);
            }
            stream->mFile[2] = 0;
            stream->mFile[3] = 0;
            return 0;
        }
    } else {
        fxStringNarrow(&file2, path, 0xFA);
        if (!fxString16EndsWith(file2, cFxStringBuf(".adp"))) {
            strncat(path, "_L.adp", 6);
        }
        stream->mFile[0] = openGameFile(dir, path, 0x4001);
        path[strlen(path) - 5] = 'R';
        stream->mFile[1] = openGameFile(dir, path, 0x4001);
        if (stream->mFile[0] < 0 || stream->mFile[1] < 0) {
            if (stream->mFile[0] > 0) {
                closeGameFile(stream->mFile[0]);
            }
            if (stream->mFile[1] > 0) {
                closeGameFile(stream->mFile[1]);
            }
            stream->mFile[0] = 0;
            stream->mFile[1] = 0;
            return 0;
        }
        stream->mField12C = 0;
        if (startPercent > 0.0f) {
            stream->mField28 = 1;
            u32 size = getGameFileSize(stream->mFile[0]) - 0x60;
            f32 sizeF = (f32)size;
            stream->mField24 = (u32)(startPercent / 100.0f * sizeF) & ~0x1F;
        } else {
            stream->mField28 = 0;
        }
        stereoStreamQueueBlock(stream, stream->mFile[0], stream->mFile[1], 0, stream->mVoiceLeft.mStep * 2, stream->mVoiceLeft.mByte[0],
                    stream->mVoiceRight.mByte[0], 0);
        stream->mPlayed = 0;
        stream->mState = 1;
    }
    return 1;
}

// opens the two files of a stream (the left name and the right one, "L" -> "R") and starts it
int cStereoAdpcmStream::open(const char* dir, const char* name) {
    char path[0x100];
    mField2A = 0;
    if (mFile[0] > 0 || mFile[1] > 0) {
        return 0;
    }
    strncpy(path, name, 0xFF);
    mFile[0] = openGameFile(dir, path, 0x4001);
    path[strlen(path) - 5] = 'R';
    mFile[1] = openGameFile(dir, path, 0x4001);
    if (mFile[0] < 0 || mFile[1] < 0) {
        if (mFile[0] > 0) {
            closeGameFile(mFile[0]);
        }
        if (mFile[1] > 0) {
            closeGameFile(mFile[1]);
        }
        mFile[0] = 0;
        mFile[1] = 0;
        return 0;
    }
    u32 sizeLeft = getGameFileSize(mFile[0]);
    u32 sizeRight = getGameFileSize(mFile[1]);
    if (sizeLeft != sizeRight) {
        getGameFile(mFile[0]);
        getGameFile(mFile[1]);
    }
    if (sizeLeft < sizeRight) {
        sizeRight = sizeLeft;
    }
    u32 limit = mVoiceLeft.mStep * 2;
    if (limit > sizeRight - 0x60) {
        limit = sizeRight - 0x60;
    }
    stereoStreamQueueBlock(this, mFile[0], mFile[1], 0, limit, mVoiceLeft.mByte[0], mVoiceRight.mByte[0], 0);
    mPlayed = 0;
    mState = 1;
    return 1;
}

// opens the right channel's files (the second pair), named like the left ones with "L" -> "R"
int cStereoAdpcmStream::openNext(const char* dir, const char* name) {
    char path[0x100];
    if (mFile[2] > 0 || mFile[3] > 0) {
        return 0;
    }
    strncpy(path, name, 0xFF);
    mFile[2] = openGameFile(dir, path, 0x4001);
    path[strlen(path) - 5] = 'R';
    mFile[3] = openGameFile(dir, path, 0x4001);
    if (mFile[2] < 0 || mFile[3] < 0) {
        if (mFile[2] > 0) {
            closeGameFile(mFile[2]);
        }
        if (mFile[3] > 0) {
            closeGameFile(mFile[3]);
        }
        mFile[2] = 0;
        mFile[3] = 0;
        return 0;
    }
    return 1;
}

void cStereoAdpcmStream::setVolume(f32 volume) {
    adpcmVoiceSetVolume(&mVoiceLeft, volume);
    adpcmVoiceSetVolume(&mVoiceRight, volume);
}

// A new block comes from the pool the placement names.
static inline void* operator new(unsigned long size, cFixedPoolListBase& list) {
    return list.alloc(size);
}

extern "C" void stereoStreamCopyReadyBlocks(cStereoAdpcmStream* self) {
    cStereoStreamBlock* block = self->mQueue;
    int stop = 0;
    int ready = 0;
    for (; block && !stop; block = block->mNext) {
        if (block->mRequest[0] && block->mRequest[1]) {
            if (isStreamingRequestFinished(block->mRequest[0]) && isStreamingRequestFinished(block->mRequest[1])) {
                ready = 1;
            } else {
                stop = 1;
            }
        } else if (block->mRange[0] || block->mRange[1]) {
            stereoStreamQueueBlockReads(self, block);
            stop = 1;
            ready = 0;
        } else {
            ready = 1;
        }
        if (ready) {
            block->mCall.mBlock = block;
            block->mCall.mOwner = self;
            if (block->mField34) {
                if (self->mFile[0]) {
                    closeGameFile(self->mFile[0]);
                }
                if (self->mFile[1]) {
                    closeGameFile(self->mFile[1]);
                }
                self->mFile[0] = self->mFile[2];
                self->mFile[2] = 0;
                self->mFile[1] = self->mFile[3];
                self->mFile[3] = 0;
                u8* header = (u8*)block->mRequest[0]->mData;
                adpcmVoiceReadHeader(&self->mVoiceLeft, header, header[0x60]);
                header = (u8*)block->mRequest[1]->mData;
                adpcmVoiceReadHeader(&self->mVoiceRight, header, header[0x60]);
                if (self->mCallback) {
                    self->mCallback();
                }
            }
            streamCopyBlock(block->mField18, block->mData[0], (block->mSize + 0x1F) & ~0x1F, 0, 0);
            block->mBusy = 1;
            if (!streamCopyBlock(block->mField1C, block->mData[1], (block->mSize + 0x1F) & ~0x1F, (StreamCallback)stereoStreamFinishBlockCopy,
                             &block->mCall)) {
                block->mBusy = 0;
            } else {
                ready = 0;
            }
        }
    }
}

extern "C" void stereoStreamQueueBlockReads(cStereoAdpcmStream* self, cStereoStreamBlock* block) {
    if (!block->mRequest[0]) {
        cStreamReadRange* range = block->mRange[0];
        if (range) {
            block->mRequest[0] = queueFileRead(range->mFile, range->mStart, range->mEnd);
            if (block->mRequest[0]) {
                if (block->mRange[0]->mStart == 0) {
                    block->mData[0] = (u8*)block->mRequest[0]->mData + 0x60;
                } else {
                    block->mData[0] = (u8*)block->mRequest[0]->mData;
                }
            }
        }
    }
    if (!block->mRequest[1]) {
        cStreamReadRange* range = block->mRange[1];
        if (range) {
            block->mRequest[1] = queueFileRead(range->mFile, range->mStart, range->mEnd);
            if (block->mRequest[1]) {
                if (block->mRange[1]->mStart == 0) {
                    block->mData[1] = (u8*)block->mRequest[1]->mData + 0x60;
                } else {
                    block->mData[1] = (u8*)block->mRequest[1]->mData;
                }
            }
        }
    }
}

extern "C" int stereoStreamSetUpVoices(cStereoAdpcmStream* self, cStereoStreamBlock* block) {
    int ok = 1;
    u8* header = (u8*)block->mRequest[0]->mData;
    if (!adpcmVoiceAcquireAndSetUp(&self->mVoiceLeft, header, header[0x60], 0)) {
        if (self->mFile[0] > 0) {
            getGameFile(self->mFile[0]);
            ok = 0;
        }
    }
    header = (u8*)block->mRequest[1]->mData;
    if (!adpcmVoiceAcquireAndSetUp(&self->mVoiceRight, header, header[0x60], 0x7F)) {
        if (self->mFile[1] > 0) {
            getGameFile(self->mFile[1]);
            ok = 0;
        }
    }
    if (!ok) {
        stereoStreamStop(self);
    }
    return ok;
}

extern "C" int stereoStreamCopyBlock(cStereoAdpcmStream* self, cStereoStreamBlock* block) {
    block->mCall.mOwner = self;
    block->mCall.mBlock = block;
    streamCopyBlock(block->mField18, block->mData[0], (block->mSize + 0x1F) & ~0x1F, 0, 0);
    self->mField12C += block->mSize;
    self->mField130 = self->mVoiceRight.mNibble[0];
    int state = self->mState;
    self->mState = 2;
    block->mBusy = 1;
    self->mHold = 1;
    if (!streamCopyBlock(block->mField1C, block->mData[1], (block->mSize + 0x1F) & ~0x1F, stereoStreamBlockCopiedCallback, &block->mCall)) {
        self->mState = state;
        block->mBusy = 0;
        return 0;
    }
    if (self->mCallback) {
        self->mCallback();
    }
    return 1;
}

static inline u32 voiceStepOf(const sAdpcmVoice* voice) {
    return voice->mStep;
}

// flag = the half of the ring that was played (0 or 1)
extern "C" void stereoStreamQueueNextPart(cStereoAdpcmStream* self, u32 flag) {
    u32 size;
    u32 left = self->mVoiceLeft.mByte[flag];
    u32 right = self->mVoiceRight.mByte[flag];
    u32 offset = self->mField12C;
    u32 remaining = self->mVoiceRight.mField5C - offset;
    if (remaining >= self->mVoiceRight.mStep) {
        stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], offset + 0x60, voiceStepOf(&self->mVoiceRight), left, right, 0);
        self->mField12C += self->mVoiceRight.mStep;
        self->mPlayed = 0;
        return;
    }
    if (self->mFlag || self->mFile[3]) {
        if (remaining == 0) {
            return;
        }
        if (flag == 0) {
            stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], offset + 0x60, remaining, self->mVoiceLeft.mByte[2],
                        self->mVoiceRight.mByte[2], 0);
            if (self->mFile[3] == 0) {
                stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], 0x60, self->mVoiceLeft.mStep, self->mVoiceLeft.mByte[0],
                            self->mVoiceRight.mByte[0], 0);
            } else {
                stereoStreamQueueBlock(self, self->mFile[2], self->mFile[3], 0, self->mVoiceLeft.mStep, self->mVoiceLeft.mByte[0],
                            self->mVoiceRight.mByte[0], 1);
            }
            self->mField12C = self->mVoiceRight.mStep;
            adpcmVoiceSetUpFirstPartLoop(&self->mVoiceLeft, remaining);
            adpcmVoiceSetUpFirstPartLoop(&self->mVoiceRight, remaining);
        } else if (flag == 1) {
            stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], offset + 0x60, remaining, self->mVoiceLeft.mByte[1],
                        self->mVoiceRight.mByte[1], 0);
            if (self->mFile[3] == 0) {
                stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], 0x60, self->mVoiceLeft.mStep, self->mVoiceLeft.mByte[2],
                            self->mVoiceRight.mByte[2], 0);
            } else {
                stereoStreamQueueBlock(self, self->mFile[2], self->mFile[3], 0, self->mVoiceLeft.mStep, self->mVoiceLeft.mByte[2],
                            self->mVoiceRight.mByte[2], 1);
            }
            self->mField12C = self->mVoiceRight.mStep;
            adpcmVoiceSetUpSecondPartLoop(&self->mVoiceLeft, remaining);
            adpcmVoiceSetUpSecondPartLoop(&self->mVoiceRight, remaining);
        }
        self->mPlayed = 0;
    } else {
        if (remaining) {
            stereoStreamQueueBlock(self, self->mFile[0], self->mFile[1], offset + 0x60, remaining, left, right, 0);
            self->mPlayed = 0;
        }
        if (self->mPlayed < self->mVoiceRight.mStep * 3) {
            size = self->mVoiceLeft.mStep - remaining;
            cStereoStreamBlock* block = new (self->mBlocks) cStereoStreamBlock;
            if (block) {
                block->mField18 = left + remaining;
                block->mField1C = right + remaining;
                block->mSize = size;
                block->mStarted = 0;
                block->mBusy = 0;
                block->mData[0] = 0;
                block->mData[1] = 0;
                block->mNext = 0;
                block->mRange[0] = 0;
                block->mRange[1] = 0;
                block->mField34 = 0;
                block->mRequest[0] = 0;
                block->mRequest[1] = 0;
                block->mData[0] = gStreamPlayer->mSilence;
                block->mData[1] = gStreamPlayer->mSilence;
                stereoStreamAppendBlock(self, block);
            }
            self->mField12C = self->mVoiceRight.mField5C;
            self->mPlayed += self->mVoiceRight.mStep - remaining;
        }
    }
}

extern "C" void stereoStreamAppendBlock(cStereoAdpcmStream* self, cStereoStreamBlock* block) {
    cStereoStreamBlock* last = self->mQueue;
    if (!last) {
        self->mQueue = block;
        return;
    }
    while (last->mNext) {
        last = last->mNext;
    }
    last->mNext = block;
}

// the first block of a file skips its 0x60 header bytes in the copy; silence when a file is missing
extern "C" void stereoStreamQueueBlock(cStereoAdpcmStream* self, int fileLeft, int fileRight, u32 offset, int size, u32 aramLeft, u32 aramRight,
                            int flag) {
    u32 end;
    int skip = 0;
    cStereoStreamBlock* block = new (self->mBlocks) cStereoStreamBlock;
    if (block) {
        block->mField18 = aramLeft;
        block->mField1C = aramRight;
        block->mSize = size;
        block->mStarted = 0;
        block->mBusy = 0;
        block->mData[0] = 0;
        block->mData[1] = 0;
        block->mNext = 0;
        block->mRange[0] = 0;
        block->mRange[1] = 0;
        block->mRequest[0] = 0;
        block->mRequest[1] = 0;
        block->mField34 = flag;
        if (fileLeft && fileRight) {
            if (offset == 0) {
                skip = 0x60;
            }
            end = size + skip;
            block->mRequest[0] = queueFileRead(fileLeft, offset, end);
            if (!block->mRequest[0]) {
                block->mRange[0] = new (self->mRanges) cStreamReadRange;
                if (block->mRange[0]) {
                    block->mRange[0]->mFile = fileLeft;
                    block->mRange[0]->mStart = offset;
                    block->mRange[0]->mEnd = end;
                } else {
                    block->mRequest[0] = 0;
                    block->mData[0] = gStreamPlayer->mSilence;
                }
            } else {
                block->mData[0] = (u8*)block->mRequest[0]->mData + skip;
            }
            block->mRequest[1] = queueFileRead(fileRight, offset, end);
            if (!block->mRequest[1]) {
                block->mRange[1] = new (self->mRanges) cStreamReadRange;
                if (block->mRange[1]) {
                    block->mRange[1]->mFile = fileRight;
                    block->mRange[1]->mStart = offset;
                    block->mRange[1]->mEnd = end;
                } else {
                    block->mRequest[1] = 0;
                    block->mData[1] = gStreamPlayer->mSilence;
                }
            } else {
                block->mData[1] = (u8*)block->mRequest[1]->mData + skip;
            }
        } else {
            block->mRequest[0] = 0;
            block->mRequest[1] = 0;
            block->mData[0] = gStreamPlayer->mSilence;
            block->mData[1] = gStreamPlayer->mSilence;
        }
        stereoStreamAppendBlock(self, block);
    }
}

inline cStreamReadRange::cStreamReadRange() {}

extern "C" void stereoStreamReleaseStartedBlocks(cStereoAdpcmStream* self) {
    int more = 1;
    while (more) {
        if (self->mQueue && self->mQueue->mStarted) {
            if (self->mQueue->mRequest[0]) {
                releaseStreamingRequest(self->mQueue->mRequest[0]);
                self->mQueue->mRequest[0] = 0;
            }
            if (self->mQueue->mRequest[1]) {
                releaseStreamingRequest(self->mQueue->mRequest[1]);
                self->mQueue->mRequest[1] = 0;
            }
            if (self->mQueue->mRange[0]) {
                delete self->mQueue->mRange[0];
                self->mQueue->mRange[0] = 0;
            }
            if (self->mQueue->mRange[1]) {
                delete self->mQueue->mRange[1];
                self->mQueue->mRange[1] = 0;
            }
            cStereoStreamBlock* block = self->mQueue;
            self->mQueue = block->mNext;
            delete block;
        } else {
            more = 0;
        }
    }
}

extern "C" void stereoStreamReleaseBlocks(cStereoAdpcmStream* self) {
    while (self->mQueue) {
        stereoStreamWaitBlock(self->mQueue);
        if (self->mQueue->mRequest[0]) {
            releaseStreamingRequest(self->mQueue->mRequest[0]);
            self->mQueue->mRequest[0] = 0;
        }
        if (self->mQueue->mRequest[1]) {
            releaseStreamingRequest(self->mQueue->mRequest[1]);
            self->mQueue->mRequest[1] = 0;
        }
        if (self->mQueue->mRange[0]) {
            delete self->mQueue->mRange[0];
            self->mQueue->mRange[0] = 0;
        }
        if (self->mQueue->mRange[1]) {
            delete self->mQueue->mRange[1];
            self->mQueue->mRange[1] = 0;
        }
        cStereoStreamBlock* block = self->mQueue;
        self->mQueue = block->mNext;
        delete block;
    }
}

extern "C" void stereoStreamStartVoices(cStereoAdpcmStream* self) {
    if (!self->mPaused) {
        if (self->mVoiceLeft.mVoice) {
            AXSetVoiceState(self->mVoiceLeft.mVoice, 1);
        }
        if (self->mVoiceRight.mVoice) {
            AXSetVoiceState(self->mVoiceRight.mVoice, 1);
        }
    }
    self->mState = 4;
}

extern "C" void stereoStreamBlockCopiedCallback(void* arg) {
    sStreamBlockCall* call = (sStreamBlockCall*)arg;
    stereoStreamFinishBlockCopy(call);
    if (call) {
        call->mOwner->mHold = 0;
        call->mOwner->mField2A = 1;
        if (!call->mOwner->mField29) {
            stereoStreamStartVoices(call->mOwner);
        }
    }
}

// the stream ends once it has played three parts of its length
extern "C" void stereoStreamFinishBlockCopy(sStreamBlockCall* call) {
    if (call) {
        if (call->mBlock) {
            call->mBlock->mStarted = 1;
            call->mBlock->mBusy = 0;
        }
        cStereoAdpcmStream* owner = call->mOwner;
        if (owner) {
            if (owner->mVoiceRight.mPhase != 3) {
                if (call->mBlock->mField1C == owner->mVoiceRight.mByte[0]) {
                    adpcmVoiceSetLoopPredScale(&owner->mVoiceLeft, *call->mBlock->mData[0]);
                    adpcmVoiceSetLoopPredScale(&call->mOwner->mVoiceRight, *call->mBlock->mData[1]);
                }
            } else {
                owner->mVoiceLeft.mField58 = *call->mBlock->mData[0];
                call->mOwner->mVoiceRight.mField58 = *call->mBlock->mData[1];
            }
            if (call->mOwner->mPlayed >= call->mOwner->mVoiceRight.mStep * 3) {
                call->mOwner->mState = 5;
                if (call->mOwner->mVoiceLeft.mVoice) {
                    MIXSetFader(call->mOwner->mVoiceLeft.mVoice, -0x3C0);
                }
                if (call->mOwner->mVoiceRight.mVoice) {
                    MIXSetFader(call->mOwner->mVoiceRight.mVoice, -0x3C0);
                }
            }
        }
    }
}

void cStereoAdpcmStream::updateVoices() {
    if (mState == 4) {
        adpcmVoiceUpdate(&mVoiceLeft);
        adpcmVoiceUpdate(&mVoiceRight);
    }
}

void cStereoAdpcmStream::setVoiceFlags(int flags) {
    mVoiceLeft.mFlags = flags;
    mVoiceLeft.mMixDirty = 1;
    mVoiceRight.mFlags = flags;
    mVoiceRight.mMixDirty = 1;
}

int cStereoAdpcmStream::getVoiceFlags() {
    return mVoiceRight.mFlags;
}

void cStereoAdpcmStream::setMixLevel(u16 index, u16 level) {
    adpcmVoiceSetMixLevel(&mVoiceLeft, index, level);
    adpcmVoiceSetMixLevel(&mVoiceRight, index, level);
}

u16 cStereoAdpcmStream::getMixLevel(u16 index) {
    return mVoiceRight.mMixLevel[index];
}

template class cFixedPoolList<cStreamReadRange>;
template class cFixedPoolList<cStereoStreamBlock>;

cStereoAdpcmStream::~cStereoAdpcmStream() {}

extern "C" void soundCreateSampleLoader(u32 size) {
    sampleLoaderCreate(size);
}

extern "C" void soundInitStreamPlayer() {
    soundInit();
    gAXPreviousCallback = AXRegisterCallback(streamPlayerAXCallback);
    gStreamPlayer = new cStreamPlayer;
    if (gStreamPlayer) {
        streamPlayerCreateStreams(gStreamPlayer);
    }
    if (gMusicPlaylist == 0) {
        gMusicPlaylist = new cMusicPlaylist;
        if (gMusicPlaylist) {
            streamPlayerSetNameTableCallback();
        }
    }
    wiimote_speaker_initialize();
    wiimote_speaker_start();
}

extern "C" void soundUpdateAll(int arg) {
    soundUpdate();
    if (gStreamPlayer) {
        streamPlayerUpdateFade(gStreamPlayer, arg);
    }
    if (gSampleLoader) {
        sampleLoaderPollRead(gSampleLoader);
    }
}

extern "C" void soundResetAll(int arg) {
    if (gStreamPlayer) {
        streamPlayerStopAll(gStreamPlayer);
    }
    soundReset(arg);
    soundBankDestroyAll();
    sampleLoaderDestroy();
}

extern "C" void streamPlayerStartMission() {}

extern "C" void streamPlayerEndMission() {}

extern "C" void soundSetListenerMatrix0(void* object) {
    soundSetListenerMatrix(0, object);
}

extern "C" void soundSetListenerMatrix1(void* object) {
    soundSetListenerMatrix(1, object);
}

extern "C" void soundSetViewListenerCount(int count) {
    soundSetListenerCount(count);
}

extern "C" void streamPlayerAXCallback() {
    if (gStreamPlayer) {
        streamPlayerUpdate(gStreamPlayer);
    }
    soundUpdateWiimoteSpeakerMix();
}

extern "C" void nameTableAdvanceGlobal() {
    if (gMusicPlaylist) {
        nameTablePlayNext(gMusicPlaylist);
    }
}

// restores the saved volumes
extern "C" void audioSuspend() {
    if (gAudioPlayer) {
        gPauseAllHandle = gAudioPlayer->pushPauseAll();
    }
    gSavedMasterVolume = AXGetMasterVolume();
    gSavedAuxAReturnVolume = AXGetAuxAReturnVolume();
    gSavedAuxBReturnVolume = AXGetAuxBReturnVolume();
    gSavedAuxCReturnVolume = AXGetAuxCReturnVolume();
    u32 fadeTicks = (OS_TIMER_CLOCK / 1000) * 300;
    u32 auxTicks = (OS_TIMER_CLOCK / 1000) * 250;
    u32 start = OSGetTick();
    u32 now = start;
    while (now - start < fadeTicks) {
        u32 elapsed = now - start;
        f32 master = (f32)(elapsed / fadeTicks);
        master = clamp(master, 0.0f, 1.0f);
        f32 aux = (f32)(elapsed / auxTicks);
        aux = clamp(aux, 0.0f, 1.0f);
        if (master > 0.0f) {
            master = 1.0f / master;
        }
        if (aux > 0.0f) {
            aux = 1.0f / aux;
        }
        AXSetMasterVolume((u16)((f32)gSavedMasterVolume * master));
        AXSetAuxAReturnVolume((u16)((f32)gSavedAuxAReturnVolume * aux));
        AXSetAuxBReturnVolume((u16)((f32)gSavedAuxBReturnVolume * aux));
        AXSetAuxCReturnVolume((u16)((f32)gSavedAuxCReturnVolume * aux));
        now = OSGetTick();
    }
    gSoundPausedBeforeHomeMenu = gSoundSlotsPaused;
    soundPause();
    AXRegisterCallback(gAXPreviousCallback);
    gAXPreviousCallback = 0;
    AXSetMasterVolume(0x8000);
    wiimote_speaker_home_button_start();
}

extern "C" void audioResume() {
    AXSetAuxAReturnVolume(gSavedAuxAReturnVolume);
    AXSetAuxBReturnVolume(gSavedAuxBReturnVolume);
    AXSetAuxCReturnVolume(gSavedAuxCReturnVolume);
    AXSetMasterVolume(gSavedMasterVolume);
    if (gAudioPlayer) {
        gAudioPlayer->removePausedState(gPauseAllHandle);
    }
    soundResume();
    wiimote_speaker_home_button_finish();
    gAXPreviousCallback = AXRegisterCallback(streamPlayerAXCallback);
}

cAdpcmStream::cAdpcmStream() : mState(0), mCommand(0), mFlag(0), mPaused(0), mHold(0) {}

// flag set for a non-looping stream
extern "C" void streamRequestStart(cAdpcmStream* stream, int flag) {
    stream->mFlag = flag;
    stream->mCommand = 1;
}

extern "C" void streamRequestStop(cAdpcmStream* stream) {
    stream->mCommand = 2;
    stream->mFlag = 0;
}

cStreamPlayer::cStreamPlayer() {
    mMono = 0;
    mStereoA = 0;
    mStereoB = 0;
    mVolume = 1.0f;
    mAmbienceVolume = 1.0f;
    mField18 = 1.0f;
    mDepth = 0;
    mField28 = 1.0f;
    mField2C = 1.0f;
    mSilence = 0;
    streamPlayerResetPauseStack(this);
}

extern "C" void streamPlayerCreateStreams(cStreamPlayer* player) {
    heapAlignTop(0x20, 0, 4);
    u8* memory = (u8*)heapAlloc(0x4B100, 0, 4);
    memset(memory, 0, 0x4B100);
    DCFlushRange(memory, 0x4B100);
    u32 monoStart = (u32)memory + 0x100;
    u32 stereoAStart = monoStart + 0x10000 - 0x1000;
    u32 stereoBStart = stereoAStart + 0x20000 - 0x2000;
    player->mMono = new cMonoAdpcmStream(0x5000, monoStart);
    if (player->mMono) {
        player->mMono->setMixLevel(0, 0x8000);
        player->mMono->setMixLevel(1, 0x8000);
        player->mMono->setMixLevel(2, 0x8000);
        player->mMono->setMixLevel(3, 0x8000);
        player->mMono->setVoiceFlags(1);
        player->mMono->createPools();
    }
    player->mStereoA = new cStereoAdpcmStream(0x5000, stereoAStart, stereoAStart + 0x10000 - 0x1000);
    if (player->mStereoA) {
        player->mStereoA->setMixLevel(0, 0x8000);
        player->mStereoA->setMixLevel(1, 0x8000);
        player->mStereoA->setMixLevel(2, 0x8000);
        player->mStereoA->setMixLevel(3, 0x8000);
        player->mStereoA->setVoiceFlags(1);
        player->mStereoA->createPools();
    }
    player->mStereoB = new cStereoAdpcmStream(0x5000, stereoBStart, stereoBStart + 0x10000 - 0x1000);
    if (player->mStereoB) {
        player->mStereoB->setMixLevel(0, 0x8000);
        player->mStereoB->setMixLevel(1, 0x8000);
        player->mStereoB->setMixLevel(2, 0x8000);
        player->mStereoB->setMixLevel(3, 0x8000);
        player->mStereoB->setVoiceFlags(1);
        player->mStereoB->createPools();
    }
    heapAlignTop(0x20, 0, 4);
    player->mSilence = (u8*)heapAlloc(0x5000, 0, 4);
    memset(player->mSilence, 0, 0x5000);
}

cMonoAdpcmStream::~cMonoAdpcmStream() {}

cMonoStreamBlockList::~cMonoStreamBlockList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cMonoStreamBlockList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cMonoStreamBlock* element = (cMonoStreamBlock*)mRing.mpBegin;
        delete element;
    }
}

// the rise stepped in place, then clamped
extern "C" void streamPlayerUpdateFade(cStreamPlayer* player, int flag) {
    wakeFileThread();
    if (gAudioPlayer && gAudioPlayer->getValue()) {
        int value = gAudioPlayer->getValue() - 1;
        if (value == 0 && flag == 0) {
            gAudioPlayer->resumeAll();
        }
        gAudioPlayer->setValue(value);
    }
    streamPlayerUpdateStereoBDuck(player);
    if (flag) {
        if (player->mField2C > 0.75f) {
            player->mField2C = clampByOd(player->mField2C - 0.05f, 0.0f, 1.0f);
        }
    } else if (player->mField2C < 1.0f) {
        player->mField2C += 0.05f;
        player->mField2C = clampInPlace(player->mField2C, 0.0f, 1.0f);
    }
    streamPlayerSetStereoBVolume(player, player->mField18);
    if (player->mMono) {
        player->mMono->update();
    }
    if (player->mStereoA) {
        player->mStereoA->update();
    }
    if (player->mStereoB) {
        player->mStereoB->update();
    }
}

extern "C" void streamPlayerStopAll(cStreamPlayer* player) {
    if (player->mMono) {
        streamRequestStop(player->mMono);
    }
    if (player->mStereoA) {
        streamRequestStop(player->mStereoA);
    }
    if (player->mStereoB) {
        streamRequestStop(player->mStereoB);
    }
    streamPlayerResetPauseStack(player);
}

extern "C" void streamPlayerUpdate(cStreamPlayer* player) {
    if (player->mMono) {
        player->mMono->updateVoices();
    }
    if (player->mStereoA) {
        player->mStereoA->updateVoices();
    }
    if (player->mStereoB) {
        player->mStereoB->updateVoices();
    }
}

// The player behind the "sound" handle the script-side declarations pass.
static inline cStreamPlayer* playerOf(void* sound) {
    return (cStreamPlayer*)sound;
}

extern "C" int streamPlayerStartMono(void* sound, const char* file1, const char* file2, int a) {
    if (gAudioPlayer->getValue()) {
        return 0;
    }
    if (!file2[0]) {
        return 0;
    }
    if (playerOf(sound)->mMono) {
        int result = playerOf(sound)->mMono->open(file1, file2);
        streamRequestStart(playerOf(sound)->mMono, a == 0);
        streamPlayerSetMonoVolume(playerOf(sound), 0.0f);
        return result;
    }
    return 0;
}

extern "C" void streamPlayerStopMono(void* sound) {
    cStreamPlayer* player = (cStreamPlayer*)sound;
    if (player->mMono) {
        streamRequestStop(player->mMono);
    }
}

extern "C" int streamPlayerIsMonoFinished(void* sound) {
    cStreamPlayer* player = (cStreamPlayer*)sound;
    cMonoAdpcmStream* mono = player->mMono;
    if (mono) {
        return mono->mField9C == mono->mVoice.mField5C && mono->mState == 0;
    }
    return 1;
}

extern "C" int streamPlayerIsStereoFinished(cStreamPlayer* player, cStereoAdpcmStream* stream) {
    if (stream) {
        return stream->mField12C == stream->mVoiceRight.mField5C && stream->mState == 0;
    }
    return 1;
}

extern "C" int streamPlayerIsStereoBFinished(void* sound) {
    cStreamPlayer* player = (cStreamPlayer*)sound;
    return streamPlayerIsStereoFinished(player, player->mStereoB);
}

extern "C" void streamPlayerSetMonoVolume(cStreamPlayer* player, f32 volume) {
    player->mVolume = (f32)pow(10.0, volume / -20.0f);
    if (player->mMono) {
        f32 a = gMasterVolume;
        f32 b = gCoVoiceVolume;
        player->mMono->setVolume(volume + streamVolumeToDecibels(player, b * a));
    }
}

extern "C" int soundPlayStereoStreamA(void* sound, const char* file1, const char* file2, int a, int mode) {
    if (!file2[0]) {
        return 0;
    }
    if (gAudioPlayer->getValue()) {
        gAudioPlayer->setValue(1);
        streamPlayerUpdateFade(playerOf(sound), 1);
    }
    if (playerOf(sound)->mStereoA) {
        if (mode == 1) {
            playerOf(sound)->mStereoA->mField29 = 1;
        } else {
            playerOf(sound)->mStereoA->mField29 = 0;
        }
        int result = playerOf(sound)->mStereoA->open(file1, file2);
        streamRequestStart(playerOf(sound)->mStereoA, a == 0);
        return result;
    }
    return 0;
}

// the factors as
extern "C" void streamPlayerSetStereoAVolumeDb(void* object, f32 value) {
    cStreamPlayer* player = (cStreamPlayer*)object;
    player->mAmbienceVolume = (f32)pow(10.0, value / -20.0f);
    if (player->mStereoA) {
        f32 a = gMasterVolume;
        f32 b = gSfxVolume;
        player->mStereoA->setVolume(value + streamVolumeToDecibels(player, b * a));
    }
}

extern "C" void streamPlayerSetStereoAVolume(cStreamPlayer* player, f32 volume) {
    player->mAmbienceVolume = volume;
    if (player->mStereoA) {
        player->mStereoA->setVolume(streamVolumeToDecibels(player, volume));
    }
}

extern "C" int streamPlayerPlayStereoB(cStreamPlayer* player, cFxStringBuf file1, cFxStringBuf file2) {
    if (gAudioPlayer->getValue()) {
        return 0;
    }
    if (player->mStereoB) {
        int result = stereoStreamOpenFiles(player->mStereoB, file1, file2, 0.0f);
        streamRequestStart(player->mStereoB, 0);
        return result;
    }
    return 0;
}

// starts the music (the second stereo stream); the start percentage is passed on to
extern "C" int streamPlayerRestartStereoB(void* sound, const char* file1, const char* file2, f32 startPercent, int a) {
    cStreamPlayer* player = playerOf(sound);
    if (gAudioPlayer->getValue()) {
        return 0;
    }
    if (!file2[0]) {
        return 0;
    }
    if (player->mStereoB) {
        if (player->mStereoB->mState) {
            streamRequestStop(player->mStereoB);
            player->mStereoB->update();
            player->mStereoB->update();
        }
        int result = stereoStreamOpenFiles(player->mStereoB, cFxStringBuf(file1), cFxStringBuf(file2), startPercent);
        streamRequestStart(player->mStereoB, a == 0);
        return result;
    }
    return 0;
}

extern "C" void streamPlayerStopStereoB(void* sound) {
    cStreamPlayer* player = (cStreamPlayer*)sound;
    if (player->mStereoB) {
        streamRequestStop(player->mStereoB);
    }
}

// volume of the second stereo stream
extern "C" void streamPlayerSetStereoBVolume(cStreamPlayer* player, f32 volume) {
    player->mField18 = volume;
    f32 a = gMasterVolume;
    f32 b = gMusicVolume;
    f32 level = volume * (b * a) * (player->mField28 * player->mField2C);
    if (player->mStereoB) {
        player->mStereoB->setVolume(streamVolumeToDecibels(player, level));
    }
}

extern "C" f32 streamVolumeToDecibels(cStreamPlayer* player, f32 volume) {
    f32 result = -100.0f;
    if (volume >= 1.0e-4f) {
        f32 db = 20.0f * (f32)log10(volume);
        result = minByDifference(db, 60.0f);
        result = maxByDifference(result, -100.0f);
    }
    return result;
}

extern "C" void streamPlayerSetStereoBCallback(cStreamPlayer* player, void (*callback)()) {
    if (player->mStereoB) {
        player->mStereoB->mCallback = callback;
    }
}

extern "C" void streamPlayerPauseAllBase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        streamPlayerPauseAll(player);
    }
    player->mStack[0] = 7;
}

extern "C" void streamPlayerPauseAll(cStreamPlayer* player) {
    if (player->mStereoB) {
        stereoStreamPause(player->mStereoB);
    }
    if (player->mMono) {
        monoStreamPause(player->mMono);
    }
    if (player->mStereoA) {
        stereoStreamPause(player->mStereoA);
    }
}

extern "C" void streamPlayerPauseMonoStereoABase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        streamPlayerPauseMonoStereoA(player);
    }
    player->mStack[0] |= 6;
}

extern "C" void streamPlayerPauseMonoStereoA(cStreamPlayer* player) {
    if (player->mMono) {
        monoStreamPause(player->mMono);
    }
    if (player->mStereoA) {
        stereoStreamPause(player->mStereoA);
    }
}

extern "C" void streamPlayerPauseStereoABase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        if (player->mStereoA) {
            stereoStreamPause(player->mStereoA);
        }
    }
    player->mStack[0] |= 2;
}

extern "C" void streamPlayerResumeAllBase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        streamPlayerResumeAll(player);
    }
    player->mStack[0] = 0;
}

extern "C" void streamPlayerResumeAll(cStreamPlayer* player) {
    if (player->mStereoB) {
        stereoStreamResume(player->mStereoB);
    }
    if (player->mMono) {
        monoStreamResume(player->mMono);
    }
    if (player->mStereoA) {
        stereoStreamResume(player->mStereoA);
    }
}

extern "C" void streamPlayerPauseStereoStopMonoBase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        streamPlayerPauseStereoStopMono(player);
    } else if (player->mMono) {
        streamRequestStop(player->mMono);
        player->mMono->update();
        player->mMono->update();
    }
    player->mStack[0] = 7;
}

extern "C" void streamPlayerPauseStereoStopMono(cStreamPlayer* player) {
    if (player->mStereoB) {
        stereoStreamPause(player->mStereoB);
    }
    if (player->mStereoA) {
        stereoStreamPause(player->mStereoA);
    }
    if (player->mMono) {
        streamRequestStop(player->mMono);
        player->mMono->update();
        player->mMono->update();
    }
}

extern "C" void streamPlayerResumeStereoBase(cStreamPlayer* player) {
    if (player->mDepth == 0) {
        streamPlayerResumeStereo(player);
    }
    player->mStack[0] |= 3;
}

extern "C" void streamPlayerResumeStereo(cStreamPlayer* player) {
    if (player->mStereoB) {
        stereoStreamResume(player->mStereoB);
    }
    if (player->mStereoA) {
        stereoStreamResume(player->mStereoA);
    }
}

extern "C" int streamPlayerComputePausedMask(cStreamPlayer* player) {
    int flags = 0;
    if (player->mStereoB && player->mStereoB->mPaused) {
        flags |= 1;
    }
    if (player->mStereoA && player->mStereoA->mPaused) {
        flags |= 2;
    }
    if (player->mMono && player->mMono->mPaused) {
        flags |= 4;
    }
    return flags;
}

extern "C" void streamPlayerApplyPausedMask(cStreamPlayer* player, int flags) {
    if (player->mStereoB) {
        if (flags & 1) {
            if (!player->mStereoB->mPaused) {
                stereoStreamPause(player->mStereoB);
            }
        } else if (player->mStereoB->mPaused) {
            stereoStreamResume(player->mStereoB);
        }
    }
    if (player->mStereoA) {
        if (flags & 2) {
            if (!player->mStereoA->mPaused) {
                stereoStreamPause(player->mStereoA);
            }
        } else if (player->mStereoA->mPaused) {
            stereoStreamResume(player->mStereoA);
        }
    }
    if (player->mMono) {
        if (flags & 4) {
            if (!player->mMono->mPaused) {
                monoStreamPause(player->mMono);
            }
        } else if (player->mMono->mPaused) {
            monoStreamResume(player->mMono);
        }
    }
}

extern "C" int streamPlayerPauseAllPush(cStreamPlayer* player) {
    streamPlayerPauseAll(player);
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerPauseMonoStereoAPush(cStreamPlayer* player) {
    streamPlayerPauseMonoStereoA(player);
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerPauseStereoAPush(cStreamPlayer* player) {
    if (player->mStereoA) {
        stereoStreamPause(player->mStereoA);
    }
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerResumeAllPush(cStreamPlayer* player) {
    streamPlayerResumeAll(player);
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerPauseStereoStopMonoPush(cStreamPlayer* player) {
    streamPlayerPauseStereoStopMono(player);
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerResumeStereoPush(cStreamPlayer* player) {
    streamPlayerResumeStereo(player);
    return streamPlayerPushPausedState(player);
}

extern "C" int streamPlayerPushPausedState(cStreamPlayer* player) {
    player->mDepth++;
    if (player->mDepth != 0 && player->mDepth < 8) {
        player->mStack[player->mDepth] = streamPlayerComputePausedMask(player);
    } else {
        player->mDepth--;
        return -1;
    }
    return (s8)player->mDepth;
}

extern "C" void streamPlayerRemovePausedState(cStreamPlayer* player, s8 depth) {
    if (depth <= 0) {
        return;
    }
    if (depth >= sizeof(player->mStack)) {
        return;
    }
    player->mStack[depth] = -1;
    if (player->mDepth == 0) {
        player->mDepth = 0;
        streamPlayerApplyPausedMask(player, player->mStack[0]);
        return;
    }
    if (depth < player->mDepth) {
        return;
    }
    player->mDepth--;
    for (;;) {
        if (player->mStack[player->mDepth] != -1) {
            break;
        }
        player->mDepth--;
    }
    streamPlayerApplyPausedMask(player, player->mStack[player->mDepth]);
}

extern "C" void streamPlayerResetPauseStack(cStreamPlayer* player) {
    player->mDepth = 0;
    for (int i = 0; i < 8; i++) {
        player->mStack[i] = -1;
    }
    player->mStack[player->mDepth] = 0;
}

extern "C" void streamPlayerPlayStereoADeferred(cStreamPlayer* player, const char* path, const char* name, int flag) {
    if (gAudioPlayer->getValue()) {
        gAudioPlayer->setValue(1);
        streamPlayerUpdateFade(player, 1);
    }
    soundPlayStereoStreamA(player, path, name, flag, 1);
}

extern "C" void streamPlayerStartStereoAVoices(cStreamPlayer* player) {
    if (gAudioPlayer->getValue()) {
        gAudioPlayer->setValue(1);
        streamPlayerUpdateFade(player, 1);
    }
    if (player->mStereoA) {
        stereoStreamStartVoices(player->mStereoA);
    }
}

extern "C" void streamPlayerStopStereoA(cStreamPlayer* player) {
    if (player->mStereoA) {
        streamRequestStop(player->mStereoA);
    }
}

extern "C" int streamPlayerIsStereoAReady(cStreamPlayer* player) {
    cStereoAdpcmStream* stream = player->mStereoA;
    if (stream) {
        if (stream->mField29) {
            return stream->mField2A;
        }
        return 1;
    }
    return 1;
}

extern "C" void streamPlayerUpdateStereoBDuck(cStreamPlayer* player) {
    f32 one, half, level, step;
    step = 1.5f * gFrameTime;
    level = gStreamDuckLevel;
    half = 0.5f;
    one = 1.0f;
    if (player->mMono) {
        if (player->mMono->mState != 0) {
            if (gCoVoiceVolume > 0.0f && level > half) {
                level -= step;
            }
        } else {
            level = level >= one ? level : level + step;
        }
        level = clampByOd(level, 0.0f, 1.0f);
    }
    gStreamDuckLevel = level;
    player->mField28 = level;
}

extern "C" int streamPlayerIsStereoAFinished(cStreamPlayer* player) {
    return streamPlayerIsStereoFinished(player, player->mStereoA);
}

template class cFixedPoolList<cMonoStreamBlock>;

u32 cMonoStreamBlockList::getElementSize() {
    return mElementSize;
}

cStreamPlayer::~cStreamPlayer() {}
