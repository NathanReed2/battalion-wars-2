// The game-file layer: opening game files by directory and name and what is around it: the read table, the
// streaming buffer and the thread that fills it, memory files; the gzip size, the read-ahead callback, start-up and
// shut-down of the layer, the game file's constructor, destructor and pool; opening, closing, seeking and reading
// disc files (read-ahead blocks, inflate for ".gz"); record readers that byte-swap, language, saving and restoring
// the current view.
#include "game/cGameFile.h"
#include "game/cAsyncFileHost.h"
#include "game/gamefile_calls.h"
#include "game/sFreelistSlot.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/sFileReadRecord.h"
#include "game/cFreelist.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cTextureCopy.h"
#include "game/cTextureRenderTarget.h"
#include "game/sTexture.h"
#include "game/texture_layer_calls.h"
#include "game/sSprite.h"
#include "game/sU8Color.h"
#include "game/net/os_types.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cDiscErrorScreen.h"
#include <stdio.h>
#include <string.h>
#include "game/net/cControllerSlots.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/sVec2.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/sprite_unit_calls.h"
#include "game/sHeapArena.h"
#include "game/engine_core_calls.h"
#include "game/sBounds.h"
#include "game/gcnARAMResourceManager.h"
#include "game/video.h"
#include "game/cShoreGrids.h"
#include "game/cAnimatedModel.h"
#include "game/engineConstants.h"

extern "C" {
int stricmp(const char* a, const char* b);
char* strrchr(const char* string, int c);
char* strcat(char* dst, const char* src);
void* memcpy(void* dst, const void* src, u32 count);
void OSReport(const char* format, ...);

// files and streams
cAsyncFile* __ct__10cAsyncFileFv(cAsyncFile* file);   // cAsyncFile's constructor, called on the member in place
cAsyncFile* __dt__10cAsyncFileFv(cAsyncFile* file, int freeMemory);   // cAsyncFile's destructor

}

// Data of other units.
extern cViewer* gCurrentView;           // the current view
extern const sVec2 kVec2Zero;
extern s32 gDrawLayerCount;                     // draw order base
extern int gCurrentMemoryFrame;                     // 1 or 2 while a level is being set up

u32 gSupportedLanguageMask = 0x3F;                           // languages the game has text for, one bit each

// The read table.
int sReadTableCount;                                  // entries of the table in use
sFileReadRecord* sLastReadRecord;                     // the entry of the file read last
u32 sReadTableBytesPassed;                                  // bytes of the entries passed so far
u32 sLargestReadOfEntry;                                  // largest read of the current entry
bool (*sUnexpectedReadHook)(const char* name, u32 size);  // told of every read the table did not predict
// The streaming buffer and the file thread.
u8* sStreamingBufferBlock;                                  // the buffer's memory block
cFreelist* sStreamingAllocationFreelist;                           // "StreamingBufferAllocations"
cStreamingBufferAllocation* sCurrentStreamingRequest;          // the request the thread is reading
void (*sFileFailureCallback)(int);                         // called with a code when a file operation fails
cFreelist* sGameFileFreelist;                           // "GCN FileBlocks": cGameFile
u8 sStreamingBufferFull;                                   // set once a request found no room
// The zlib module's entry points.
int (*gInflateInit2)(z_stream*, int, const char*, int);  // inflateInit2_
int (*gInflateEnd)(z_stream*);                     // inflateEnd
int (*gInflate)(z_stream*, int);                   // inflate
int sFileThreadReading;                                  // the thread has a read in flight
int sFileServingMode;                                  // host file serving
cFreelist* sGameFileBufferFreelist;                           // "GCN File buffers": cGameFileBuffer
cFreelist* sGameFileGzFreelist;                           // cGameFileGz
cFreelist* sZlibBlockFreelist;                           // zlib's 0x10000-byte blocks
u8 sGameFileLayerReady;                                   // the layer is set up
u8 sForceLanguageFlag[8];                                // forces language 5 when its first byte is set; never written
cViewer* gSavedView;                        // the view saveCurrentView stops using

static sFileReadRecord sFileReadRecords[128];
static cStreamingBufferAllocation sStreamingBufferHead;     // head of both lists
static cStreamingBufferAllocation sStreamingBufferTail;     // tail of both lists
static char sHostRootPath[0x80];                     // first line of hostroot.txt, ending in '/'
static OSThread sFileThread;                       // the file thread
static OSSemaphore sFileThreadWakeSemaphore;                    // wakes the file thread
static OSSemaphore sFileThreadReplySemaphore;                    // the thread answers on this one

static inline void signalFailure(int code) {
    if (sFileFailureCallback) {
        sFileFailureCallback(code);
    }
}

// Notes that `size` bytes of file `name` are being read: follows the read table, else tells the hook.
void noteFileRead(const char* name, u32 size) {
    if (sLastReadRecord && sReadTableCount) {
        u32 limit = sLastReadRecord->mSize;
        if (size < limit) {
            limit = size;
        }
        size = limit;
        if (stricmp(sLastReadRecord->mName, name) == 0) {
            if (sLargestReadOfEntry > limit) {
                limit = sLargestReadOfEntry;
            }
            sLargestReadOfEntry = limit;
        } else {
            sFileReadRecord* end = sFileReadRecords + sReadTableCount;
            for (sFileReadRecord* next = sLastReadRecord + 1; next < end; next++) {
                if (stricmp(next->mName, name) == 0) {
                    while (sLastReadRecord < next) {
                        sReadTableBytesPassed += sLastReadRecord->mSize;
                        sLastReadRecord++;
                    }
                    sLargestReadOfEntry = limit;
                    return;
                }
            }
        }
    }
    if (sUnexpectedReadHook) {
        sUnexpectedReadHook(name, size);
    }
}

void setFileReadHook(bool (*hook)(const char* name, u32 size)) {
    sUnexpectedReadHook = hook;
}

// Reserves size bytes (rounded up to 0x40) in the first gap of the streaming buffer that holds them.
extern "C" cStreamingBufferAllocation* streamingBufferReserve(u32 size) {
    u32 largestGap = 0;
    cStreamingBufferAllocation* next;
    cStreamingBufferAllocation* previous = &sStreamingBufferHead;
    u32 reserve = (size + 0x3F) & ~0x3F;
    next = previous->mNext;
    while (previous && next) {
        u32 gap = next->mBuffer - (previous->mBuffer + previous->mSize);
        largestGap = largestGap > gap ? largestGap : gap;
        if (gap >= reserve) {
            cStreamingBufferAllocation* allocation = (cStreamingBufferAllocation*)freelistTake(sStreamingAllocationFreelist, 0);
            if (allocation) {
                allocation->mBuffer = previous->mBuffer + previous->mSize;
                allocation->mSize = reserve;
                allocation->mNext = next;
                allocation->mPrev = next->mPrev;
                allocation->mPrev->mNext = allocation;
                allocation->mNext->mPrev = allocation;
                allocation->mQueueNext = sStreamingBufferHead.mQueueNext;
                allocation->mQueuePrev = allocation->mQueueNext->mQueuePrev;
                allocation->mQueuePrev->mQueueNext = allocation;
                allocation->mQueueNext->mQueuePrev = allocation;
            }
            return allocation;
        }
        previous = next;
        next = next->mNext;
    }
    if (!sStreamingBufferFull) {
        sStreamingBufferFull = 1;
    }
    return 0;
}

// Waits for the request, takes it out of both lists and gives it back to the pool.
void releaseStreamingRequest(cStreamingBufferAllocation* allocation) {
    streamingBufferWait(allocation);
    cStreamingBufferAllocation* node = &sStreamingBufferHead;
    while (node && node->mNext != allocation) {
        node = node->mNext;
    }
    if (node) {
        allocation->mNext->mPrev = allocation->mPrev;
        allocation->mPrev->mNext = allocation->mNext;
        allocation->mQueueNext->mQueuePrev = allocation->mQueuePrev;
        allocation->mQueuePrev->mQueueNext = allocation->mQueueNext;
        freelistRelease(sStreamingAllocationFreelist, allocation);
        if (sCurrentStreamingRequest == allocation) {
            sCurrentStreamingRequest = 0;
        }
    }
}

// Opens a block of memory as a game file; the handle is the object's address halved.
int openMemoryFile(void* data, u32 size) {
    cGameFile* file = (cGameFile*)freelistTake(sGameFileFreelist, 0);
    if (file) {
        memset(file, 0, sizeof(cGameFile));
        strcpy(file->mName, "MemFile");
        file->mMode = cGameFile::MODE_MEMORY;
        file->mSize = size;
        file->mData = data;
        file->mPosition = 0;
        return (u32)file >> 1;
    }
    signalFailure(0);
    return -1;
}

extern "C" int memoryFileRead(cGameFile* file, void* out, u32 size) {
    if (file->mPosition + size <= file->mSize) {
        memcpy(out, (u8*)file->mData + file->mPosition, size);
        file->mPosition += size;
        return 1;
    }
    signalFailure(2);
    return 0;
}

extern "C" int memoryFileSeek(cGameFile* file, int position) {
    if (position >= 0 && position <= (s32)file->mSize) {
        file->mPosition = position;
        return 1;
    }
    signalFailure(1);
    return 0;
}

extern "C" void memoryFileClose(cGameFile* file) {
    freelistRelease(sGameFileFreelist, file);
}

// Moves the position of a file by delta.
int seekGameFileBy(int handle, int delta) {
    return seekGameFile(handle, delta + getGameFilePosition(handle));
}

// The file behind a handle, 0 for a handle below zero.
cGameFile* getGameFile(int handle) {
    cGameFile* file = (cGameFile*)(handle << 1);
    if (handle < 0) {
        file = 0;
    }
    return file;
}

// Reads a whole file into a new block of the given heap kind; its size goes to *outSize.
void* readWholeGameFile(int handle, u32* outSize, int kind) {
    void* data;
    u32 size = getGameFileSize(handle);
    *outSize = size;
    data = heapAlloc(size, kind, 10);
    seekGameFile(handle, 0);
    readGameFile(handle, data, size);
    return data;
}

// Splits a path (either slash) into directory (".": none) and file name.
void splitGamePath(char* directory, char* name, const char* path) {
    strcpy(directory, path);
    char* slash = strchr(directory, '\\');
    while (slash) {
        *slash = '/';
        slash = strchr(directory, '\\');
    }
    slash = strrchr(directory, '/');
    if (slash) {
        strcpy(name, slash + 1);
        *slash = 0;
    } else {
        strcpy(name, directory);
        strcpy(directory, ".");
    }
}

// Waits up to one second (60 frames) for the file thread to go idle.
void waitForFileThread() {
    u32 frames = 0;
    while (fileThreadIsBusy()) {
        VIWaitForRetrace();
        frames++;
        if (frames >= 60) {
            break;
        }
    }
}

// Drops every request.
void cancelStreamingRequests() {
    waitForFileThread();
    cStreamingBufferAllocation* allocation = sStreamingBufferHead.mQueueNext;
    while (allocation != &sStreamingBufferTail) {
        cStreamingBufferAllocation* next = allocation->mQueueNext;
        releaseStreamingRequest(allocation);
        allocation = next;
    }
}

extern "C" void streamingBufferWait(cStreamingBufferAllocation* allocation) {
    if (streamingGetCurrentRequest() == allocation && allocation->mQueued) {
        u32 start = OSGetTick();
        while (allocation->mQueued) {
            if (gResetHandler) {
                resetUpdate(gResetHandler);
            }
            gDiscErrorScreen->update();
            u32 now = OSGetTick();
            if ((f32)(now - start) / (f32)OS_TIMER_CLOCK >= 1.5f) {
                allocation->mFinished = 1;
                allocation->mQueued = 0;
                break;
            }
        }
    }
}

extern "C" cStreamingBufferAllocation* streamingGetCurrentRequest() {
    return sCurrentStreamingRequest;
}

extern "C" int fileThreadIsBusy() {
    int busy = 1;
    int level = OSDisableInterrupts();
    if (streamingGetCurrentRequest() == 0 && sFileThreadReading == 0) {
        busy = 0;
    }
    OSRestoreInterrupts(level);
    return busy;
}

extern "C" void* fileThreadMain(void*) {
    OSWaitSemaphore(&sFileThreadWakeSemaphore);
    while (true) {
        OSWaitSemaphore(&sFileThreadWakeSemaphore);
        if (sCurrentStreamingRequest == 0 && sFileThreadReading == 0) {
            cStreamingBufferAllocation* allocation;
            bool started = false;
            allocation = sStreamingBufferHead.mQueueNext;
            while (!started && allocation != &sStreamingBufferTail) {
                if (!allocation->mFinished) {
                    sFileThreadReading = 1;
                    sCurrentStreamingRequest = allocation;
                    bool issued = false;
                    if (allocation->mKind == cStreamingBufferAllocation::KIND_FILE) {
                        u32 offset = allocation->mFirstWord << 2;
                        u32 length = allocation->mWordCount << 2;
                        u32 fileSize = asyncFileGetLength(allocation->mFile);
                        if (length + offset > fileSize) {
                            length = fileSize >= offset ? fileSize - offset : 0;
                        }
                        if (length != 0) {
                            if (asyncFileReadAsync(allocation->mFile, allocation->mBuffer, length, offset, streamingFileReadDone)) {
                                started = true;
                                issued = true;
                            }
                        } else {
                            started = false;
                            issued = false;
                        }
                    } else if (allocation->mKind == cStreamingBufferAllocation::KIND_RAW) {
                        aramPostRead(allocation->mSource, allocation->mBuffer, allocation->mRawSize, streamingRawReadDone, allocation);
                        started = true;
                        issued = true;
                    }
                    if (!issued) {
                        allocation->mSucceeded = 0;
                        allocation->mFinished = 1;
                        allocation->mQueued = 0;
                        sFileThreadReading = 0;
                        sCurrentStreamingRequest = 0;
                        signalFailure(3);
                    }
                }
                allocation = allocation->mQueueNext;
            }
        }
        OSSignalSemaphore(&sFileThreadReplySemaphore);
    }
}

// Wakes the file thread and lets the disc state run.
void wakeFileThread() {
    if (sCurrentStreamingRequest == 0 && sFileThreadReading == 0) {
        OSSignalSemaphore(&sFileThreadWakeSemaphore);
        OSWaitSemaphore(&sFileThreadReplySemaphore);
    }
    if (gResetHandler) {
        resetUpdate(gResetHandler);
    }
    gDiscErrorScreen->update();
}

extern "C" void streamingFileReadDone(int, cAsyncFile*) {
    if (sFileThreadReading != 1) {
        return;
    }
    if (sCurrentStreamingRequest) {
        sCurrentStreamingRequest->mSucceeded = 1;
        sCurrentStreamingRequest->mFinished = 1;
        sCurrentStreamingRequest->mQueued = 0;
        sCurrentStreamingRequest = 0;
    }
    sFileThreadReading = 0;
}

extern "C" void streamingRawReadDone(void*) {
    if (sFileThreadReading != 1) {
        return;
    }
    if (sCurrentStreamingRequest) {
        sCurrentStreamingRequest->mSucceeded = 1;
        sCurrentStreamingRequest->mFinished = 1;
        sCurrentStreamingRequest->mQueued = 0;
        sCurrentStreamingRequest = 0;
    }
    sFileThreadReading = 0;
}

extern "C" int streamingBufferInit(u32 size) {
    u32 bufferSize = (size + 3) & ~3;
    sStreamingBufferBlock = (u8*)heapAlloc(bufferSize + 0x40, 0, 4);
    if (!sStreamingBufferBlock) {
        return 0;
    }
    memset(&sStreamingBufferHead, 0, sizeof(sStreamingBufferHead));
    memset(&sStreamingBufferTail, 0, sizeof(sStreamingBufferTail));
    u8* start = (u8*)(((u32)sStreamingBufferBlock + 0x3F) & ~0x3F);
    sStreamingBufferHead.mData = start;
    sStreamingBufferHead.mFinished = 1;
    sStreamingBufferHead.mNext = &sStreamingBufferTail;
    sStreamingBufferHead.mQueueNext = &sStreamingBufferTail;
    sStreamingBufferHead.mBuffer = (u8*)sStreamingBufferHead.mData;
    sStreamingBufferTail.mData = start + bufferSize;
    sStreamingBufferTail.mFinished = 1;
    sStreamingBufferTail.mQueuePrev = &sStreamingBufferHead;
    sStreamingBufferTail.mPrev = &sStreamingBufferHead;
    sStreamingBufferTail.mBuffer = (u8*)sStreamingBufferTail.mData;
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cStreamingBufferAllocation), 0x28, 0, "StreamingBufferAllocations", 10);
    }
    sStreamingAllocationFreelist = freelist;
    if (!sStreamingAllocationFreelist) {
        heapReleaseNoop(sStreamingBufferBlock, sStreamingBufferTail.mBuffer - sStreamingBufferHead.mBuffer + 0x40, 0, 4);
        sStreamingBufferBlock = 0;
        return 0;
    }
    sCurrentStreamingRequest = 0;
    u8* stack = (u8*)heapAlloc(0x4000, 0, 4);
    OSCreateThread(&sFileThread, fileThreadMain, 0, stack + 0x4000, 0x4000, 31, 1);
    OSInitSemaphore(&sFileThreadWakeSemaphore, 1);
    OSInitSemaphore(&sFileThreadReplySemaphore, 1);
    OSResumeThread(&sFileThread);
    return 1;
}

extern "C" void streamingBufferShutdown() {
    cStreamingBufferAllocation* allocation;
    while ((allocation = sStreamingBufferHead.mNext) != &sStreamingBufferTail) {
        sStreamingBufferHead.mNext = allocation->mNext;
        sStreamingBufferHead.mNext->mPrev = &sStreamingBufferHead;
        freelistRelease(sStreamingAllocationFreelist, allocation);
    }
    freelistDestroy(sStreamingAllocationFreelist, 1);
    sStreamingAllocationFreelist = 0;
    heapReleaseNoop(sStreamingBufferBlock, sStreamingBufferTail.mBuffer - sStreamingBufferHead.mBuffer + 0x40, 0, 4);
}

// Queues a read of length bytes at offset from a disc file; 0 when the range is outside the file.
cStreamingBufferAllocation* queueFileRead(int handle, u32 offset, u32 length) {
    u32 bytes;
    cStreamingBufferAllocation* allocation;
    cGameFile* file = (cGameFile*)(handle << 1);
    u32 firstWord = offset >> 2;
    u32 misalignment = offset & 3;
    u32 end = offset + length;
    u32 wordCount = ((end + 3) >> 2) - firstWord;
    noteFileRead(file->mName, end);
    bytes = wordCount << 2;
    allocation = streamingBufferReserve(bytes);
    if (allocation) {
        allocation->mKind = cStreamingBufferAllocation::KIND_FILE;
        allocation->mFile = &file->mStream;
        allocation->mData = allocation->mBuffer + misalignment;
        allocation->mFirstWord = firstWord;
        allocation->mWordCount = wordCount;
        allocation->mSource = 0;
        allocation->mRawSize = 0;
        if (bytes + (firstWord << 2) > getGameFileSize(handle)) {
            releaseStreamingRequest(allocation);
            return 0;
        }
        if (file->mMode == cGameFile::MODE_DISC) {
            allocation->mSucceeded = 0;
            allocation->mFinished = 0;
            allocation->mQueued = 1;
            wakeFileThread();
        } else {
            allocation->mSucceeded = 1;
            allocation->mFinished = 1;
            allocation->mQueued = 0;
            allocation->mFirstWord = 0;
            u32 position = getGameFilePosition(handle);
            seekGameFile(handle, offset);
            readGameFile(handle, allocation->mData, length);
            seekGameFile(handle, position);
        }
    } else {
        signalFailure(2);
    }
    return allocation;
}

// Queues a read of size bytes from an opaque source.
cStreamingBufferAllocation* queueRawRead(void* source, u32 size) {
    cStreamingBufferAllocation* allocation = streamingBufferReserve(size);
    if (allocation) {
        allocation->mKind = cStreamingBufferAllocation::KIND_RAW;
        allocation->mData = allocation->mBuffer;
        allocation->mSource = source;
        allocation->mRawSize = size;
        allocation->mSucceeded = 0;
        allocation->mFinished = 0;
        allocation->mQueued = 1;
        wakeFileThread();
    }
    return allocation;
}

// The request is there and has finished.
int isStreamingRequestFinished(cStreamingBufferAllocation* allocation) {
    if (allocation && allocation->mFinished) {
        return allocation->mFinished;
    }
    return 0;
}

extern "C" void* zlibAlloc(void*, u32 items, u32 size) {
    if (items * size > 0x10000) {
        return 0;
    }
    return freelistTake(sZlibBlockFreelist, 0);
}

extern "C" void zlibFree(void*, void* address) {
    freelistRelease(sZlibBlockFreelist, address);
}

extern "C" u32 gameFileGetGzUnpackedSize(cGameFile* file) {
    cGameFileGz* gz = file->mGz;
    u32 size;
    if (gz->mSize != 0) {
        size = gz->mSize;
    } else {
        s32 resume = -1;
        cGameFileBuffer* buffer = file->mBuffer;
        u32 tail;
        u8 block[32] __attribute__((aligned(32)));
        buffer->mPaused = 1;
        if (buffer->mLoadSlot != -1) {
            asyncFileCancel(&file->mStream);
            resume = buffer->mLoadSlot;
            buffer->mLoadSlot = 0;
        }
        u32 last = file->mSize - 4;
        asyncFileReadAndWait(&file->mStream, block, 32, last & ~3);
        memcpy(&tail, block + (last & 3), 4);
        byteSwapU32Array(&tail, 1);
        if (resume != -1) {
            buffer->startLoad(&file->mStream, resume);
        }
        buffer->mPaused = 0;
        gz->mSize = tail;
        size = tail;
    }
    return size;
}

// result: bytes read, -3 cancelled, -1 failed
// mLoadSlot is volatile: the block-table loop reads it twice per iteration
extern "C" void gameFileReadAheadDone(int result, cAsyncFile* stream) {
    cGameFile* file = (cGameFile*)((u8*)stream - offsetof(cGameFile, mStream));
    cGameFileBuffer* buffer = file->mBuffer;
    if (result == -3) {
        buffer->mLoadSlot = -1;
        buffer->mLoadCount = 0;
        return;
    }
    if (result == -1) {
        buffer->mLoadSlot = -1;
        buffer->mLoadCount = 0;
        return;
    }
    buffer->mBlock[buffer->mLoadSlot] = buffer->mLoadPos >> 15;
    if (result < buffer->mLoadEnd - buffer->mLoadPos) {
        buffer->mLoadCount = (result - 1) / 0x8000 + 1;
        buffer->mAtEnd = 1;
    }
    for (u32 i = 1; i < buffer->mLoadCount; i++) {
        buffer->mBlock[buffer->mLoadSlot + i] = buffer->mBlock[buffer->mLoadSlot] + i;
    }
    buffer->mLoadPos += result;
    if (buffer->mLoadEnd >= file->mSize) {
        buffer->mAtEnd = 1;
    }
    if (buffer->mPaused || buffer->mAtEnd) {
        buffer->mLoadSlot = -1;
        buffer->mLoadCount = 0;
        return;
    }
    int slot = (buffer->mLoadSlot + buffer->mLoadCount) & 3;
    if (buffer->mBlock[slot] != -1) {
        buffer->mLoadSlot = -1;
        buffer->mLoadCount = 0;
        return;
    }
    buffer->mLoadSlot = slot;
    buffer->readAhead(stream, slot);
}

// Sets up the layer: the file pools, the streaming buffer (streamSize bytes) and the host root path.
// The second parameter is not used.
extern "C" void gameFileLayerInit(u32 streamSize, const char*) {
    heapAlignTop(0x20, 0, 10);
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cGameFile), 0x10, 0, "GCN FileBlocks", 10);
    }
    sGameFileFreelist = freelist;
    heapAlignTop(0x20, 0, 4);
    freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x20040, 3, 0, "GCN File buffers", 4);
    }
    sGameFileBufferFreelist = freelist;
    heapAlignTop(0x20, 0, 4);
    freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cGameFileGz), 3, 0, "GCN File buffers", 4);
    }
    sGameFileGzFreelist = freelist;
    heapAlignTop(0x20, 0, 2);
    freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x10000, 3, 0, "GCN File buffers", 2);
    }
    sZlibBlockFreelist = freelist;
    streamingBufferInit(streamSize);
    sFileFailureCallback = 0;
    int handle = openGameFile(".", "hostroot.txt", 1);
    if (handle >= 0) {
        u32 size = getGameFileSize(handle);
        u32 length = size > 0x7E ? 0x7E : size;
        u32 end = length;
        readGameFile(handle, sHostRootPath, length);
        if (sHostRootPath[length - 1] != '/') {
            sHostRootPath[length] = '/';
            end = length + 1;
        }
        sHostRootPath[end] = 0;
        closeGameFile(handle);
    } else {
        sHostRootPath[0] = 0;
    }
    sGameFileLayerReady = 1;
}

extern "C" void gameFileLayerShutdown() {
    sGameFileLayerReady = 0;
    sFileFailureCallback = 0;
    streamingBufferShutdown();
    if (sGameFileFreelist) {
        freelistDestroy(sGameFileFreelist, 1);
        sGameFileFreelist = 0;
    }
    if (sGameFileBufferFreelist) {
        freelistDestroy(sGameFileBufferFreelist, 1);
        sGameFileBufferFreelist = 0;
    }
    if (sGameFileGzFreelist) {
        freelistDestroy(sGameFileGzFreelist, 1);
        sGameFileGzFreelist = 0;
    }
    if (sZlibBlockFreelist) {
        freelistDestroy(sZlibBlockFreelist, 1);
        sZlibBlockFreelist = 0;
    }
}

extern "C" cGameFile* gameFileConstruct(cGameFile* file) {
    file->mFlags = 0;
    file->mBuffer = 0;
    file->mGz = 0;
    file->mMode = 0;
    file->mSize = 0;
    file->mPosition = 0;
    __ct__10cAsyncFileFv(&file->mStream);
    __ct__14cAsyncFileHostFv(file->mAsyncFileHost);
    file->mObserver = 0;
    memset(file->mName, 0, sizeof(file->mName));
    file->mData = 0;
    return file;
}

// Destructor of a game file; frees the object when freeMemory is above zero.
extern "C" cGameFile* gameFileDestruct(cGameFile* file, int freeMemory) {
    if (file) {
        if (file->mBuffer) {
            freelistRelease(sGameFileBufferFreelist, file->mBuffer);
            file->mBuffer = 0;
        }
        if (file->mGz) {
            freelistRelease(sGameFileGzFreelist, file->mGz);
            file->mGz = 0;
        }
        if (&file->mAsyncFileHost) {  // member destructor's this-check
            __dt__14cAsyncFileHostFv(file->mAsyncFileHost, -1);
        }
        __dt__10cAsyncFileFv(&file->mStream, -1);
        if (freeMemory > 0) {
            gameFileFree(file);
        }
    }
    return file;
}

extern "C" void* gameFileAllocate(u32) {
    return freelistTake(sGameFileFreelist, 0);
}

extern "C" void gameFileFree(void* file) {
    freelistRelease(sGameFileFreelist, file);
}

extern "C" void gameFileDelete(cGameFile* file) {
    gameFileDestruct(file, 1);
}

// Reads the unpacked length of a .gz file from the "LN" extra field of its gzip header (8 bytes, little endian).
extern "C" void gameFileReadGzHeaderSize(cGameFile* file) {
    cGameFileBuffer* buffer;
    cAsyncFile* stream = &file->mStream;
    u8* header = 0;
    u32 available = 0;
    bool atEnd = false;
    while (available <= 24 && !atEnd) {
        buffer = file->mBuffer;
        header = buffer->mData + (buffer->mReadSlot << 15) + buffer->mReadOffset;
        atEnd = !buffer->peek(stream, available);
    }
    if (header[0] == 0x1F && header[1] == 0x8B && (header[3] & 4)) {  // gzip magic, FEXTRA
        u32 extraLength = header[10] | (header[11] << 8);
        if (extraLength >= 8 && header[12] == 'L' && header[13] == 'N') {
            u16 length = header[14] | (header[15] << 8);
            u64 size = 0;
            u32 i;
            u32 shift;
            for (i = 0, shift = 0; i < length; i++, shift += 8) {
                size |= (u64)header[16 + i] << shift;
            }
            file->mGz->mSize = size;
        }
    }
}

// on failure frees the file and returns 0 (error hook called with 0)
extern "C" cGameFile* gameFileOpenPath(const char* path, cGameFile* file, int mode) {
    if (asyncFileOpen(&file->mStream, path)) {
        file->mMode = cGameFile::MODE_DISC;
        file->mSize = asyncFileGetLength(&file->mStream);
        file->mPosition = 0;
        if (!(mode & cGameFile::OPEN_UNBUFFERED)) {
            file->mBuffer->mFileSize = file->mSize;
            if (file->mGz) {
                file->restart(0);
                gameFileReadGzHeaderSize(file);
                if (file->mGz->mSize == 0) {
                    file->getSize();  // for its side effect: reads the gzip trailer's size into mGz->mSize
                    file->restart(0);
                }
            } else {
                file->restart(0);
            }
        }
    } else {
        gameFileDelete(file);
        if (sFileFailureCallback) {
            sFileFailureCallback(0);
        }
        file = 0;
    }
    return file;
}

// Whether the file directory/name exists on the disc.
int gameFileExists(const char* directory, const char* name) {
    char path[0x100];
    gameFileBuildPath(path, directory, name);
    return fileExists(path);
}

// Size of the file directory/name on the disc, -1 when it is missing.
int getDiscFileSize(const char* directory, const char* name) {
    char path[0x100];
    gameFileBuildPath(path, directory, name);
    return fileGetDiscSize(path);
}

// path = directory + "/" + name; "." stands for no directory. A leading ".." plus any one character ("../", "..\" too)
// is dropped, repeatedly, while a character follows.
extern "C" void gameFileBuildPath(char* path, const char* directory, const char* name) {
    while (directory[0] == '.' && directory[1] == '.' && directory[2]) {
        directory += 3;
    }
    if (stricmp(directory, ".") == 0) {
        path[0] = 0;
    } else {
        strcpy(path, directory);
        if (path[strlen(path) - 1] != '/') {
            strcat(path, "/");
        }
    }
    strcat(path, name);
}

// Opens a game file; returns its handle (the object's address halved), the result of fileHandlerOpen when that is not
// negative, else -1.
int openGameFile(const char* directory, const char* name, int mode) {
    char path[0x110];
    cGameFile* file = (cGameFile*)gameFileAllocate(sizeof(cGameFile));
    if (file) {
        file = gameFileConstruct(file);
    }
    if (file) {
        if (!(mode & cGameFile::OPEN_UNBUFFERED)) {
            cGameFileBuffer* buffer = (cGameFileBuffer*)freelistTake(sGameFileBufferFreelist, 0);
            file->mBuffer = buffer;
            buffer->init();
            if (!file->mBuffer) {
                gameFileDelete(file);
                return -1;
            }
        }
        strncpy(file->mName, name, 0x3F);
        file->mName[0x3F] = 0;
        int length = strlen(file->mName);
        if (strncmp(".gz", file->mName + length - 3, 3) == 0) {
            cGameFileGz* gz = (cGameFileGz*)freelistTake(sGameFileGzFreelist, 0);
            file->mGz = gz;
            if (!gz) {
                gameFileDelete(file);
                return -1;
            }
            memset(gz, 0, sizeof(z_stream));
            file->mGz->mStream.zalloc = zlibAlloc;
            file->mGz->mStream.zfree = zlibFree;
            file->mGz->mSize = 0;
            file->mGz->mFinished = 0;
            file->mGz->mInflating = 0;
        }
        switch (sFileServingMode) {
        case 0: {
            if (mode & cGameFile::OPEN_HOST) {
                gameFileDelete(file);
                OSReport("PC file serving not supported in this build..\n");
                return -1;
            }
            gameFileBuildPath(path, directory, name);
            int result = fileHandlerOpen(path, mode);
            if (result >= 0) {
                gameFileDelete(file);
                return result;
            }
            file = gameFileOpenPath(path, file, mode);
            break;
        }
        }
        if (!file) {
            return -1;
        }
        return (u32)file >> 1;
    }
    return -1;
}

// Closes a disc file: ends inflate, cancels the read in flight, closes the stream and frees the object.
extern "C" void discFileClose(cGameFile* file) {
    cGameFileGz* gz = file->mGz;
    if (gz && gz->mInflating) {
        gInflateEnd(&gz->mStream);
    }
    if (file->mBuffer) {
        file->mBuffer->mPaused = 1;
        if (file->mBuffer->mLoadSlot != -1) {
            asyncFileCancel(&file->mStream);
        }
    }
    asyncFileClose(&file->mStream);
    gameFileDelete(file);
}

// Closes the game file `handle` (a disc or memory file).
void closeGameFile(int handle) {
    cGameFile* file = (cGameFile*)(handle << 1);
    if (file) {
        if (file->mObserver) {
            file->mObserver->onClosed();
            file->mObserver = 0;
        }
    }
    switch (file->mMode) {
    case cGameFile::MODE_DISC:
        discFileClose(file);
        break;
    case cGameFile::MODE_MEMORY:
        memoryFileClose(file);
        break;
    }
}

// Size of the game file `handle`.
u32 getGameFileSize(int handle) {
    cGameFile* file = (cGameFile*)(handle << 1);
    return file->getSize();
}

// Moves the read position `count` bytes on inside the read-ahead blocks (the caller checked they are loaded).
static inline void skipBuffered(cGameFile* file, int count) {
    cAsyncFile* stream = &file->mStream;
    do {
        u32 available;
        cGameFileBuffer* buffer = file->mBuffer;
        buffer->peek(stream, available);
        u32 size = available < count ? available : count;
        buffer = file->mBuffer;
        buffer->mReadOffset += size;
        buffer->releaseBlocks(&file->mStream);
        count -= size;
    } while (count > 0);
}

// Seeks a disc file. A .gz file only forwards, by reading; others inside the read-ahead blocks, else restart there.
// The backward seek inside the first block does `mReadOffset -= delta` with delta < 0 (the offset moves forward),
// and mPosition is not stored for a disc file.
extern "C" int discFileSeek(cGameFile* file, u32 position) {
    u32 current = file->mPosition;
    if (position == current) {
        return 1;
    }
    if (file->mGz) {
        int delta = position - current;
        if (delta < 0) {
            return 0;
        }
        u8 scratch[0x1000];
        while (delta > 0) {
            u32 size = delta < sizeof(scratch) ? delta : sizeof(scratch);
            discFileRead(file, scratch, size);
            delta -= size;
        }
        return 1;
    }
    int delta = position - current;
    if (delta >= 0 && position < file->mBuffer->mLoadEnd) {
        skipBuffered(file, delta);
        return 1;
    }
    cGameFileBuffer* buffer = file->mBuffer;
    u32 blockStart = buffer->mBlock[buffer->mReadSlot] << 15;
    if (delta < 0 && position >= blockStart) {
        buffer->mReadOffset -= delta;
        return 1;
    }
    file->restart(position);
    return 1;
}

// Seeks the game file `handle` (disc or memory file); 0 for other modes.
int seekGameFile(int handle, int position) {
    cGameFile* file = (cGameFile*)(handle << 1);
    switch (file->mMode) {
    case cGameFile::MODE_DISC:
        return discFileSeek(file, position);
    case cGameFile::MODE_MEMORY:
        return memoryFileSeek(file, position);
    }
    return 0;
}

// Position in the game file `handle`.
u32 getGameFilePosition(int handle) {
    cGameFile* file = (cGameFile*)(handle << 1);
    return file->mPosition;
}

// Reads `size` bytes of a disc file: copied out of the read-ahead blocks, or inflated for a .gz file.
// Returns whether all of them were read.
extern "C" int discFileRead(cGameFile* file, void* out, u32 size) {
    cAsyncFile* stream;
    u32 input;
    u32 outputLeft;
    cGameFileGz* gz;
    cGameFileBuffer* buffer = file->mBuffer;
    u8* dst;
    int remaining;
    bool atEnd;
    if (!buffer) {
        return 0;
    }
    if (!file->mGz) {
        if (file->mPosition + size > file->mSize) {
            return 0;
        }
    } else if (file->mGz->mFinished) {
        return 0;
    }
    dst = (u8*)out;
    remaining = size;
    stream = &file->mStream;
    atEnd = false;
    while (remaining > 0 && (!atEnd || (file->mGz && !file->mGz->mFinished))) {
        noteFileRead(file->mName, file->mPosition);
        gz = file->mGz;
        if (!gz) {
            u32 available;
            u8* src = buffer->mData + (buffer->mReadSlot << 15) + buffer->mReadOffset;
            atEnd = !buffer->peek(stream, available);
            u32 count = available < remaining ? available : remaining;
            memcpy(dst, src, count);
            file->mPosition += count;
            dst += count;
            remaining -= count;
            buffer->mReadOffset += count;
            buffer->releaseBlocks(&file->mStream);
        } else {
            if (!gz->mInflating || (input = gz->mStream.avail_in) == 0 || gz->mStream.next_in == 0) {
                u8* src = buffer->mData + (buffer->mReadSlot << 15) + buffer->mReadOffset;
                atEnd = !buffer->peek(stream, input);
                gz->mStream.next_in = src;
                gz->mStream.avail_in = input;
            }
            gz->mStream.next_out = dst;
            gz->mStream.avail_out = remaining;
            if (!file->mGz->mInflating) {
                gInflateInit2(&gz->mStream, 47, "1.2.3", sizeof(z_stream));  // 47: zlib or gzip header
                file->mGz->mInflating = 1;
            }
            int result = gInflate(&gz->mStream, 2);  // Z_SYNC_FLUSH
            outputLeft = gz->mStream.avail_out;
            u32 produced = remaining - outputLeft;
            dst = gz->mStream.next_out;
            remaining = outputLeft;
            buffer->mReadOffset += input - gz->mStream.avail_in;
            buffer->releaseBlocks(&file->mStream);
            file->mPosition += produced;
            if (result == 1) {  // Z_STREAM_END
                file->mGz->mSize = gz->mStream.total_out;
                file->mGz->mFinished = 1;
                file->mGz->mInflating = 0;
                gInflateEnd(&gz->mStream);
                return remaining == 0;
            }
        }
    }
    if (!file->mStream.mReading) {
        buffer->startLoad(&file->mStream, -1);
    }
    return remaining == 0;
}

// Reads `size` bytes from the game file `handle` (disc or memory file); true when all were read.
// The tracker is told position + size although both readers have advanced mPosition already.
int readGameFile(int handle, void* out, u32 size) {
    cGameFile* file = (cGameFile*)(handle << 1);
    if (size == 0) {
        return 1;
    }
    int result;
    switch (file->mMode) {
    case cGameFile::MODE_DISC:
        result = discFileRead(file, out, size);
        break;
    case cGameFile::MODE_MEMORY:
        result = memoryFileRead(file, out, size);
        break;
    default:
        result = 0;
        break;
    }
    noteFileRead(file->mName, file->mPosition + size);
    return result;
}

// Loads a whole game file into memory (under `key` when it is not 0, else with heapAlloc) and converts its tables
// from little endian to big endian in place; returns the data. Called by fontLoad (cFont code). A negative handle
// leaves data null and the swaps then run on it.
#pragma opt_lifetimes off
#pragma opt_propagation off
extern "C" void* gameFileLoadAndSwap(int handle, u32* outSize, int heap, u32 key) {
    u32 words;
    u16* last;
    u32 i;
    u32 entryCount;
    u8* entry;
    u8* page;
    u8* data = 0;
    if (handle >= 0) {
        u32 size = getGameFileSize(handle);
        *outSize = size;
        if (key) {
            data = (u8*)arenaPushBlock(key, size, 10);
        } else {
            data = (u8*)heapAlloc(size, heap, 10);
        }
        readGameFile(handle, data, size);
    }
    // header: u32 at 0, u16 count and u16 at 4, 4 x u16 at 8, u32 at 0x10, u16 at 0x16
    byteSwapU32Array(data, 1);
    byteSwapU16Array(data + 4, 2);
    byteSwapU16Array(data + 8, 4);
    byteSwapU32Array(data + 0x10, 1);
    byteSwapU16Array(data + 0x16, 1);
    u32 count = *(u16*)(data + 4);
    last = (u16*)(data + (count - 1) * 8);  // record count - 1 of the 8-byte records from +8: u16 at +8, +0xA, +0xC
    u32 span = last[6] - last[4];
    entryCount = last[5] + span;
    int row;
    u32 step;
    u32 j;
    // entries from 0x18: u32 at +0, u16 at +6
    for (i = 0, step = 0; i < entryCount; i++, step += 8) {
        u32 pos = step + 0x18;
        byteSwapU32Array(&data[pos], 1);
        byteSwapU16Array(&data[pos + 6], 1);
    }
    // second table: rows of 4 x u16, then count rows of 2 x u32, then count pages
    // not entryCount * 8: the entry swaps above can reach record count - 1 (i = count - 3)
    entry = data + (last[5] + (last[6] - last[4])) * 8;
    u32 offset = (*(u16*)(entry + 0x16) + entry[0x14] - 1) * 8 + 0x20;   // the row, word and page tables follow
    u32 table = (u32)data + offset;     // the row and word tables as integer addresses
    for (row = 0, step = 0; row < entry[0x15]; row++, step += 8) {
        byteSwapU16Array((void*)(step + table), 4);
    }
    u32 wordOffset = offset + (entry[0x15] / 2 + entry[0x15] % 2) * 8;
    words = (u32)data + wordOffset;
    for (j = 0, step = 0; j < count; j++, step += 8) {
        byteSwapU32Array((void*)(step + words), 2);
    }
    u32 pageOffset = wordOffset + count * 8;
    // pages, stride 0x304: a u32, 0x100 flag bytes, u16 data; the swap count (u32 + set flags) * 256 can exceed the stride
    u32 block;
    for (block = 0, step = 0; block < count; block++, step += 0x304) {
        u32 pagePos = pageOffset + step;
        page = data + pagePos;
        byteSwapU32Array(page, 1);
        u32 total = *(u32*)page;
        u32 flagPos = pagePos + 4;
        for (int k = 0; k < 256; k++) {
            if (data[flagPos]) {
                total++;
            }
            flagPos++;
        }
        byteSwapU16Array(&data[pagePos + 0x104], total << 8);
    }
    return data;
}
#pragma opt_propagation reset
#pragma opt_lifetimes reset

// Record readers that byte-swap what they read, start-up and shut-down glue, the language index,
// and saving / restoring the current view.

extern "C" int gameFileReadSwap2Words(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, 2);
    return result;
}

// Reads size bytes into out and byte-swaps them as words.
int readGameFileWords(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, size >> 2);
    return result;
}

// Reads size bytes into out and byte-swaps them as halfwords.
int readGameFileHalfwords(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU16Array(out, size >> 1);
    return result;
}

extern "C" int gameFileReadSwap4Words(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, 4);
    return result;
}

extern "C" int gameFileReadSwap2DoublewordsAt20(int handle, u8* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU64Array(out + 0x20, 2);
    return result;
}

// the same code as gameFileReadSwap4Words
extern "C" int gameFileReadSwap4WordsWTRH(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, 4);
    return result;
}

extern "C" int gameFileReadSwap4HalfwordsAnd12WordsAt8(int handle, u8* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU16Array(out, 4);
    byteSwapU32Array(out + 8, 12);
    return result;
}

extern "C" int gameFileReadSwap2Halfwords(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU16Array(out, 2);
    return result;
}

extern "C" int gameFileReadSwap6Words(int handle, void* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, 6);
    return result;
}

extern "C" int gameFileReadSwapHalfwordPairs(int handle, u8* out, u32 size) {
    u32 offset;
    u32 count;
    int result;
    u32 i;
    result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    count = size >> 2;
    i = 0;
    offset = 0;
    for (; i < count; i++) {
        byteSwapU16Array(out + offset, 2);
        offset += 4;
    }
    return result;
}

extern "C" int gameFileReadSwap2WordsAt0And28(int handle, u8* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out, 2);
    byteSwapU32Array(out + 0x28, 2);
    return result;
}

extern "C" int gameFileReadSwap4Words2Doublewords9Words(int handle, u8* out, u32 size) {
    int result = readGameFile(handle, out, size);
    if (!result) {
        return result;
    }
    byteSwapU32Array(out + 0x10, 4);
    byteSwapU64Array(out + 0x20, 2);
    byteSwapU32Array(out + 0x30, 9);
    return result;
}

extern "C" void gameFileSwap14Words(void* record) {
    byteSwapU32Array(record, 14);
}

// The caller passes a string and a pointer to the stream buffer size (0x30000); the string goes on to
// gameFileLayerInit, which ignores it.
extern "C" void gameFileStartUp(const char* name, const u32* streamSize) {
    gameFileLayerInit(*streamSize, name);
    gameFileStartUpExtra();
    gameFileStartUpDebug();
}

// also destroys the controller table
extern "C" void gameFileShutDown() {
    gameFileShutDownExtra();
    gControllerTable.destroy();
    gameFileLayerShutdown();
}

u32 getLanguageMask() {
    return gSupportedLanguageMask;
}

void setLanguageMask(u32 mask) {
    gSupportedLanguageMask = mask;
}

// Language index (0 English, 1 French, 2 German, 3 Spanish, 4 Italian) from the console's, 0 when the game has no text
// for it; 5 when sForceLanguageFlag is set.
int getLanguageIndex() {
    int language;
    if (sForceLanguageFlag[0]) {
        language = 5;
    } else {
        switch (SCGetLanguage()) {
        case 1:  // English
        case 6:  // Dutch
            language = 0;
            break;
        case 3:  // French
            language = 1;
            break;
        case 2:  // German
            language = 2;
            break;
        case 4:  // Spanish
            language = 3;
            break;
        case 5:  // Italian
            language = 4;
            break;
        default:
            language = -1;
            break;
        }
    }
    if (language == -1) {
        language = 0;
    }
    if (!((1 << language) & getLanguageMask())) {
        language = 0;
    }
    return language;
}

extern "C" void gameFileStartUpExtra() {}

extern "C" void gameFileStartUpDebug() {}

extern "C" void gameFileShutDownExtra() {}

void saveCurrentView() {
    gSavedView = gCurrentView;
    viewClearCurrent(gCurrentView);
}

void restoreSavedView() {
    videoApplyRenderMode(1);
    if (gSavedView) {
        viewMakeCurrent(gSavedView);
        viewClearRect(gSavedView, gSavedView->mClearColour, 1, 0);
    }
    gSavedView = 0;
}
