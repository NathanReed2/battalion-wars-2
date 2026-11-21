// The ARAM texture cache, made for the tag 'TCAM'; the memory comes from heap 1.
#ifndef GAME_CTEXTURECACHEARAM_H
#define GAME_CTEXTURECACHEARAM_H

#include "game/cTextureCache.h"

class cTextureCacheARAM : public cTextureCache {
public:
    cTextureCacheARAM();
    virtual ~cTextureCacheARAM();
    virtual int isLoadable();
    virtual u32 getTag();                        // 'TCAM'
    virtual const char* getClassName();
    virtual void init(sTexture*);
    virtual void release();
    virtual void flushCache();
    virtual void update();
    virtual int loadTexels(int, u32);
    static void* operator new(u32);
    static void operator delete(void*);

  u32 mAramAddress;
  u32 mAramSize;
  u32 mMainAddress;
  u32 mLoadedBytes;
};

extern "C" {
void textureCacheAramReleaseArena();
void textureCacheAramShutDown();
int textureCacheAramInit(u32, u32);
}

#endif
