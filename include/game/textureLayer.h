// The functions of textureLayer.cpp that other files call.
#ifndef GAME_TEXTURELAYER_H
#define GAME_TEXTURELAYER_H

#include "game/gtypes.h"

class cFreelist;
class cTextureCache;
class cTextureGroup;

struct sTexture;

extern "C" {
void textureSetWrapModesIfChanged(sTexture* texture, int s, int t);
void textureBindToSlot(sTexture* texture, int slot);
void textureSetFilters(void* object, int minFilter, int magFilter);
void* textureGroupLoadFromFile(int file, const char* name, int flags, int heap);
int textureLayerStart(u32 groupCount, u32 textureCount);
void textureClearBoundSlots();
void textureLayerStop();
void textureLoadDummyInSlot(int slot);
int mathLog2Floor(int value);
int mathLog2FloorPlusOne(int width, int);
int textureCompareNames(const void* a, const void* b);
int textureFreelistCreate(u32 count);
int textureGetMipChainBytes(int width, int height, int bitsPerTexel, int levels);
int textureGetMipLevelBytes(int width, int height, int bitsPerTexel, int level);
int textureGetUsedCount();
int textureGroupFreelistCreate(u32 count);
int textureSetUp(sTexture* texture, const char* name, u32 width, u32 height, int format, int levels, void* data, int tlutFormat, void* tlutData, u16 tlutEntries);
int textureSetUpDuplicate(sTexture* texture);
int textureSetUpEmpty(sTexture* texture);
u32 textureKeepsFullSize(sTexture* texture);
u32 textureGetBitsPerTexel(sTexture* texture);
u32 textureGetBufferSize(u32 width, u32 height, int format, int mipmap, int maxLod);
u32 textureGetBytes(const sTexture* texture);
u8* textureGetTexelAddress(sTexture* texture, int x, int y);
void textureClearTexelsSet(sTexture* texture);
void textureCreateDummies();
void textureDelete(sTexture* texture);
void textureFreelistDestroy();
void textureFreelistOnFull(cFreelist* freelist);
void textureGroupDelete(cTextureGroup* group);
void textureGroupDeleteAll();
void textureGroupFreelistDestroy();
void textureGroupReleaseTextures(cTextureGroup* group);
void textureReadFromChunk(sTexture* texture, int file, int flags, int heap);
void textureReleaseResources(sTexture* texture, int);
void textureReport(sTexture* texture);
void textureReportAll();
void textureSetBiasClamp(sTexture* texture, int enable);
void textureSetCache(sTexture* texture, cTextureCache* cache);
void textureSetDefaultSampler(sTexture* texture);
void textureSetEdgeLod(sTexture* texture, int enable);
void textureSetHeight(sTexture* texture, u16 height);
void textureSetLodBias(sTexture* texture, f32 bias);
void textureSetMagFilter(sTexture* texture, int magFilter);
void textureSetMaxAnisotropy(sTexture* texture, int maxAniso);
void textureSetMaxLod(sTexture* texture, f32 maxLod);
void textureSetMinFilter(sTexture* texture, int minFilter);
void textureSetMinLod(sTexture* texture, f32 minLod);
void textureSetName(sTexture* texture, const char* name);
void textureSetOwner(sTexture* texture, void* value);
void textureSetTexels(sTexture* texture, void* data, int format);
void textureSetUpCheckerboard(sTexture* texture, int heap, u32 colorA, u32 colorB);
void textureSetWidth(sTexture* texture, u16 width);
void textureSetWrapModes(sTexture* texture, u8 wrap);
void textureTakeTexelsFromChunk(sTexture* texture, void* chunk);
void textureTileRgba8(u32* src, u32* dst, int width, int height);
void* textureBumpAlloc(u32 size, u32 alignment);
void* textureGetTexels(sTexture* texture);
}

extern cFreelist* sTextureFreelist;  // the "Textures" freelist
extern cFreelist* sTextureGroupFreelist;  // the "TextureGroups" freelist
extern cTextureGroup* sTextureGroupList;  // the texture groups, chained by their first word
extern sTexture* gEmptyTexture;  // the white dummy texture
extern sTexture* sTextureList;  // the textures, chained by their first word
extern u32 sTextureArenaCursor;  // the bump allocator's cursor
extern u32 sTextureArenaEnd;  // and its end
extern u32 sTextureArenaKey;  // the texture group being loaded

extern "C" {
sTexture* textureFindByName(const char* name);
void textureSetArenaKey(u32 key);
void* textureGroupLoad(const char* folder, const char* name, int a, int b);
}

#endif
