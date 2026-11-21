// Base of the texture caches: every cache is
// chained from sTextureCacheList and belongs to one texture (sTexture::mpCache). cTextureCacheARAM
// overrides them.
#ifndef GAME_CTEXTURECACHE_H
#define GAME_CTEXTURECACHE_H

#include "game/gtypes.h"

struct sTexture;

class cTextureCache {
public:
    cTextureCache();
    virtual ~cTextureCache();
    virtual int isLoadable() = 0;                    // whether the texture can be loaded now
    virtual u32 getTag() = 0;                    // the tag the cache is registered with
    virtual const char* getClassName() = 0;            // the class name
    virtual void init(sTexture*) = 0;          // called once with the texture
    virtual void release() = 0;                   // called by the texture's clean-up and the derived destructor
    virtual void flushCache() = 0;
    virtual void update() = 0;                   // called for the caches that are due
    virtual int loadTexels(int, u32) = 0;           // reads the texels from the file

  cTextureCache* mpNext;
  s32 mFlags;                      // bit 0 set and bit 1 clear
  sTexture* mpTexture;
  u32 mFrame;                      // compared plus its delay with the frame counter
};

extern "C" {
void textureCacheTableCreate(u32 capacity);
void textureCacheTableDestroy();
void textureCachesUpdateStale(int delay);
cTextureCache* textureCreateCache(sTexture* texture);
int textureCacheTableRegisterName(const char* name, u32 tag);
}

#endif
