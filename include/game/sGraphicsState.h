// The GX state cache: the arguments last given to GX, so that a repeated call is skipped.
// Layout from the reset functions and the setters of sSprite.
#ifndef GAME_SGRAPHICSSTATE_H
#define GAME_SGRAPHICSSTATE_H

#include "game/gtypes.h"

// A TEV stage: the arguments of GXSetTevOrder, GXSetTevColorIn, GXSetTevAlphaIn, GXSetTevColorOp and GXSetTevAlphaOp.
struct sTevStageCache {
  u32 mTevOrder;                       // chan << 17 | coord << 8 | map (0x8FFFF: coord and map 0xFF, channel 4)
  u32 mTevColorIn;
  u32 mTevAlphaIn;
  u16 mTevColorOp;                     // op | bias << 4 | scale << 6 | clamp << 9 | outReg << 10 (0x200 after the reset)
  u16 mTevAlphaOp;
};

// An indirect texture order (GXSetIndTexOrder)
struct sIndTexOrderCache {
  s32 mTexCoord;
  s32 mTexMap;
};

// An indirect texture matrix (GXSetIndTexMtx)
struct sIndTexMtxCache {
  const f32 (*mOffset)[3];
  s8 mScaleExp;                         // 0x80 after the reset
  u8 pad_5[3];
};

// A swap table (GXSetTevSwapModeTable): the four channel selections
struct sSwapTableCache {
  s32 mChannel[4];                     // red, green, blue, alpha source
  u8 mForce;                           // 1 forces the next set
  u8 pad_11[3];
};

// A swap mode (GXSetTevSwapMode)
struct sSwapModeCache {
  s32 mRas;
  s32 mTex;
};

// A TEV colour register: GXSetTevColor's colour, or GXSetTevColorS10's four halves; the other form is marked 0x12345678.
struct sTevColorCache {
  u32 mColor;
  u8 pad_04[4];
    union {
  u64 mColorS10;                   // alpha in the low half
        struct {
  u32 mMarker08;               // 0x12345678 after the reset and after GXSetTevColor
  u32 mMarker0C;
        };
    };
};

// A colour channel: the arguments of GXSetChanCtrl (0xFFFF after the reset), GXSetChanAmbColor and GXSetChanMatColor.
struct sChanCache {
  u16 mCtrl;
  u8 pad_2[2];
  u32 mAmbient;
  u32 mMaterial;
};

struct sGraphicsState {
  sTevStageCache mStage[16];
  u32 mTexCoordGen[8];                // type | source << 4 | matrix << 9 | normalize << 17 | postMatrix << 18
  u32 mDirectMask;                    // bit per TEV stage: GXSetTevDirect was called
  u8 mNumChans;
  u8 mNumTevStages;
  u8 mNumTexGens;
  u8 mNumIndStages;
  u16 mBlendMode;                     // type (low 2 bits), source (3), destination (3), logic op (4) from bit 8
  u8 mCull;                           // cull mode last set
  u8 mZCompLoc;
  u8 mDstAlphaEnable;
  u8 mDstAlpha;
  u8 mPixelFmt;
  u8 mZFmt;
  u8 mClipMode;
  u8 pad_131[3];
  u8 mDither;
  u8 pad_135[3];
  sChanCache mChan[9];                // by GX channel (12 bytes each); the pair channels (COLOR0A0 = 0 and 2, COLOR1A1 = 1 and 3) are set together
  u8 pad_1A4[0x1B0 - 0x1A4];
  sTevColorCache mTevColor[4];
  u32 mTevKColor[4];
  sIndTexOrderCache mIndTexOrder[4];  // 8 after the reset
  sIndTexMtxCache mIndTexMtx[3];
  sSwapTableCache mSwapTable[4];
  sSwapModeCache mSwapMode[16];
};

extern sGraphicsState gGraphicsState;

#endif
