// The state of one batch of draw calls: a patch of a world chunk's 4 x 4 grid (the chunk
// holds 16 of them and tests them against the view).
#ifndef GAME_CTERRAINPATCH_H
#define GAME_CTERRAINPATCH_H

#include "game/gtypes.h"
#include "game/sVector4.h"

class cTerrainPatch {
public:
    cTerrainPatch();
    ~cTerrainPatch();

  sVector4 mRow[4];               // the default state sets all four to gOrigin
  s16 mHeights[16];            // the control points' heights
  u8 mColours[16][4];             // the control points' colours
  u32 mA0[20];
  u8 mCell[2];                    // the patch's cell in the world's grid, x / z; the low two bits: the cell in its tile
  u8 pad_0F2[2];
  u32* mpArrays;                  // the three vertex arrays; null until they are made
  u32 mF8;
    union {
        u32 mWordFC;
        u8 mByteFC[4];
    };
  u8 mPoolKind;                   // index into the table: which pool the arrays came from
  u8 mClip : 1;                   // the GXSetClipMode argument; set when the patch's box is not in front of the clip plane
    u8 mBlend : 2;
    u8 mType : 3;
    u8 mLow : 2;
  u8 mKind;                       // 0 empty, 1 and 2 are drawn / queried
  u8 mTevStageFlags;                     // second argument of the kind-specific calls
  union {
        u32 mWord104;
        u8 mByte104[4];
    };
  u32 mpSprite;                    // the patch's sprite
  f32 mMinHeight;                 // lowest and highest height of the patch: the chunk's come from them,
  f32 mMaxHeight;                 // and the box of the visibility test
  u8 pad_114[4];
};

#endif
