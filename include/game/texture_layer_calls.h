// What the texture layer uses of other files and what it offers them. gxHasDrawSyncPassed and
// DCFlushRange are in skinning_calls.h, textureSetArenaKey in boot_screens_calls.h (same parameters).
#ifndef GAME_TEXTURE_LAYER_CALLS_H
#define GAME_TEXTURE_LAYER_CALLS_H

#include "game/gtypes.h"
#include "game/sTexture.h"
#include "revolution/GX.h"
#include "revolution/OS.h"

class cFreelist;
class cTextureCache;
class cLog;
class cTextureGroup;
struct sSprite;

extern cLog* gActiveLog;              // active log

extern "C" {
u16 GXReadDrawSync(void);
void GXInitTexObjLODBias(GXTexObj*, f32);
void GXInitTexObjMaxAniso(GXTexObj*, GXAnisotropy);
void GXInitTexObjMinLOD(GXTexObj*, f32);
void GXInitTexObjMaxLOD(GXTexObj*, f32);
void GXInitTexObjBiasClamp(GXTexObj*, u8);
void GXInitTexObjEdgeLOD(GXTexObj*, u8);
int stricmp(const char*, const char*);
int strnicmp(const char*, const char*, int);
char* strncat(char*, const char*, unsigned long);
char* strstr(const char*, const char*);
char* strchr(const char*, int);
void* memmove(void*, const void*, unsigned long);
char* strupr(char*);
void qsort(void*, unsigned long, unsigned long, int (*)(const void*, const void*));
void GXInitTexObjUserData(GXTexObj*, void*);

s32 textureGroupGetCount(cTextureGroup* group);
int textureCacheAramSetArena(u32, u32);
}

#endif
