// The memory arenas (MEM1 and MEM2 heaps with a stack cursor at each end).
#include "game/sHeapArena.h"
#include "game/cLog.h"
#include <stdio.h>
#include <string.h>
#include "revolution/OS.h"

// In address order; some of these words have no reader or writer but keep their space.
int gCurrentMemoryFrame;                           // the current heap (index in the arenas' slots)
u8 gPlatformInitDone;                            // set by main
u8 gMissionActive;                            // set and cleared by cGame
int gHeapArenasUsed;
int gArenaBlock;                           // the OS heap carved for the arenas (0: none)
u8 gArenasSetUp;                            // the arenas are set up
int gOsHeap;
int sHeapFailureSize;
int sHeapFailureInitialSize;
u32 gHeapArenaUnusedA[2];
u32 gHeapArenaUnusedB[2];
cLog* gActiveLog;                         // active log
u32 gHeapArenaUnusedC;
u32 gHeapArenaUnusedD[2];
u32 gHeapArenaUnusedE[2];
u32 gHeapArenaUnusedF[2];
u8 gLogObject[8];                         // the log object (cLog constructs it in place)
char* gCurrentLogScope;                         // the current scope

extern volatile int __OSCurrHeap;

// a mark of a block of that size at the cursor, 0 when the range is full
sHeapMark* sHeapRange::push(int id, int size) {
    sHeapMark* mark = 0;
    if (isFree(id)) {
        int headerSize = 16;
        if (mAlign != 0) {
            headerSize = (mAlign + 15) & ~(mAlign - 1);
            u32 sizePlusAlignDelta = size + mAlign - 1;
            size = sizePlusAlignDelta & ~(mAlign - 1);
        }
        bool fits = true;
        if (!(mFlags & 2)) {
            if (headerSize + size > getFree()) {
                fits = false;
            }
        }
        if (fits) {
            int start;
            int end;
            if (mFlags & 1) {
                end = mCursor;
                start = end - size;
                mark = (sHeapMark*)(start - headerSize);
                mCursor = (int)mark;
            } else {
                mark = (sHeapMark*)mCursor;
                start = (int)mark + headerSize;
                end = start + size;
                mCursor = end;
            }
            mark->mpNext = mpMarks;
            mark->mId = id;
            mark->mStart = start;
            mark->mEnd = end;
            mpMarks = mark;
        }
    }
    return mark;
}

// removes the first mark when it has that id
bool sHeapRange::pop(int id) {
    bool popped = false;
    if (mpMarks && id == mpMarks->mId) {
        if (mFlags & 1) {
            mCursor = mpMarks->mEnd;
        } else {
            int headerSize = 16;
            if (mAlign != 0) {
                headerSize = (mAlign + 15) & ~(mAlign - 1);
            }
            mCursor = mpMarks->mStart - headerSize;
        }
        mpMarks = mpMarks->mpNext;
        popped = true;
    }
    return popped;
}

int sHeapRange::alignedSize(int bytes) const {
    int alignment = mAlign;
    if (alignment != 0) {
        bytes = (bytes + alignment - 1) & ~(alignment - 1);
    }
    return bytes + alignment;
}

int sHeapRange::getFree() const {
    if (!(mFlags & 2)) {
        if (mFlags & 1) {
            return mCursor - mStart;
        }
        return mEnd - mCursor;
    }
    return -1;
}

void sHeapRange::set(int start, int end, u32 flags, u32 alignment) {
    flags |= 0x80000000;
    mStart = start;
    mEnd = end;
    mFlags = flags;
    mAlign = alignment;
    if (flags & 1) {
        mCursor = end;
    } else {
        mCursor = start;
    }
}

void sHeapRange::clear() {
    mpMarks = 0;
    mFlags = 0;
    mStart = 0;
    mEnd = 0;
    mCursor = 0;
    mAlign = 0;
}

bool sHeapRange::isFree(int id) const {
    sHeapMark* mark = mpMarks;
    bool free = true;
    while (mark != 0) {
        if (id != mark->mId) {
            mark = mark->mpNext;
        } else {
            free = false;
            break;
        }
    }
    return free;
}

// (the argument is not read)
extern "C" void heapReportOutOfMemory(u32) {
    cLog* log = gActiveLog;
    if (log) {
        char message[0x200];
        sprintf(message, "Out of memory! (%s)", gCurrentLogScope ? gCurrentLogScope + 0x1C : "");
        log->print(message);
    }
}

// The current heap's free bytes in one arena: from its top to the range's cursor (growing down) or start.
static inline u32 arenaBytesLeft(const sHeapArena& arena, u32 flags) {
    u32 top = arena.mSlots[gCurrentMemoryFrame].mTop;
    u32 limit = (flags & 1) ? arena.mRange.mCursor : arena.mRange.mStart;
    return limit - top;
}

extern "C" u32 heapGetBytesLeft(u32 mask) {
    u32 bytes = 0;
    for (int i = 0; i < 2; ++i) {
        if (mask & (2 << i)) {
            if (gHeapArenas[i].mRange.mFlags & 0x80000000) {
                bytes += arenaBytesLeft(gHeapArenas[i], gHeapArenas[i].mRange.mFlags);
            }
        }
    }
    return bytes;
}

extern "C" u32 heapGetFirstArenaIndex(u32 mask) {
    for (int i = 0; i < 2; ++i) {
        if ((mask & (2 << i)) && (gHeapArenas[i].mRange.mFlags & 0x80000000)) {
            return i;
        }
    }
    return 0;
}

extern "C" u32 heapAlignTop(u32 alignment, int heapId, int mask) {
    u32 top;
    u32 limit;
    sHeapSlot* slot;
    u32 index = heapGetFirstArenaIndex(mask);
    u32 ok = 1;
    int current = gCurrentMemoryFrame;
    if (heapId == current) {
        slot = &gHeapArenas[index].mSlots[current];
        top = slot->mTop;
        if (gHeapArenas[index].mRange.mFlags & 1) {
            limit = gHeapArenas[index].mRange.mCursor;
        } else {
            limit = gHeapArenas[index].mRange.mStart;
        }
        u32 aligned = top;
        aligned += alignment - 1;
        aligned &= ~(alignment - 1);
        if (aligned <= limit) {
            u32 delta = aligned - top;
            if (delta != 0) {
                slot->mTop += delta;
            }
        } else {
            ok = 0;
        }
    } else {
        ok = 0;
    }
    return ok;
}

// size bytes (rounded up to 8) from the top of heap in the first arena of kind (a kind of MEM2 only also may
// fall back: 8 is added and the other arena is tried once, aligned to 32), 0 and a report when nothing fits; the arenas
// used are marked in gHeapArenasUsed
extern "C" void* heapAlloc(u32 size, int heap, int kind) {
    u32 fallback;
    u32 mask = kind;
    u32 index;
    u32 block;
    u32 tries;
    u32 used;
    if ((mask & 6) == 4) {
        mask |= 8;
    }
    used = mask;
    index = heapGetFirstArenaIndex(mask);
    block = 0;
    tries = 0;
    fallback = mask & 8;
    while (!block) {
        int current = gCurrentMemoryFrame;
        if (heap == current) {
            if (size) {
                size += 7;
                size &= ~7;
                u32 limit;
                sHeapArena& arena = gHeapArenas[index];
                if (arena.mRange.mFlags & 1) {
                    limit = arena.mRange.mCursor;
                } else {
                    limit = arena.mRange.mStart;
                }
                const sHeapSlot& slot = arena.mSlots[current];
                u32 top = slot.mTop;
                if (top + size <= limit) {
                    block = top;
                    arena.mSlots[current].mTop += size;
                }
            } else {
                block = gHeapArenas[index].mSlots[current].mTop;
            }
        }
        if (block) {
            continue;
        }
        if (!fallback) {
            break;
        }
        if (++tries >= 2) {
            break;
        }
        if (++index >= 2) {
            index = 0;
        }
        used = mask;
        used &= ~6;
        used |= 2 << index;
        heapAlignTop(0x20, gCurrentMemoryFrame, used);
    }
    if (!block) {
        OSReport("\n\nfailed to allocate %d bytes\n", size);
        OSReport("MEM1 bytes left: %d bytes (%d kb)\n", heapGetBytesLeft(2), heapGetBytesLeft(2) >> 10);
        OSReport("MEM2 bytes left: %d bytes (%d kb)\n", heapGetBytesLeft(4), heapGetBytesLeft(4) >> 10);
        heapReportOutOfMemory(size);
    } else {
        gHeapArenasUsed |= used;
    }
    return (void*)block;
}

extern "C" void heapReleaseNoop(void*, u32, int, int) {}

extern "C" int heapPushSlot(int id) {
    gHeapArenasUsed = 0;
    int current = gCurrentMemoryFrame;
    int ok = 1;
    for (int i = 0; i < 2; ++i) {
        if (gHeapArenas[i].mRange.mFlags & 0x80000000) {
            if (id - 1 == current) {
                int top = gHeapArenas[i].mSlots[current].mTop;
                gHeapArenas[i].mSlots[id].mId = id;
                gHeapArenas[i].mSlots[id].mBase = top;
                gHeapArenas[i].mSlots[id].mTop = top;
            } else {
                ok = 0;
            }
        }
    }
    if (ok) {
        gCurrentMemoryFrame = id;
    }
    return ok;
}

// the slot back to its base, owned by id: the base read first, then id and top stored
static inline void heapSlotRewind(sHeapSlot* slot, int id) {
    int base = slot->mBase;
    slot->mId = id;
    slot->mTop = base;
}

extern "C" int heapPopSlot(int id) {
    gHeapArenasUsed = 0;
    int ok = 1;
    int popped = 0;
    for (int i = 0; i < 2; ++i) {
        if (gHeapArenas[i].mRange.mFlags & 0x80000000) {
            int current = gCurrentMemoryFrame;
            if (id == current) {
                if (current == 0) {
                    heapSlotRewind(&gHeapArenas[i].mSlots[current], current);
                } else {
                    sHeapSlot* slot = &gHeapArenas[i].mSlots[current];
                    slot->mId = -1;
                    slot->mBase = 0;
                    slot->mTop = 0;
                    popped = 1;
                }
            } else {
                ok = 0;
            }
        }
    }
    if (popped) {
        gCurrentMemoryFrame = gCurrentMemoryFrame - 1;
    }
    return ok;
}

extern "C" void* arenaPushBlock(u32 key, u32 size, u32) {
    sHeapArena* arena;
    sHeapRange* range;
    int index = 1;
    u32 roomMem2 = heapGetBytesLeft(4);
    u32 roomMem1 = heapGetBytesLeft(2);
    if (roomMem1 > roomMem2) {
        index = 0;
    }
    arena = &gHeapArenas[index];
    range = &arena->mRange;
    void* block = 0;
    int needed = range->alignedSize(size);
    int limit = (gHeapArenas[index].mRange.mFlags & 1) ? gHeapArenas[index].mRange.mCursor : gHeapArenas[index].mRange.mStart;
    int available = limit - arena->mSlots[gCurrentMemoryFrame].mTop;
    if (needed <= available) {
        block = (void*)range->push(key, size)->mStart;
    } else {
        heapReportOutOfMemory(size);
    }
    return block;
}

extern "C" void arenaPopBlock(u32 key, u32) {
    sHeapMark* mark = gHeapArenas[1].mRange.mpMarks;
    u32 index = 0;
    if (mark && (int)key == mark->mId) {
        index = 1;
    }
    gHeapArenas[index].mRange.pop(key);
}

void* operator new(unsigned long size) {
    return OSAllocFromHeap(__OSCurrHeap, size);
}

extern "C" void* mem2ArenaTake(u32 size) {
    void* block = OSGetMEM2ArenaLo();
    OSSetMEM2ArenaLo((u8*)block + ((size + 31) & ~31));
    return block;
}

// sets up the memory: the OS heap in MEM1 below the top 8 KB (its arena low moved past it), a block of it for
// arena 0 (the whole heap less 0x440, rounded to 32; the log is told first), MEM2 below its top 64 bytes for arena 1
// the arena size as an align-down
extern "C" int heapSetUpArenas() {
    u32 end;
    void* lo = OSGetArenaLo();
    void* hi = OSGetArenaHi();
    lo = OSInitAlloc(lo, (u8*)hi - 0x2000, 1);
    OSSetArenaLo(lo);
    u32 start = ((u32)lo + 31) & ~31;
    end = ((u32)hi - 0x2000) & ~31;
    gArenaBlock = start;
    gOsHeap = OSCreateHeap((void*)start, (void*)end);
    OSSetCurrentHeap(gOsHeap);
    u32 size = end - start - 0x440;
    size &= ~31;
    OSSetArenaLo((void*)end);
    gActiveLog->flush();
    gArenaBlock = (int)OSAllocFromHeap(__OSCurrHeap, size);
    if (!gArenaBlock) {
        sHeapFailureSize = size;
        sHeapFailureInitialSize = size;
        gArenaBlock = (int)OSAllocFromHeap(__OSCurrHeap, size);
    }
    gCurrentMemoryFrame = 0;
    heapSetUpArena(0, gArenaBlock, size);
    void* mem2Hi = OSGetMEM2ArenaHi();
    void* mem2Lo = OSGetMEM2ArenaLo();
    heapSetUpArena(1, (u32)mem2Lo, ((u32)mem2Hi - (u32)mem2Lo - 0x40) & ~31);
    OSSetMEM2ArenaLo(mem2Hi);
    gArenasSetUp = 1;
    return 1;
}

// arena index over size bytes at start: the memory cleared (the 32-byte aligned middle by the locked cache's
// zeroed 64 bytes at 0xE0003FC0 stored in blocks, the ends by memset), the current heap's slot starting at start and the
// range set over it (flags 3, align 8)
extern "C" int heapSetUpArena(int index, u32 start, u32 size) {
    u32 odd;
    u8* block;
    u8* end;
    u32 bulk;
    u32 tail;
    u8* middle;
    u32 head;
    head = 31 - ((start - 1) & 31);
    u32 rest = size - head;
    middle = (u8*)(start + head);
    bulk = rest & ~31;
    tail = rest & 31;
    u32* zeroes = (u32*)0xE0003FC0;
    zeroes[0] = 0;
    zeroes[1] = 0;
    zeroes[2] = 0;
    zeroes[3] = 0;
    zeroes[4] = 0;
    zeroes[5] = 0;
    zeroes[6] = 0;
    zeroes[7] = 0;
    zeroes[8] = 0;
    zeroes[9] = 0;
    zeroes[10] = 0;
    zeroes[11] = 0;
    zeroes[12] = 0;
    zeroes[13] = 0;
    zeroes[14] = 0;
    zeroes[15] = 0;
    DCInvalidateRange(middle, bulk);
    block = middle;
    end = middle + (bulk & ~63);
    while (block < end) {
        LCQueueWait(14);
        LCStoreBlocks(block, zeroes, 2);
        block += 64;
    }
    odd = bulk & 32;
    if (odd) {
        LCQueueWait(14);
        LCStoreBlocks(block, (void*)0xE0003FC0, odd >> 5);
    }
    LCQueueWait(0);
    memset((void*)start, 0, head);
    memset(middle + bulk, 0, tail);
    LCQueueWait(0);
    sHeapArena& arena = gHeapArenas[index];
    s32 current = gCurrentMemoryFrame;
    sHeapSlot* slot = &arena.mSlots[current];
    slot->mId = current;
    slot->mBase = start;
    slot->mTop = start;
    arena.mRange.set(0, start + size, 3, 8);
    return 1;
}

extern "C" void heapReportFailure() {
    if (sHeapFailureSize) {
        gActiveLog->print("Heap failure. over by %d bytes\n", sHeapFailureSize - sHeapFailureInitialSize);
    }
}

extern "C" int heapShutDown() {
    for (u32 i = 0; i < 2; ++i) {
        sHeapArena& arena = gHeapArenas[i];
        arena.mRange.clear();
        for (int j = 0; j < 5; ++j) {
            arena.mSlots[j].mId = -1;
            arena.mSlots[j].mBase = 0;
            arena.mSlots[j].mTop = 0;
        }
    }
    gCurrentMemoryFrame = 0;
    if (gArenaBlock) {
        OSFreeToHeap(__OSCurrHeap, (void*)gArenaBlock);
        OSDestroyHeap(gOsHeap);
    }
    return 1;
}

sHeapArena gHeapArenas[2];
