// The renderer's sprite object:
// up to four textured layers, two colours and the draw state. All sprites are chained from sSpriteList.
#ifndef GAME_SSPRITE_H
#define GAME_SSPRITE_H

#include "game/gtypes.h"
#include "game/sU8Color.h"

class cFreelist;

struct sSpriteTextureRequest;

struct sU8Color;

struct sTexture;

// One texture of a sprite
struct sSpriteLayer {
  void* mpTexture;
  u8 mWrapMode;                     // the layer's wrap mode, taken from the request
  u8 mClampMode;
  u8 mFilterMode;
  u8 mFlags;                    // flag bits
  u8 mTexMtx;                     // 0x1E when reset
  u8 mTevStage;
  u8 mTexCoord;
  u8 mTexMap;
};

struct sSprite {
  sSprite* mpNext;             // list link
  sSpriteLayer mLayers[4];
  sU8Color mColour;            // bit 8 of the flags says it differs from the default colour
  sU8Color mColour2;           // bit 9 of the flags says r, g and b differ
  u8 mTextureCount;                   // number of textures
  u8 mBlend;
  u8 mCullMode;
  u8 pad_3F;
  u16 mFlags;
  u8 pad_42[2];
  u8 mNumTexGens;
  u8 mNumTevStages;
  u8 mNumIndStages;
  u8 mBlendStyle;
  u16 mPacked;
  u8 mEnvMapTexMtx;
  u8 mBlendAmount;
};

typedef int (*sSpriteHook)(sSprite*);  // sSpriteBindHook: when set, it is called instead of binding the sprite

extern "C" {
int spriteBind(sSprite* sprite);  // returns its number of textures
sSprite* spriteDestruct(sSprite* sprite, int flags);  // second argument: free it
void spriteResetDrawState();
void spriteSetCullMode(sSprite* sprite, int mode);
void* spriteFreelistTake(unsigned long);
int tevExchangeColourScale(int value);
int spriteUpdateLayerState(sSprite* sprite);
f32 renderGetBumpSpecularFadeFactor();  // gBumpSpecularFadeFactor
int spriteAppendAlphaCompareStage(sSprite*, u8*, u8* stages);
int spriteAppendAlphaDistFadeRampStage(sSprite*, u8* texGens, u8* stages);
int spriteAppendDrawStateTextureStages(sSprite*, u8* texGens, u8* stages, int flag);
int spriteBindWithLights(sSprite* sprite, u32 lights);
int spriteGetCount();
int spriteIsDrawEqual(sSprite* a, const sSprite* b);
int spriteIsTranslucent(void* object, int exact);
int spriteSetTevStagesBlend27(sSprite* sprite);
sSprite* spriteConstruct(sSprite* sprite);
void renderSetBumpSpecularFadeEnable(u8 value);
void renderSetBumpSpecularFadeFactor(f32 value);
void spriteAppendAlphaDistChopStage(sSprite*, u8* texGens, u8* stages);
void spriteCopy(sSprite* sprite, const sSprite* source);
void spriteInitFromMaterial(sSprite* sprite, void* data);
void spriteInitFromTexture(sSprite* sprite, sTexture* texture);
void spriteSetTevStages(sSprite* sprite);
void spriteSetTevStagesBlend15(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend16(sSprite* sprite);
void spriteSetTevStagesBlend17(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend20(sSprite* sprite);
void spriteSetTevStagesBlend21(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend22(sSprite* sprite);
void spriteSetTevStagesBlend23(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend24(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend25(sSprite* sprite, int alphaFlag);
void spriteSetTevStagesBlend28(sSprite* sprite);
void spriteSetTevStagesBlend3(sSprite* sprite, int alphaFlag);
void* materialGetNext(u8* object);
void* spriteFromIndex(u32 index);
u16 spriteToIndex(void* sprite);
void spriteSetColour(sSprite* sprite, const sU8Color* colour);
void spriteSetKind(sSprite* sprite, int index, int value);
void spriteSetLayerWrap(sSprite* sprite, int index, int value);
void spriteSetOverlayTexture(sSprite* sprite, void* texture);  // sSprite
void spriteSetLayerFlag(sSprite* sprite, int layer, int set);
void* spriteFindByTexture(void* texture);
u8 spriteExchangeSingleStageMode(u8 mode);
}

extern u8 gSingleStageMode;  // the layer mode spriteExchangeSingleStageMode sets

extern "C" {
void spriteDeleteAll();
void spriteReportAll();
void* spriteConstructCopy(void* memory, const sSprite* source);
void* spriteInitFromTextureRequest(void* memory, const sSpriteTextureRequest* request, int blend);
void bucketSetQueuePair(void* object, void* first, void* second, u32 key);
int bucketBufferAllocate();
int spriteApplyAlphaCompare(sSprite*);
int spriteBindWithTevColour3(sSprite* sprite);
int spriteCreateFreelist(u32 count);  // 0 when there is no slot
int spriteGetCullModeCode(const sSprite* sprite);
int spriteUpdateTevAlphaLevel(sSprite* sprite);
sSprite* spriteFindByMaterial(void* texture);
sSprite* spriteFindByTextureRequest(const sSpriteTextureRequest* request, int blend);
sSprite* spriteFindDrawEqual(sSprite* sprite);
sSprite* spriteLayerConstruct(sSpriteLayer* layer);
void drawStateSetTextureAndKColor(void* texture, u8 value);
void spriteEnableAlphaTestFromTexture(sSprite* sprite);
void spriteSetLateZFromTexture(sSprite* sprite);
void freelistLogFull(cFreelist* freelist);
void spriteApplyTextureRequest(sSprite* sprite, const sSpriteTextureRequest* request, int blend);
void spriteDelete(sSprite* sprite);
void spriteDestroyFreelist();
void spriteFreelistRelease(void* sprite);
void spriteLayerReset(sSpriteLayer* layer);
void spriteListPushFront(sSprite* sprite);
void spriteListRemove(sSprite* sprite);
void spriteResetState(sSprite* sprite);
void spriteSetBlend(sSprite* sprite, int mode);
void spriteSetColour2(sSprite* sprite, const sU8Color* colour);
void spriteSetLayerTexture(sSprite* sprite, void* texture, int layer);
void spriteSetPackedBlendMode(sSprite* sprite, u32 a, u32 b, u32 c, u32 d);
void spriteUnbind();
void tevInvalidateColour2Alpha();
void* spriteConstructFromMaterial(void* memory, void* texture);
void* textureFindByNameOrDefault(const char* name);
void* spriteConstructFromTexture(void* memory, void* texture);
sSpriteHook spriteExchangeBindHook(sSpriteHook value);
}

#endif
