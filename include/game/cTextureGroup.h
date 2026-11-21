// A texture group: the textures of one ".btf" file (tag 'TCAM'), from the "TextureGroups" freelist;
// the groups are chained from sTextureGroupList.
#ifndef GAME_CTEXTUREGROUP_H
#define GAME_CTEXTUREGROUP_H

#include "game/gtypes.h"

struct sTexture;

class cTextureGroup {
public:
    cTextureGroup();
    ~cTextureGroup();
    static void* operator new(u32);
    static void operator delete(void*);

  cTextureGroup* mpNext;
  s32 mCount;
  sTexture** mpTextures;
  char mName[0x20];               // file name
  int mHeap;                       // the array goes back to this heap
  u32 mKey;                        // or the scoped allocation under this key is released
  u8 mbHasFlaggedTexture;                      // 1 when a texture has the flag 0x200
  u8 pad_35[3];
  u32 mTextureBytes;                      // the size of each texture added
  u32 mTotalBytes;                      // and its object size
};

#endif
