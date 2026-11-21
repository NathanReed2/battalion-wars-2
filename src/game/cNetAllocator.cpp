// Core library: the allocator interface cNetAllocator and its heap record sHeapInfo.
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/cFxString8Buf.h"
#include "game/cFxStringBuf.h"
#include "game/cStringTemp.h"
#include "game/cFxStringPool.h"
#include "game/fxstring_calls.h"
#include <stdio.h>
#include <string.h>

struct sMallocState;
class cFxString16Buf;

extern "C" {
void* memmove(void*, const void*, u32);
void* memcpy(void*, const void*, u32);
char* strcpy(char*, const char*);
char* strncpy(char*, const char*, u32);
}

static u32 gHeapWalkBlockCount;                    // countBlocks's walk: blocks counted
static u32 gHeapWalkByteCount;                    // and their bytes

extern "C" {

sHeapInfo* heapInfoInit(sHeapInfo* info) {
    info->usedSize = 0;
    info->freeSize = 0;
    info->peakUsedSize = 0;
    strcpy(info->name, "");
    info->mBlockCount = 0;
    info->mpParent = 0;
    return info;
}

sHeapInfo* heapInfoDelete(sHeapInfo* info, int flag) {
    if (info && flag > 0) {
        operator delete(info);
    }
    return info;
}

void heapInfoSetUp(sHeapInfo* info, const char* name, u32 size, cNetAllocator* parent) {
    info->freeSize = size;
    info->usedSize = 0;
    info->peakUsedSize = 0;
    strncpy(info->name, name, sizeof(info->name));
    info->name[sizeof(info->name) - 1] = 0;
    info->mpParent = parent;
}

}

cNetAllocator::cNetAllocator() {
    heapInfoInit(&mInfo);
    mbCountBlocks = 0;
    mCountTag = 0;
}

cNetAllocator::~cNetAllocator() {
}

// the record, the used size twice (the peak size is not copied)
void cNetAllocator::getInfo(sHeapInfo* info) {
    strcpy(info->name, mInfo.name);
    cNetAllocator* parent;
    u32 attributes;
    u32 free;
    u32 used = mInfo.usedSize;
    free = mInfo.freeSize;
    info->usedSize = used;
    attributes = mInfo.mBlockCount;
    parent = mInfo.mpParent;
    info->freeSize = free;
    info->usedSize = used;
    info->mBlockCount = attributes;
    info->mpParent = parent;
}

void cNetAllocator::dumpInfo() {
}

// when enabled and walkable, counts the blocks and their bytes
void cNetAllocator::countBlocks(int value) {
    if (mbCountBlocks && canWalkBlocks()) {
        gHeapWalkByteCount = 0;
        gHeapWalkBlockCount = 0;
        mCountTag = value;
        walkBlocks(heapWalkCountBlock, this);
    }
}

void cNetAllocator::noteAlloc(u32 size) {
    mInfo.usedSize += size;
    mInfo.freeSize -= size;
    mInfo.peakUsedSize = (int)mInfo.usedSize > (int)mInfo.peakUsedSize ? mInfo.usedSize : mInfo.peakUsedSize;
}

void cNetAllocator::noteFree(u32 size) {
    mInfo.freeSize += size;
    mInfo.usedSize -= size;
    mInfo.peakUsedSize = (int)mInfo.usedSize > (int)mInfo.peakUsedSize ? mInfo.usedSize : mInfo.peakUsedSize;
}

extern "C" void heapWalkCountBlock(void* context, u32 size) {
    gHeapWalkBlockCount++;
    gHeapWalkByteCount += size;
}
