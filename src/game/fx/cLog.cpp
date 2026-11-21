// Engine support code: the silent log, debug-log state, freelists, wide strings.
#include "game/cLog.h"
#include "game/cFreelist.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/vsprintf.h"
#include "game/sQuaternion.h"
#include "game/sQuatInterp.h"
#include "game/sSegment.h"
#include "game/sVector4.h"
#include "game/cPhysicsObject.h"
#include "game/net/placement_new.h"
#include "game/sFreelistSlot.h"
#include "game/sSlotChain.h"
#include "game/net/sVec2.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/msl_math_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sHeapArena.h"

extern cLog* gActiveLog;      // active log (owned by sHeapArena)
extern u8 gLogObject[8];

extern "C" {
void operator delete(void*);
}

s32 gDebugLogFiles[16];                   // -1 when free
u8 gFreelistSlots[0x1000];                // the table the named freelists are built in (not used in this unit)
u32 gDebugLogEnabled[2] = {1, 0};
u32 gLastFrameNumber;                       // written by drawState, not used here
s32 gDebugLogFileCount;
u8 gDebugLogFileOpen;
int (*gAssertHandler)();                  // assert handler

cLog::cLog() {
    gActiveLog = this;
}

cLog::~cLog() {
    gActiveLog = 0;
}

void cLog::print(const char*, ...) {
}

void cLog::printLevel(int level, const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
}

void cLog::flush() {
}

extern "C" void logCreate() {
    new (gLogObject) cLog;
}

int cLog::getLevel() {
    return -1;
}

cAnimationStateMachineBase::~cAnimationStateMachineBase() {}

extern "C" {

void slotChainClearSlots(sSlot* slots) {
    for (int i = 0; i < 10; i++) {
        slots[i].mCount = 0;
    }
}

void slotChainHandOutSteps(sSlot* slots) {
    f32 share[10];
    f32 total = 0.0f;
    for (int i = 0; i < 10; i++) {
        if (slots[i].mCount) {
            slots[i].mTime += 1.0f;
            f32 value = (f32)slots[i].mCount / (f32)slots[i].mpNode->mPeriod;
            total += value;
            share[i] = value;
        } else {
            share[i] = 0.0f;
        }
    }
    u32 remaining = (f32)ceil(total);
    for (u32 i = 0; i < 10; i++) {
        if (share[i] >= 1.0f) {
            slots[i].mTime = 1.0f / (f32)floor(share[i]);
            do {
                slots[i].mpNode->mDue = 1;
                slots[i].mpNode = slots[i].mpNode->mpNext;
                remaining--;
            } while ((share[i] -= 1.0f) >= 1.0f);
        }
    }
    while (remaining != 0) {
        f32 best = 0.0f;
        int bestIndex = 0;
        for (int i = 0; i < 10; i++) {
            f32 weight = share[i] * slots[i].mTime;
            if (weight > best) {
                best = weight;
                bestIndex = i;
            }
        }
        if (!(best > 0.0f)) {
            break;
        }
        slots[bestIndex].mpNode->mDue = 1;
        slots[bestIndex].mpNode = slots[bestIndex].mpNode->mpNext;
        slots[bestIndex].mTime = 0.0f;
    }
}

int debugLogOpenFile(const char*) {
    return -1;
}

int debugLogInit() {
    gDebugLogFileCount = 0;
    for (int i = 0; i < 16; i++) {
        gDebugLogFiles[i] = -1;
    }
    debugLogOpenFile("debug.log");
    gDebugLogFileOpen = 0;
    debugLogEnable();
    return 1;
}

void debugLogShutDown() {
    for (int i = 0; i < 16; i++) {
        gDebugLogFiles[i] = -1;
    }
    gDebugLogFileCount = 0;
}

int debugLogEnable() {
    gDebugLogEnabled[0] = 1;
    return 1;
}

void assertSetHandler(int (*handler)()) {
    gAssertHandler = handler;
}

// a freelist of count elements, each elementSize rounded up to 4 bytes, named for its full report
// the size is stored as the member and read back for the block, after the two zeros
cFreelist* freelistCreate(void* slot, u32 elementSize, u32 count, int heap, const char* name, int kind) {
    cFreelist* list = (cFreelist*)slot;
    list->mpFullCallback = 0;
    list->mFullCount = 0;
    list->mElementSize = (elementSize + 3) & ~3;
    list->mpName = name;
    list->mMostUsed = 0;
    list->mCount = count;
    list->mBlockSize = count * list->mElementSize + 15;
    list->mHeap = heap;
    list->mKind = kind;
    if (count) {
        list->mpMemory = (u8*)heapAlloc(list->mBlockSize, heap, kind);
    } else {
        list->mpMemory = 0;
    }
    freelistChainElements(list);
    return list;
}

void freelistChainElements(cFreelist* list) {
    u32 i;
    u8* memory = list->mpMemory;
    if (memory) {
        u8* element = (u8*)(((u32)memory + 15) & ~15);
        list->mpElements = element;
        list->mpLast = element + (list->mCount - 1) * list->mElementSize;
        list->mpFree = element;
        for (i = 0; i < list->mCount - 1; i++) {
            u8* next = element + list->mElementSize;
            *(u8**)element = next;
            element = next;
        }
        *(u8**)element = 0;
        list->mFreeCount = list->mCount;
    } else {
        list->mBlockSize = 0;
        list->mCount = 0;
        list->mpFree = 0;
        list->mFreeCount = 0;
        list->mpMemory = (u8*)-1;
    }
}

// frees the block; a positive flag also clears the pointer
cFreelist* freelistDestroy(void* object, int flag) {
    if (object) {
        cFreelist* list = (cFreelist*)object;
        if (list->mpMemory && list->mCount) {
            heapReleaseNoop(list->mpMemory, list->mBlockSize, list->mHeap, list->mKind);
        }
        if (flag > 0) {
            list->mpMemory = 0;
        }
    }
    return (cFreelist*)object;
}

void* freelistTake(void* object, int reserve) {
    cFreelist* list = (cFreelist*)object;
    u8* head = list->mpFree;
    u8* element = head;
    if (reserve) {
        for (int i = reserve; i != 0; i--) {
            if (element) {
                element = *(u8**)element;
            }
        }
        if (element) {
            element = head;
        }
    }
    if (element) {
        list->mpFree = *(u8**)element;
        list->mFreeCount--;
        int used = list->mCount - list->mFreeCount;
        list->mMostUsed = list->mMostUsed > used ? list->mMostUsed : used;
    } else {
        list->mFullCount++;
        if (list->mpFullCallback) {
            list->mpFullCallback(list);
        }
    }
    return element;
}

void freelistRelease(cFreelist* list, void* element) {
    *(u8**)element = list->mpFree;
    list->mpFree = (u8*)element;
    list->mFreeCount++;
}

void freelistReleaseSwapped(void* element, cFreelist* list) {
    freelistRelease(list, element);
}

int compareWords(const int* a, const int* b) {
    return *a - *b;
}

// the imported MSL stdlib.h has no qsort
extern "C" void qsort(void* base, unsigned long count, unsigned long size, int (*compare)(const void*, const void*));

// calls callback(element, arg) for every element in use; the elements freed by a callback are skipped
void freelistForEach(void* object, cFreelistVisitor callback, int arg) {
    cFreelist* list = (cFreelist*)object;
    if (list->mFreeCount == list->mCount) {
        return;
    }
    u32 freeCount;
    u32 freedCount;
    u8* element;
    u32 index;
    u8* oldHead;
    u8** freed;
    u8* stackFree[0x1000];
    u32 key;
    element = list->mpElements;
    if (list->mCount > 0x1000) {
        key = (u32)&key & 0x7FFFFFFF;
        freed = (u8**)arenaPushBlock(key, list->mCount * 4, 10);
        if (!freed) {
            return;
        }
    } else {
        freed = stackFree;
    }
    freedCount = 0;
    for (u8* p = list->mpFree; p; p = *(u8**)p) {
        freed[freedCount++] = p;
    }
    if (freedCount > 1) {
        qsort(freed, freedCount, 4, (int (*)(const void*, const void*))compareWords);
    }
    freeCount = list->mFreeCount;
    index = 0;
    oldHead = list->mpFree;
    while (element <= list->mpLast) {
        if (list->mFreeCount > freeCount + 100) {
            // callbacks gave elements back: collect the ones in front of the old head and sort again
            for (u8* p = list->mpFree; p != oldHead; p = *(u8**)p) {
                freed[freedCount++] = p;
            }
            if (freedCount > 1) {
                qsort(freed, freedCount, 4, (int (*)(const void*, const void*))compareWords);
            }
            freeCount = list->mFreeCount;
            index = 0;
            oldHead = list->mpFree;
        }
        while (index < freedCount && element > freed[index]) {
            index++;
        }
        if (index == freedCount || element != freed[index]) {
            u8* p = list->mpFree;
            while (p && p != oldHead && p != element) {
                p = *(u8**)p;
            }
            if (p != element) {
                callback(element, arg);
            }
        }
        element += list->mElementSize;
    }
    if (list->mCount > 0x1000) {
        arenaPopBlock(key, 10);
    }
}

void freelistSetFullCallback(cFreelist* list, cFreelistFullCallback callback) {
    list->mpFullCallback = callback;
}

int stringLength(const char* s) {
    int length = 0;
    while (*s++) {
        length++;
    }
    return length;
}

char gParsedNumberDigits[0x1000];              // the digits of the number parses
inline void copyNumber(char* digits, const char*& cursor, const char*& point, int& length) {
    while ((*cursor >= '0' && *cursor <= '9') || *cursor == '.') {
        if (*cursor == '.') {
            point = cursor;
        }
        *digits = *cursor;
        cursor++;
        length++;
        digits++;
    }
}

f32 parseFloatText(const char* text) {
    u32 i;
    u32 whole;
    const char* digit;
    f32 value = 0.0f;
    const char* point = 0;
    int length = 0;
    while (*text < '0' && *text > '9' && *text != '.') {   // never true: the skip loop skips nothing
        text++;
    }
    const char* cursor = text;
    copyNumber(gParsedNumberDigits, cursor, point, length);
    gParsedNumberDigits[length] = 0;
    if (!point) {
        u32 count = stringLength(gParsedNumberDigits);
        f32 scale = 1.0f;
        const char* digit = cursor - 1;
        for (i = 0; i < count; i++) {
            value += scale * (*digit-- - '0');
            scale *= 10.0f;
        }
    } else {
        whole = point - text;
        u32 fraction = cursor - point - 1;
        f32 scale = 1.0f;
        digit = point - 1;
        for (i = 0; i < whole; i++) {
            value += scale * (*digit-- - '0');
            scale *= 10.0f;
        }
        scale = 0.1f;
        digit = point + 1;
        for (i = 0; i < fraction; i++) {
            value += scale * (*digit++ - '0');
            scale /= 10.0f;
        }
    }
    return value;
}

int wideStrcmp(const wchar_t* a, const wchar_t* b) {
    while (*a != 0 && *b != 0 && *a == *b) {
        a++;
        b++;
    }
    return *a - *b;
}

int wideStrlen(const wchar_t* s) {
    int length = 0;
    while (*s++ != 0) {
        length++;
    }
    return length;
}

void wideStrCat(wchar_t* dst, const wchar_t* src) {
    dst += wideStrlen(dst);
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
}

void wideStrCopy(wchar_t* dst, const wchar_t* src) {
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
}

void stringCopyWideToNarrow(char* dst, const wchar_t* src) {
    while (*src != 0) {
        *dst++ = *src++;
    }
    *dst = 0;
}

// pads with zeros
void wideStrncpy(wchar_t* dst, const wchar_t* src, u32 count) {
    while (*src != 0 && count != 0) {
        count--;
        *dst++ = *src++;
    }
    while (count != 0) {
        count--;
        *dst++ = 0;
    }
}

}
