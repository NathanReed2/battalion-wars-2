// The shore effects' state: flags, the GX id counters and the texture matrix ids
// of its three scrolling textures.
#ifndef GAME_CSHOREEFFECTSSTATE_H
#define GAME_CSHOREEFFECTSSTATE_H

#include "game/gtypes.h"

// Counters that hand out GX ids; the first three go to GXSetNumTexGens / GXSetNumTevStages /
// GXSetNumIndStages
struct sGXIdCounters {
  s32 mTexGens;
  s32 mTevStages;
  s32 mIndStages;
  s32 mTexMtx;
  s32 mIndMtx;
  s32 mTexMaps;
  s32 mPtTexMtx;
  s32 mTevRegs;
};

class cShoreEffectsState {
public:
    cShoreEffectsState();
    ~cShoreEffectsState();

  u8 mbActive;
  u8 pad_01[3];
  sGXIdCounters mIds;
  u8 mbScreenCopyPass;                   // the screen-copy pass is on
  u8 pad_25[3];
  u32 mMtx0;                   // its texture matrix id
  u32 mTexMap0;                // its texture map (the screen copy of cScreenCopyTarget)
  u8 mScrolling1;              // loads the 2x4 scroll matrix of id mMtx1 while it is set
  u8 pad_31[3];
  u32 mMtx1;
  f32 mScale1;
  u8 mPositional;              // loads a translation matrix of id mMtx2 while it is set
  u8 pad_3D[3];
  u32 mMtx2;
  u8 mbDistanceFadePass;                   // the distance-fade pass is on
  u8 pad_45[3];
  u32 mMtx4;                   // its texture matrix id
  u8 mScrolling2;
  u8 pad_4D[3];
  u32 mTexGen3;                // its texture coordinate
  u32 mMtx3;
  u32 mTexMap3;                // its texture map
  f32 mScale3;
  u8 mbTexturePass;
  u8 pad_61[3];
  void* mpFresnelTexture;               // an sTexture
  u32 mpFresnelSprite;
  u32 mpFresnelPixels;
};

#endif
