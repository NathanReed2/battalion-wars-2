// The texture layer: GX texture objects and texture groups (".btf" files); the texture cache classes are cTextureCache and
// cTextureCacheARAM.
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
#include "game/textureLayer.h"
#include "game/video.h"
#include "game/cGameFile.h"
#include "game/drawState.h"
#include "game/gcnARAMResourceManager.h"
#include "game/sBounds.h"

// A texture chunk of a ".btf" file: 8 bytes (tag, size of the chunk with them) and a header in one of three versions
// ('TEXT' 0x54 bytes, 'GTEX' 0x64, 'GTXD' 0x70), then the texels; the old header is converted to the new.
struct sChunkHead {
    u32 mTag;
    u32 mSize;
};

struct sTexDims {
    u32 mWidth;
    u32 mHeight;
    u32 mDepth;
    u32 mFlags;                                 // 0x8, 0x10, 0x1000 become texture flags 0x400, 0x800, 0x200
};

struct sTexAttrs {
    u32 mFirstAttrib;                                 // the first three become sTexture::mHeaderAttr0 .. mHeaderAttr2, the fifth mHeaderAttr4
    u32 mSecondAttrib;
    u32 mThirdAttrib;
    u32 mFourthAttrib;
    u32 mFifthAttrib;
};

struct sTextureChunkOld {                       // 'TEXT'
    char mName[0x10];
    sTexDims mDims;
    u8 mFormat[8];
    u8 mPaletteFormat[8];
    sTexAttrs mAttrs;
    u8 pad_44[12];
    u32 mLevels;
};

struct sTextureChunk {                          // 'GTXD'; 'GTEX' is the first 0x64 bytes
    char mName[0x20];
    sTexDims mDims;
    u64 mFormat;                                // the format's name as characters ("I4", "IA8", "DXT1" ...)
    u64 mPaletteFormat;
    sTexAttrs mAttrs;
    u8 pad_54[12];
    u32 mLevels;
    u32 mSavedWidth;
    u32 mSavedHeight;
    u32 mSavedLevels;
};

sTexture* gEmptyTexture;
cTextureGroup* sTextureGroupList;
cArmyTextureFilter* gTextureSkipFilter;                     // the skip command: rejects a texture name
sTexture* sTextureList;
cFreelist* sTextureFreelist;
cFreelist* sTextureGroupFreelist;
u32 sTextureArenaCursor;
u32 sTextureArenaEnd;
u32 sTextureArenaKey;

sTexture* gBoundTextures[8];                      // the texture loaded in each slot
u8 gWhiteTexelBlock[0x20] __attribute__((aligned(32)));   // 4x4 RGB565, all 0xFF; GX texels: 32-byte aligned
u8 gClearTexelBlock[0x40] __attribute__((aligned(32)));   // 4x4 RGBA8, all 0; GX texels: 32-byte aligned
GXTexObj gWhiteTexObj;                          // the white texture's GX object

int textureLayerStart(u32 groupCount, u32 textureCount) {
    if (!textureFreelistCreate(textureCount) || !textureGroupFreelistCreate(groupCount)) {
        return 0;
    }
    textureCreateDummies();
    return 1;
}

void textureLayerStop() {
    textureGroupFreelistDestroy();
    textureFreelistDestroy();
}

void textureFreelistOnFull(cFreelist* freelist) {
    cLog* log = gActiveLog;
    if (log) {
        log->printLevel(1, "**ERROR**: Freelist '%s' full!\n", freelist->mpName);
        log->print("Freelist '%s' full!\n", freelist->mpName);
    }
}

int textureFreelistCreate(u32 count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(sTexture), count, 0, "Textures", 10);
    }
    sTextureFreelist = freelist;
    freelistSetFullCallback(freelist, textureFreelistOnFull);
    return sTextureFreelist != 0;
}

void textureDelete(sTexture* texture) {
    delete texture;
}

void textureFreelistDestroy() {
    if (sTextureFreelist) {
        freelistForEach(sTextureFreelist, (cFreelistVisitor)textureDelete, 0);
        freelistDestroy(sTextureFreelist, 1);
        sTextureFreelist = 0;
    }
}

void* sTexture::operator new(u32) {
    return freelistTake(sTextureFreelist, 0);
}

void sTexture::operator delete(void* texture) {
    freelistRelease(sTextureFreelist, texture);
}

sTexture::sTexture() {
    memset(this, 0, sizeof(sTexture));
    mHeaderAttr0 = 0xFF;
    mHeaderAttr1 = 0xFF;
    mHeaderAttr2 = 1;
    mFormat = 0xFF;
    mWrap = 0;
    textureSetDefaultSampler(this);
    mpNext = sTextureList;
    sTextureList = this;
}

sTexture::~sTexture() {
    textureReleaseResources(this, mHeap);
    sTexture** link = &sTextureList;
    while (*link) {
        if (*link == this) {
            *link = mpNext;
            break;
        }
        link = &(*link)->mpNext;
    }
}

void textureSetDefaultSampler(sTexture* texture) {
    texture->mFilter = 0x11;
    texture->mLodBias = 0.0f;
    texture->mMaxAniso = 0;
}

int textureGetMipLevelBytes(int width, int height, int bitsPerTexel, int level) {
    int size = 0;
    int w = width >> level;
    int h = height >> level;
    if (w < 1) {
        w = 1;
    }
    if (h < 1) {
        h = 1;
    }
    switch (bitsPerTexel) {
    case 4:
        size = (((w + 7) & ~7) * ((h + 7) & ~7)) >> 1;
        break;
    case 8:
        size = ((w + 7) & ~7) * ((h + 3) & ~3);
        break;
    case 16:
        size = (((w + 3) & ~3) * ((h + 3) & ~3)) << 1;
        break;
    case 32:
        size = (((w + 3) & ~3) * ((h + 3) & ~3)) << 2;
        break;
    }
    return size;
}

int mathLog2Floor(int value) {
    int log = -1;
    while (value != 0) {
        value >>= 1;
        log++;
    }
    return log;
}

int mathLog2FloorPlusOne(int width, int) {
    return mathLog2Floor(width) + 1;
}

int textureGetMipChainBytes(int width, int height, int bitsPerTexel, int levels) {
    int total = 0;
    while (levels-- != 0) {
        total += textureGetMipLevelBytes(width, height, bitsPerTexel, levels);
    }
    return total;
}

u32 textureGetBitsPerTexel(sTexture* texture) {
    int format = texture->mFormat;
    if (format == 14 || format == 0 || format == 8) {
        return 4;
    }
    if (format == 1 || format == 2 || format == 9) {
        return 8;
    }
    if (format == 6) {
        return 32;
    }
    if (format == 3 || format == 4) {
        return 16;
    }
    return 0;
}

void textureSetWidth(sTexture* texture, u16 width) {
    texture->mWidth = width;
}

void textureSetHeight(sTexture* texture, u16 height) {
    texture->mHeight = height;
}

// the texels of a texture file chunk: the TLUT (when it has one) and the mip levels, each behind an 8-byte header, packed
// down in place and handed to textureSetTexels
void textureTakeTexelsFromChunk(sTexture* texture, void* chunk) {
    int skip = 0;
    u8* data = (u8*)chunk;
    if (texture->mFlags & 0x1000) {
        int entries = 0x100;
        int format = texture->mFormat;
        if (format == 8) {
            entries = 0x10;
        }
        int tlutBytes = entries * 2;
        u8* tlut = data;
        data = tlut + 8;
        memmove(tlut, data, tlutBytes);
        DCStoreRange(tlut, tlutBytes);
        GXInitTlutObj(&texture->mTlutObj, tlut, GX_TL_RGB5A3, entries);
        data += tlutBytes;
        skip = -8;
    }
    u32 size = textureGetBytes(texture);
    u8* texels = data + skip;
    u8* out = texels;
    for (u32 level = 0; level != texture->mLevels; level++) {
        byteSwapU32Array(data, 2);
        u32 levelBytes = ((u32*)data)[1];
        data += 8;
        memmove(out, data, levelBytes);
        data += levelBytes;
        out += levelBytes;
    }
    DCStoreRange(texels, size);
    textureSetTexels(texture, texels, texture->mFormat);
}

// reads one texture of a texture file chunk into a texture: its header, then the texels or the cache's load
void textureReadFromChunk(sTexture* texture, int file, int flags, int heap) {
    sChunkHead head;
    sTextureChunk chunk;
    sTextureChunkOld old;
    memset(&chunk, 0, sizeof(chunk));
    gameFileReadSwap2Words(file, &head, sizeof(head));
    int headerSize = sizeof(old);
    if (head.mTag == 'TEXT') {
        gameFileReadSwap4Words2Doublewords9Words(file, (u8*)&old, sizeof(old));
        strncpy(chunk.mName, old.mName, sizeof(old.mName));
        chunk.mDims = old.mDims;
        memcpy(&chunk.mFormat, old.mFormat, sizeof(old.mFormat));
        memcpy(&chunk.mPaletteFormat, old.mPaletteFormat, sizeof(old.mPaletteFormat));
        chunk.mAttrs = old.mAttrs;
        memcpy(chunk.pad_54, old.pad_44, sizeof(old.pad_44));
        chunk.mLevels = old.mLevels;
        chunk.mSavedWidth = chunk.mDims.mWidth;
        chunk.mSavedHeight = chunk.mDims.mHeight;
        chunk.mSavedLevels = old.mLevels;
    } else if (head.mTag == 'GTEX') {
        readGameFile(file, &chunk, 0x64);
        headerSize = 0x64;
        chunk.mSavedWidth = chunk.mDims.mWidth;
        chunk.mSavedHeight = chunk.mDims.mHeight;
        chunk.mSavedLevels = chunk.mLevels;
    } else if (head.mTag == 'GTXD') {
        readGameFile(file, &chunk, sizeof(chunk));
        headerSize = sizeof(chunk);
    }
    int skip = 0;
    if (gTextureSkipFilter) {
        skip = gTextureSkipFilter->rejects(chunk.mName);
    }
    if (skip == 0 && textureFindByName(chunk.mName)) {
        skip = 1;
    }
    if (skip) {
        textureSetUpDuplicate(texture);
        seekGameFileBy(file, head.mSize - headerSize);
        return;
    }
    texture->mFlags = flags;
    textureSetName(texture, chunk.mName);
    textureSetWidth(texture, chunk.mDims.mWidth);
    textureSetHeight(texture, chunk.mDims.mHeight);
    texture->mLevels = chunk.mLevels;
    texture->mHeap = heap;
    texture->mSavedWidth = chunk.mSavedWidth;
    texture->mSavedHeight = chunk.mSavedHeight;
    texture->mSavedLevels = chunk.mSavedLevels;
    texture->mHeaderAttr4 = chunk.mAttrs.mFifthAttrib;
    texture->mHeaderAttr0 = chunk.mAttrs.mFirstAttrib;
    texture->mHeaderAttr1 = chunk.mAttrs.mSecondAttrib;
    texture->mHeaderAttr2 = chunk.mAttrs.mThirdAttrib;
    if (chunk.mDims.mFlags & 8) {
        texture->mFlags |= 0x400;
    }
    if (chunk.mDims.mFlags & 0x10) {
        texture->mFlags |= 0x800;
    }
    if (chunk.mDims.mFlags & 0x1000) {
        texture->mFlags |= 0x200;
    }
    switch (chunk.mFormat) {                    // the format name as little-endian characters
    case 0x3842384738523841ULL:
        texture->mFormat = 6;
        break;
    case 0x31545844:                            // "DXT1"
        texture->mFormat = 14;
        break;
    case 0x3449:
        texture->mFormat = 0;
        break;
    case 0x3849:
        texture->mFormat = 1;
        break;
    case 0x344149:                              // "IA4"
        texture->mFormat = 2;
        break;
    case 0x384149:                              // "IA8"
        texture->mFormat = 3;
        break;
    case 0x3450:
        texture->mFormat = 8;
        texture->mFlags |= 0x1000;
        break;
    case 0x3850:
        texture->mFormat = 9;
        texture->mFlags |= 0x1000;
        break;
    default:
        textureSetUpCheckerboard(texture, heap, 0xFF0000FF, 0xFFFF);
        seekGameFileBy(file, head.mSize - headerSize);
        return;
    }
    u32 remaining = head.mSize - headerSize;
    cTextureCache* cache = textureCreateCache(texture);
    texture->mpCache = cache;
    if (cache) {
        cache->loadTexels(file, remaining);
    } else {
        void* data;
        if (!(texture->mFlags & 1)) {
            heapAlignTop(0x20, heap, 4);
            data = heapAlloc(remaining, heap, 4);
        } else {
            data = textureBumpAlloc(remaining, 0x20);
        }
        readGameFile(file, data, remaining);
        textureTakeTexelsFromChunk(texture, data);
    }
}

void textureSetName(sTexture* texture, const char* name) {
    memset(texture->mName, 0, sizeof(texture->mName));
    strncpy(texture->mName, name, sizeof(texture->mName));
}

u32 textureKeepsFullSize(sTexture* texture) {
    return (texture->mFlags >> 9) & 1;
}

u32 textureGetBufferSize(u32 width, u32 height, int format, int mipmap, int maxLod) {
    return GXGetTexBufferSize(width, height, format, mipmap, maxLod);
}

// builds the white 4x4 texel block and its GX object, the white dummy texture and the empty one
void textureCreateDummies() {
    memset(gWhiteTexelBlock, 0xFF, sizeof(gWhiteTexelBlock));
    DCFlushRange(gWhiteTexelBlock, sizeof(gWhiteTexelBlock));
    memset(gClearTexelBlock, 0, sizeof(gClearTexelBlock));
    DCFlushRange(gClearTexelBlock, sizeof(gClearTexelBlock));
    GXInitTexObj(&gWhiteTexObj, gWhiteTexelBlock, 4, 4, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, 0);
    gEmptyTexture = new sTexture;
    textureSetUpEmpty(gEmptyTexture);
}

void textureLoadDummyInSlot(int slot) {
    GXLoadTexObj(&gWhiteTexObj, (GXTexMapID)slot);
    gBoundTextures[slot] = 0;
}

// sets a texture up: name, size, format and mip levels, its texels and its TLUT when tlutEntries is not 0
int textureSetUp(sTexture* texture, const char* name, u32 width, u32 height, int format, int levels, void* data,
                int tlutFormat, void* tlutData, u16 tlutEntries) {
    texture->mFlags = 0;
    textureSetName(texture, name);
    texture->mLevels = levels;
    if (tlutEntries) {
        texture->mFlags |= 0x1000;
    }
    texture->mFormat = format;
    textureSetWidth(texture, width);
    textureSetHeight(texture, height);
    textureSetTexels(texture, data, texture->mFormat);
    if (texture->mFlags & 0x1000) {
        GXInitTlutObj(&texture->mTlutObj, tlutData, (GXTlutFmt)tlutFormat, tlutEntries);
    }
    texture->mSavedWidth = texture->mWidth;
    texture->mSavedHeight = texture->mHeight;
    texture->mSavedLevels = texture->mLevels;
    return 1;
}

int textureSetUpDuplicate(sTexture* texture) {
    return textureSetUp(texture, "*Duplicate Tex!*", 4, 4, 4, 1, gWhiteTexelBlock, 3, 0, 0);
}

int textureSetUpEmpty(sTexture* texture) {
    return textureSetUp(texture, "*Empty Tex!*", 4, 4, 6, 1, gClearTexelBlock, 3, 0, 0);
}

// the stand-in for a texture whose format is unknown: a 32 x 32 RGBA8 checkerboard of 8 x 8 texel squares in two colours.
// The buffer has a 33rd row nothing writes.
void textureSetUpCheckerboard(sTexture* texture, int heap, u32 colorA, u32 colorB) {
    u32 pixels[33][32];
    texture->mFlags = 0;
    textureSetName(texture, "Dummy");
    texture->mLevels = 1;
    texture->mHeap = heap;
    texture->mFormat = 6;
    textureSetWidth(texture, 32);
    textureSetHeight(texture, 32);
    heapAlignTop(32, heap, 4);
    u32* tiled = (u32*)heapAlloc(32 * 32 * sizeof(u32), heap, 4);
    texture->mLevels = 1;
    int phase = 0;
    for (u32 y = 0; y < 32; y++) {
        int run = 0;
        u32 color = (phase < 8) ? colorA : colorB;
        for (u32 x = 0; x < 32; x++) {
            pixels[(int)y][(int)x] = color;
            run++;
            if (run >= 8) {
                color = (color == colorA) ? colorB : colorA;
                run = 0;
            }
        }
        phase++;
        if (phase >= 16) {
            phase = 0;
        }
    }
    textureTileRgba8(&pixels[0][0], tiled, 32, 32);
    DCStoreRange(tiled, 32 * 32 * sizeof(u32));
    textureSetTexels(texture, tiled, texture->mFormat);
    texture->mSavedWidth = texture->mWidth;
    texture->mSavedHeight = texture->mHeight;
    texture->mSavedLevels = texture->mLevels;
}

static inline void copyTileRow(u32* dst, const u32* src) {
    for (int i = 0; i < 4; i++) {
        dst[i] = src[i];
    }
}

// linear RGBA8 texels to GX's layout: 4 x 4 texel tiles, each as its 16 alpha/red byte pairs, then its 16 green/blue pairs
void textureTileRgba8(u32* src, u32* dst, int width, int height) {
    u16 w = width;
    u16 h = height;
    for (int tileY = 0; tileY < h / 4; tileY++) {
        for (int tileX = 0; tileX < w / 4; tileX++) {
            for (int k = 0; k < 4; k++) {
                copyTileRow(dst + (u32)(tileY * (w * 4)) + tileX * 16 + k * 4,
                            src + tileX * 4 + (tileY * 4 + k) * width);
            }
        }
    }
    for (int i = 0; i < (width * height) / 16; i++) {
        u8* tile = (u8*)dst + i * 0x40;
        u8 texels[16][4];
        memcpy(texels, tile, sizeof(texels));
        int j = 0;
        int out = 0;
        while (j < 16) {
            const u8* texel = texels[(u32)j++];
            u8* pair = tile + out;
            pair[0] = texel[3];
            pair[1] = texel[2];
            pair[0x20] = texel[1];
            pair[0x21] = texel[0];
            out += 2;
        }
    }
}

void textureReleaseResources(sTexture* texture, int) {
    if (texture->mpOwner) {
        texture->mpOwner = 0;
    }
    if (texture->mpCache) {
        texture->mpCache->release();
        texture->mpCache = 0;
    }
    for (void* sprite = spriteFindByTexture(texture); sprite != 0; sprite = spriteFindByTexture(texture)) {
        spriteDestruct((sSprite*)sprite, 1);
    }
    gxDrawDoneDirect();
}

int textureGroupFreelistCreate(u32 count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cTextureGroup), count, 0, "TextureGroups", 10);
    }
    sTextureGroupFreelist = freelist;
    return freelist != 0;
}

void textureGroupDelete(cTextureGroup* group) {
    delete group;
}

void textureGroupFreelistDestroy() {
    if (sTextureGroupFreelist) {
        textureGroupDeleteAll();
        freelistForEach(sTextureGroupFreelist, (cFreelistVisitor)textureGroupDelete, 0);
        freelistDestroy(sTextureGroupFreelist, 1);
        sTextureGroupFreelist = 0;
    }
}

void* cTextureGroup::operator new(u32) {
    return freelistTake(sTextureGroupFreelist, 0);
}

void cTextureGroup::operator delete(void* group) {
    freelistRelease(sTextureGroupFreelist, group);
}

cTextureGroup::cTextureGroup() {
    memset(this, 0, sizeof(cTextureGroup));
    mpNext = sTextureGroupList;
    sTextureGroupList = this;
}

cTextureGroup::~cTextureGroup() {
    aramWaitForTransfers();
    gxWaitForDrawDone();
    textureGroupReleaseTextures(this);
    cTextureGroup** link = &sTextureGroupList;
    while (*link) {
        if (*link == this) {
            *link = mpNext;
            break;
        }
        link = &(*link)->mpNext;
    }
}

int textureCompareNames(const void* a, const void* b) {
    char nameA[0x24];
    char nameB[0x24];
    const char* first = (*(sTexture* const*)a)->mName;
    const char* second = (*(sTexture* const*)b)->mName;
    strncpy(nameA, first, 0x20);
    strncpy(nameB, second, 0x20);
    nameA[0x21] = 0;
    nameB[0x21] = 0;
    strupr(nameA);
    strupr(nameB);
    for (int i = 0; i < 32; i++) {
        if (nameA[i] > nameB[i]) {
            return 1;
        }
        if (nameA[i] < nameB[i]) {
            return -1;
        }
    }
    return 0;
}

// the file's first two words
struct sGroupHeader {
    u32 mTag;
    u32 mSize;
};

// seven words the loader zeroes beside the header and never reads
struct sGroupReserved {
    u32 mWords[7];
};

// the mip chain's bytes from the saved size
static inline int savedMipChainBytes(sTexture* texture, const u16 width, const u16 height) {
    return textureGetMipChainBytes(width, height, textureGetBitsPerTexel(texture), texture->mSavedLevels);
}

// loads the textures of an open ".btf" file into a new group (sorted by name for the lookup)
void* textureGroupLoadFromFile(int file, const char* name, int flags, int heap) {
    sGroupHeader header;
    volatile sGroupReserved reserved = {0};
    int i;
    u32 count;
    gameFileReadSwap2Words(file, &header, 8);
    readGameFileWords(file, &count, 4);
    cTextureGroup* group = new cTextureGroup;
    group->mCount = count;
    group->mHeap = heap;
    strncpy(group->mName, name, 0x1F);
    group->mName[0x1F] = 0;
    if (flags & 1) {
        if ((group->mKey = sTextureArenaKey) != 0) {
            u32 size = header.mSize;
            u32 memory = (u32)arenaPushBlock(group->mKey, size, 10);
            sTextureArenaCursor = memory;
            sTextureArenaEnd = memory + size;
        }
    } else {
        sTextureArenaCursor = 0;
        sTextureArenaEnd = 0;
    }
    if (sTextureArenaCursor) {
        group->mpTextures = (sTexture**)textureBumpAlloc(group->mCount * 4, 0x20);
    } else {
        group->mpTextures = (sTexture**)heapAlloc(group->mCount * 4, heap, 4);
    }
    if (group->mpTextures) {
        memset(group->mpTextures, 0, group->mCount * 4);
    }
    for (i = 0; i != group->mCount; i++) {
        sTexture* texture = new sTexture;
        group->mpTextures[i] = texture;
        textureReadFromChunk(texture, file, flags, heap);
        if (textureKeepsFullSize(texture)) {
            group->mbHasFlaggedTexture = 1;
            group->mTextureBytes += textureGetBytes(texture);
        } else {
            group->mTextureBytes += savedMipChainBytes(texture, texture->mSavedWidth, texture->mSavedHeight);
        }
        group->mTotalBytes += textureGetBytes(texture);
    }
    qsort(group->mpTextures, group->mCount, 4, textureCompareNames);
    return group;
}

// the texture group of "<name>.btf" in the folder, loaded from the file
void* textureGroupLoad(const char* folder, const char* name, int a, int b) {
    char path[0x30];
    int file;
    void* group = 0;
    strncpy(path, name, sizeof(path));
    if (!strstr(name, ".btf")) {
        char* dot = strchr(path, '.');
        if (dot) {
            *dot = 0;
        }
        strncat(path, ".btf", sizeof(path));
    }
    file = openGameFile(folder, path, 1);
    if (file >= 0) {
        group = textureGroupLoadFromFile(file, path, a, b);
        closeGameFile(file);
    }
    return group;
}

void textureGroupReleaseTextures(cTextureGroup* group) {
    if (group->mpTextures) {
        textureClearBoundSlots();
        spriteResetDrawState();
        for (int i = 0; i != group->mCount; i++) {
            delete group->mpTextures[i];
        }
        if (group->mKey) {
            arenaPopBlock(group->mKey, 10);
        } else {
            heapReleaseNoop(group->mpTextures, group->mCount * 4, group->mHeap, 10);
        }
        group->mpTextures = 0;
        group->mCount = 0;
        group->mKey = 0;
    }
}

void textureGroupDeleteAll() {
    while (sTextureGroupList) {
        delete sTextureGroupList;
    }
}

s32 textureGroupGetCount(cTextureGroup* group) {
    return group->mCount;
}

sTexture* textureFindByName(const char* name) {
    for (cTextureGroup* group = sTextureGroupList; group; group = group->mpNext) {
        for (int i = 0; i != group->mCount; i++) {
            if (group->mpTextures[i] && strnicmp(group->mpTextures[i]->mName, name, 0x20) == 0) {
                return group->mpTextures[i];
            }
        }
    }
    return 0;
}

void* textureBumpAlloc(u32 size, u32 alignment) {
    u32 cursor = sTextureArenaCursor;
    u32 end = sTextureArenaEnd;
    cursor += alignment - 1;
    cursor &= ~(alignment - 1);
    sTextureArenaCursor = cursor;
    if (cursor + size < end) {
        sTextureArenaCursor = cursor + size;
        return (void*)cursor;
    }
    return 0;
}

void textureSetArenaKey(u32 key) {
    sTextureArenaKey = key;
    if (key == 0) {
        sTextureArenaCursor = 0;
        sTextureArenaEnd = 0;
    }
}

u32 textureGetBytes(const sTexture* texture) {
    u32 width = texture->mWidth;
    u32 height = texture->mHeight;
    return textureGetMipChainBytes(width, height, textureGetBitsPerTexel((sTexture*)texture), texture->mLevels);
}

// wrap modes: low nibble s, high nibble t
void textureSetWrapModes(sTexture* texture, u8 wrap) {
    GXInitTexObjWrapMode(&texture->mTexObj, (GXTexWrapMode)(wrap & 0xF), (GXTexWrapMode)(wrap >> 4));
    texture->mWrap = wrap;
}

void textureSetWrapModesIfChanged(sTexture* texture, int s, int t) {
    if (s != (texture->mWrap & 0xF) || t != (texture->mWrap >> 4)) {
        textureSetWrapModes(texture, (u8)s | ((u8)t << 4));
    }
}

// makes the texture current in a slot: loads its TLUT and texture object (a cache that cannot load it yet stops it)
void textureBindToSlot(sTexture* texture, int slot) {
    if (texture->mpCache == 0 || texture->mpCache->isLoadable()) {
        gBoundTextures[slot] = texture;
        if (texture->mFlags & 0x1000) {
            GXLoadTlut(&texture->mTlutObj, slot);
        }
        GXLoadTexObj(&texture->mTexObj, (GXTexMapID)slot);
    }
}

// gives a texture its texels: the GX texture object, sampler state for its size and mip levels
// the LOD bias -1.2
extern const f32 kMipmapLodBias[2];
const f32 kMipmapLodBias[2] = {-1.2f, 0.0f};

void textureSetTexels(sTexture* texture, void* data, int format) {
    texture->mpData = data;
    texture->mFormat = format;
    textureSetDefaultSampler(texture);
    if ((texture->mWidth & (texture->mWidth - 1)) || (texture->mHeight & (texture->mHeight - 1))) {
        texture->mFlags |= 0x2000;                  // not a power of two
        textureSetWrapModesIfChanged(texture, 0, 0);
    }
    if (texture->mFlags & 0x1000) {
        GXInitTexObjCI(&texture->mTexObj, data, texture->mWidth, texture->mHeight, (GXCITexFmt)texture->mFormat, (GXTexWrapMode)(texture->mWrap & 0xF),                        (GXTexWrapMode)(texture->mWrap >> 4), (GXBool)(texture->mLevels > 1 ? GX_TRUE : GX_FALSE), 0);
    } else {
        GXInitTexObj(&texture->mTexObj, data, texture->mWidth, texture->mHeight, (GXTexFmt)texture->mFormat, (GXTexWrapMode)(texture->mWrap & 0xF),                      (GXTexWrapMode)(texture->mWrap >> 4), (GXBool)(texture->mLevels > 1 ? GX_TRUE : GX_FALSE));
    }
    texture->mFlags |= 0x4000;
    int minFilter;
    int magFilter;
    int biasClamp;
    f32 minLod;
    f32 maxLod;
    f32 lodBias;
    int edgeLod;
    int maxAniso;
    if (texture->mLevels > 1) {
        minFilter = (texture->mFlags & 0x1000) ? 3 : 5;
        magFilter = 1;
        minLod = 0.0f;
        maxLod = mathLog2FloorPlusOne(texture->mWidth, texture->mHeight) - 1;
        lodBias = kMipmapLodBias[0];
        biasClamp = 1;
        edgeLod = 1;
        maxAniso = 0;
    } else {
        minFilter = 1;
        magFilter = 1;
        minLod = 0.0f;
        maxLod = 0.0f;
        lodBias = 0.0f;
        biasClamp = 0;
        edgeLod = 1;
        maxAniso = 0;
    }
    textureSetFilters(texture, minFilter, magFilter);
    textureSetMinLod(texture, minLod);
    textureSetMaxLod(texture, maxLod);
    textureSetLodBias(texture, lodBias);
    textureSetBiasClamp(texture, biasClamp != 0);
    textureSetEdgeLod(texture, edgeLod != 0);
    textureSetMaxAnisotropy(texture, maxAniso);
    GXInitTexObjUserData(&texture->mTexObj, texture);
}

void textureClearTexelsSet(sTexture* texture) {
    texture->mFlags &= ~0x4000;
}

void* textureGetTexels(sTexture* texture) {
    return texture->mpData;
}

u8* textureGetTexelAddress(sTexture* texture, int x, int y) {
    u32 blockHeight;
    u32 bitsPerTexel = textureGetBitsPerTexel(texture);
    blockHeight = textureFindBlockHeight(bitsPerTexel);
    u32 blockWidth = textureFindBlockWidth(bitsPerTexel);
    int blockBytes = textureFindBlockBytes(bitsPerTexel);
    if (!blockHeight || !blockWidth || !blockBytes) {
        return 0;
    }
    int widthLog = -1;
    while (blockWidth) {
        blockWidth >>= 1;
        widthLog++;
    }
    int heightLog = -1;
    while (blockHeight) {
        blockHeight >>= 1;
        heightLog++;
    }
    int block = ((u32)x >> widthLog) + ((u32)y >> heightLog) * (texture->mWidth >> widthLog);
    int inBlock = (x & (widthLog * 2 - 1)) + ((y & (heightLog * 2 - 1)) << widthLog);
    int offset = (inBlock * bitsPerTexel >> 3) + block * blockBytes;
    return (u8*)textureGetTexels(texture) + offset;
}

void textureSetLodBias(sTexture* texture, f32 bias) {
    if (texture->mLodBias != bias) {
        texture->mLodBias = bias;
        GXInitTexObjLODBias(&texture->mTexObj, (f64)bias);
    }
}

void textureSetMinFilter(sTexture* texture, int minFilter) {
    textureSetFilters(texture, minFilter, texture->mFilter >> 4);
}

void textureSetMagFilter(sTexture* texture, int magFilter) {
    textureSetFilters(texture, texture->mFilter & 0xF, magFilter);
}

// filters: low nibble min, high nibble mag
void textureSetFilters(void* object, int minFilter, int magFilter) {
    sTexture* texture = (sTexture*)object;
    u8 filter = (u8)minFilter | ((u8)magFilter << 4);
    if (texture->mFilter != filter) {
        texture->mFilter = filter;
        GXInitTexObjFilter(&texture->mTexObj, (GXTexFilter)minFilter, (GXTexFilter)magFilter);
    }
}

void textureSetMaxAnisotropy(sTexture* texture, int maxAniso) {
    if (texture->mMaxAniso != (u8)maxAniso) {
        texture->mMaxAniso = maxAniso;
        GXInitTexObjMaxAniso(&texture->mTexObj, (GXAnisotropy)maxAniso);
    }
}

void textureSetMinLod(sTexture* texture, f32 minLod) {
    GXInitTexObjMinLOD(&texture->mTexObj, minLod);
}

void textureSetMaxLod(sTexture* texture, f32 maxLod) {
    GXInitTexObjMaxLOD(&texture->mTexObj, maxLod);
}

void textureSetBiasClamp(sTexture* texture, int enable) {
    GXInitTexObjBiasClamp(&texture->mTexObj, enable);
}

void textureSetEdgeLod(sTexture* texture, int enable) {
    GXInitTexObjEdgeLOD(&texture->mTexObj, enable);
}

void textureSetOwner(sTexture* texture, void* value) {
    texture->mpOwner = value;
}

void textureSetCache(sTexture* texture, cTextureCache* cache) {
    texture->mpCache = cache;
}

void textureClearBoundSlots() {
    for (int i = 0; i < 8; i++) {
        gBoundTextures[i] = 0;
    }
}

void textureReport(sTexture* texture) {
    OSReport("Texture(%08X): %s\n", texture, texture->mName);
}

void textureReportAll() {
    OSReport("Num textures: %d\n", textureGetUsedCount());
    if (sTextureFreelist) {
        freelistForEach(sTextureFreelist, (cFreelistVisitor)textureReport, 0);
    }
}

int textureGetUsedCount() {
    if (sTextureFreelist) {
        return sTextureFreelist->mCount - sTextureFreelist->mFreeCount;
    }
    return 0;
}
