// The ARAM resource manager ("gcnARAMResourceManager"): the Wii has no ARAM, so the console's ARAM is a range of main memory.
// The transfers are the ARQ ones (a queued post of a read or write request), done at once with memcpy.
#include "game/cBlockAllocator.h"
#include "game/cFreelist.h"
#include "game/cGameFile.h"
#include "game/sFreelistSlot.h"
#include "game/sprite_calls.h"
#include "revolution/BASE.h"
#include "revolution/OS.h"
#include "revolution/VI.h"
#include "game/gcnARAMResourceManager.h"

// One transfer request of the list "ARAM_TransferList"
struct sAramRequest {
  u32 mFreelistLink;
  void (*mpDone)(void*);        // called when the transfer is done; none: the poster waits and frees the record
  void* mpUser;
    volatile u8 mBusy;
};

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long size);
void OSReport(const char*, ...);
sAramRequest* aramTakeRequest();
void aramReleaseRequest(sAramRequest*);
void aramFinishRequest(sAramRequest*);
void aramRunRequest(sAramRequest*, int, int, int, u32, void*, u32);
}

// the static initialiser registers cBlockAllocator's empty destructor (emitted by cTextureCacheARAM)
static cBlockAllocator sAramHeap;           // the ARAM range,
static u8 sAramReady;
static cFreelist* sTransferList;
static int sBlockCount;
static int sTransferCount;
static u32 sAramBase;                       // added to every ARAM address (0)
static u32 sAramUnusedWord;                 // cleared with it, never read
static u8 sWaitForRecord = 1;               // the poster spins until a record is free

// Empty; called after the warning of.
extern "C" void aramOnTransferTimeout() {}

extern "C" void aramRunRequest(sAramRequest* request, int, int type, int, u32 source, void* dest, u32 length) {
    if (type == 0) {
        aramCopyFromMemory(source, (u32)dest, length);
    } else {
        aramCopyToMemory(dest, source, length);
    }
    aramFinishRequest(request);
}

extern "C" int aramInit(u32 start, u32 end, int blockCount, int transferCount, int heap) {
    sBlockCount = blockCount;
    sTransferCount = transferCount;
    sAramHeap.init(blockCount, start, end, heap, "gcnARAMResourceManager ARAM Heap");
    cFreelist* list = (cFreelist*)findFreeSlot();
    if (list) {
        list = freelistCreate(list, sizeof(sAramRequest), sTransferCount, heap, "ARAM_TransferList", 4);
    }
    sTransferList = list;
    sAramUnusedWord = 0;
    sAramBase = 0;
    sAramReady = 1;
    return 1;
}

extern "C" u32 aramGetMemoryAddress(u32 address) {
    return sAramBase + address;
}

extern "C" int aramCopyToMemory(void* dest, u32 source, u32 length) {
    memcpy(dest, (void*)aramGetMemoryAddress(source), length);
    return 1;
}

extern "C" int aramCopyFromMemory(u32 source, u32 dest, u32 length) {
    memcpy((void*)aramGetMemoryAddress(dest), (void*)source, length);
    return 1;
}

extern "C" void aramShutdown() {
    aramWaitForTransfers();
    if (sTransferList) {
        freelistDestroy(sTransferList, 1);
        sTransferList = 0;
    }
    sTransferCount = 0;
    sAramHeap.freeAll();
    sAramHeap.destroy();
    sBlockCount = 0;
    sAramReady = 0;
}

extern "C" void aramWaitForTransfers() {
    PPCSync();
    if (sTransferList) {
        int frames = 0;
        while (sTransferList->mCount - sTransferList->mFreeCount != 0) {
            VIWaitForRetrace();
            frames++;
            if (frames >= 60) {
                OSReport("WARNING: gcnARAMResourceManager- %d transfers failed to finish...\n", sTransferList->mCount - sTransferList->mFreeCount);
                aramOnTransferTimeout();
                break;
            }
        }
    }
}

extern "C" void aramFinishRequest(sAramRequest* request) {
    if (request->mpDone) {
        request->mpDone(request->mpUser);
        request->mBusy = 0;
        aramReleaseRequest(request);
    } else {
        request->mBusy = 0;
    }
}

extern "C" int aramPostRead(void* source, void* dest, u32 length, void (*done)(void*), void* user) {
    u32 address = (u32)source;
    if (!address) {
        return 0;
    }
    sAramRequest* request = aramTakeRequest();
    if (!request) {
        if (!sWaitForRecord) {
            return 0;
        }
        do {
            request = aramTakeRequest();
        } while (!request);
    }
    request->mpDone = done;
    request->mpUser = user;
    request->mBusy = 1;
    DCInvalidateRange(dest, length);
    aramRunRequest(request, 0, 1, 1, address, dest, length);
    if (!done) {
        while (request->mBusy) {
        }
        aramReleaseRequest(request);
    }
    return 1;
}

extern "C" sAramRequest* aramTakeRequest() {
    int level = OSDisableInterrupts();
    sAramRequest* request = (sAramRequest*)freelistTake(sTransferList, 0);
    OSRestoreInterrupts(level);
    if (!request) {
        OSReport("Failed allocating from aram transfer FL\n");
    }
    return request;
}

extern "C" void aramReleaseRequest(sAramRequest* request) {
    freelistRelease(sTransferList, request);
}

extern "C" u32 aramGetFreeRequestCount() {
    return sTransferList->mFreeCount;
}

// the static initialiser of sAramHeap (above)
