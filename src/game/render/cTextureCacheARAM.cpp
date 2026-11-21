// The ARAM texture cache (cTextureCacheARAM) and the unit's two statics.
#include "game/texture_layer_calls.h"
#include "game/skinning_calls.h"
#include "game/sHeapArena.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/gamefile_calls.h"
#include "game/cBlockAllocator.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTextureCopy.h"
#include "game/cTextureGroup.h"
#include "game/cTextureCacheARAM.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/libc.h"
#include "game/net/cArmyTextureFilter.h"
#include "game/sLockedCache.h"
#include "revolution/OS.h"
#include "revolution/GX.h"
#include "game/sMeshVertices.h"

// the static initialiser builds a cBlockAllocator first; its empty destructor is registered for it
static cBlockAllocator sTextureBlockAllocator;
static cFxMemoryHeapDougLea sTextureHeap;

cTextureCacheARAM::cTextureCacheARAM() {
    mAramAddress = 0;
    mAramSize = 0;
    mMainAddress = 0;
    mLoadedBytes = 0;
}

cTextureCacheARAM::~cTextureCacheARAM() {
    release();
}

int cTextureCacheARAM::isLoadable() {
    return 1;
}

u32 cTextureCacheARAM::getTag() {
    return 'TCAM';
}

const char* cTextureCacheARAM::getClassName() {
    return "cTextureCacheARAM";
}

void cTextureCacheARAM::init(sTexture*) {
}

void cTextureCacheARAM::release() {
}

void cTextureCacheARAM::flushCache() {
}

void cTextureCacheARAM::update() {
}

int cTextureCacheARAM::loadTexels(int, u32) {
    return 0;
}

int textureCacheAramInit(u32, u32) {
    return 0;
}

int textureCacheAramSetArena(u32, u32) {
    return 0;
}

void textureCacheAramShutDown() {
}

void textureCacheAramReleaseArena() {
}

void* cTextureCacheARAM::operator new(u32 size) {
    return heapAlloc(size, 1, 10);
}

void cTextureCacheARAM::operator delete(void* cache) {
    heapReleaseNoop(cache, sizeof(cTextureCacheARAM), 1, 10);
}
