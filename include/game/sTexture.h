// A texture object from the "Textures" freelist.
// Textures are chained from sTextureList; the ".btf" groups (cTextureGroup) own them.
#ifndef GAME_STEXTURE_H
#define GAME_STEXTURE_H

#include "game/gtypes.h"
#include "revolution/GX.h"

class cTextureCache;
class cTextureGroup;

struct sTexture {
    sTexture();
    ~sTexture();
    static void* operator new(u32);
    static void operator delete(void*);

    u16 getWidth() const { return mWidth; }
    u16 getHeight() const { return mHeight; }

  sTexture* mpNext;                // sTextureList's chain
  char mName[0x20];                // copied with strncpy; textures are found by it
  u16 mWidth;
  u16 mHeight;
  u8 mLevels;                      // mip levels
  u8 mHeaderAttr4;                      // a byte of the chunk header
  u16 mFlags;                      // has a TLUT; 0x4000 is cleared after use
  u8 mMaxAniso;
  u8 mWrap;                        // low nibble s, high nibble t
  u8 mFilter;                      // low nibble min, high nibble mag
  u8 pad_2F;
  f32 mLodBias;
  u8 mHeaderAttr0;                       // 0xFF, 0xFF, 1 after construction
  u8 mHeaderAttr1;
  u8 mHeaderAttr2;
  u8 mFormat;                      // compared with the requested format
  u16 mSavedWidth;                 // a copy of the size
  u16 mSavedHeight;
  u8 mSavedLevels;
  u8 pad_3D[3];
  GXTexObj mTexObj;
  GXTlutObj mTlutObj;
  void* mpData;                    // the texels
  int mHeap;                       // heap id; the destructor passes it on
  void* mpOwner;
  cTextureCache* mpCache;           // the texture cache; it decides whether loads go through it
};

#endif
