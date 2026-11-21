// The texture caches (cTextureCache) and the table of cache names.
#include "game/texture_layer_calls.h"
#include "game/skinning_calls.h"
#include "game/sHeapArena.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/gamefile_calls.h"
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
#include "game/drawState.h"
#include "game/textureLayer.h"

// a registered texture name and the tag of the cache class it gets
struct sTextureCacheEntry {
    const char* mpName;
    s32 mTag;
};

sTextureCacheEntry* sTextureCacheNameTable;
u32 sTextureCacheNameCapacity;
u32 sTextureCacheNameCount;
cTextureCache* sTextureCacheList;

cTextureCache::cTextureCache() {
    mFlags = 0;
    mpTexture = 0;
    mFrame = 0;
    mpNext = sTextureCacheList;
    sTextureCacheList = this;
}

cTextureCache::~cTextureCache() {
    cTextureCache** link = &sTextureCacheList;
    while (*link) {
        if (*link == this) {
            *link = mpNext;
            break;
        }
        link = &(*link)->mpNext;
    }
}

void textureCachesUpdateStale(int delay) {
    cTextureCache* cache;
    u32 frame = gFrameCounter;
    for (cache = sTextureCacheList; cache; cache = cache->mpNext) {
        if ((cache->mFlags & 1) && (cache->mFlags & 2) <= 0 && cache->mFrame + delay <= frame) {
            cache->update();
        }
    }
}

// the walk indexes the table
cTextureCache* textureCreateCache(sTexture* texture) {
    sTextureCacheEntry* table = sTextureCacheNameTable;
    sTextureCacheEntry* found = 0;
    for (u32 i = 0; i < sTextureCacheNameCount; i++) {
        if (stricmp(table[i].mpName, texture->mName) == 0) {
            found = &table[i];
            break;
        }
    }
    if (!found) {
        return 0;
    }
    cTextureCache* cache;
    switch (found->mTag) {
    case 'TCAM':
        cache = new cTextureCacheARAM;
        cache->init(texture);
        break;
    default:
        return 0;
    }
    if (cache) {
        textureSetCache(texture, cache);
        cache->mpTexture = texture;
    }
    return cache;
}

// the tag TCAM (the ARAM cache) is refused
int textureCacheTableRegisterName(const char* name, u32 tag) {
    if (tag == 'TCAM') {
        return 0;
    }
    sTextureCacheEntry* entry = sTextureCacheNameTable;
    if (!entry) {
        return 0;
    }
    if (sTextureCacheNameCount >= sTextureCacheNameCapacity) {
        return 0;
    }
    for (u32 i = 0; i < sTextureCacheNameCount; i++) {
        if (stricmp(entry->mpName, name) == 0) {
            return 1;
        }
        entry++;
    }
    sTextureCacheNameTable[sTextureCacheNameCount].mpName = name;
    sTextureCacheNameTable[sTextureCacheNameCount].mTag = tag;
    sTextureCacheNameCount++;
    return 1;
}

void textureCacheTableCreate(u32 capacity) {
    sTextureCacheNameCapacity = capacity;
    sTextureCacheNameCount = 0;
    sTextureCacheNameTable = (sTextureCacheEntry*)heapAlloc(capacity * sizeof(sTextureCacheEntry), 1, 10);
    for (u32 i = 0; i < sTextureCacheNameCapacity; i++) {
        sTextureCacheNameTable[i].mTag = 0;
        sTextureCacheNameTable[i].mpName = 0;
    }
}

void textureCacheTableDestroy() {
    if (sTextureCacheNameTable) {
        heapReleaseNoop(sTextureCacheNameTable, sTextureCacheNameCapacity * sizeof(sTextureCacheEntry), 1, 10);
        sTextureCacheNameTable = 0;
    }
    sTextureCacheNameCount = 0;
}
