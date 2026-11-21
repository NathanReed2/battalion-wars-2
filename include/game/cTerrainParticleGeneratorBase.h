// The settings of the particles (grass, stones) scattered over a terrain type, and the particle cells built from them.
#ifndef GAME_CTERRAINPARTICLEGENERATORBASE_H
#define GAME_CTERRAINPARTICLEGENERATORBASE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/sTerrainParticleCells.h"

class cTexture;
struct sSprite;

// Reflected enum types of the parameters
enum eTerrainParticleFrame {
    eTERRAIN_PARTICLE_FRAMES_1X1,
    eTERRAIN_PARTICLE_FRAMES_2X2,
    eTERRAIN_PARTICLE_FRAMES_4X4
};

enum eAlphaMode {
    ALPHA_MODE_BLEND = 1,
    ALPHA_MODE_ADDITIVE,
    ALPHA_MODE_SUBTRACTIVE
};

enum eTerrainParticleFlags {
    eTERRAIN_PARTICLE_FLAG_NO_UNDERWATER = 1,
    eTERRAIN_PARTICLE_FLAG_SIZE_BASED_ON_BLEND = 2,
    eTERRAIN_PARTICLE_FLAG_UV_FLIP_VARIATION = 4,
    eTERRAIN_PARTICLE_FLAG_SIZE_VARIATION_2X2 = 8,
    eTERRAIN_PARTICLE_FLAG_SIZE_NO_SHRINK = 0x10
};

enum eTerrainParticleAnimation {
    eTERRAIN_PARTICLE_NO_ANIMATION,
    eTERRAIN_PARTICLE_SKEW_ANIMATION,
    eTERRAIN_PARTICLE_TEXTURE_ANIMATION
};

// The parameter block: the generator's reflected members, copied into its particle cells
// (cTerrainParticleGeneratorData's sTerrainGenParams).
struct sTerrainParticleGenParams {
    sTerrainParticleGenParams() {
        mfSizeX = 0.2f;
        mfSizeY = 0.0f;
        mfSizeVariationX = 0.75f;
        mfSizeVariationY = 0.0f;
        mfPosVariation = 0.5f;
        mfSlopeAngleRangeBegin = 0.0f;
        mfSlopeAngleRangeEnd = 25.0f;
        mfSlopeCosMin = 0.0f;
        mfSlopeCosMax = 0.0f;
        mfDensity = 1.0f;
        mpTerrainTexture = 0;
        mpParticleTexture = 0;
        mpSprite = 0;
        meMaterialAlphaMode = ALPHA_MODE_BLEND;
        meTextureFrameFormat = eTERRAIN_PARTICLE_FRAMES_2X2;
        mfTextureFrameWeightTotal = 0.0f;
        miBlendOverlapRange = 0x20;
        mfBlendSizeScaleMin = 0.5f;
        miFlags = eTERRAIN_PARTICLE_FLAG_NO_UNDERWATER | eTERRAIN_PARTICLE_FLAG_SIZE_BASED_ON_BLEND;
        mfAspectX = 1.0f;
        mfAspectY = 1.0f;
        meAnimationType = eTERRAIN_PARTICLE_NO_ANIMATION;
        mfAnimationStrength = 0.2f;
        for (int i = 0; i < 4; i++) {
            mfTextureFrameWeights2X2[i] = 1.0f;
            mfTextureFrameSkewSize2X2[i] = 0.0f;
            mfTextureFrameSizeVariation2X2[i] = 0.0f;
        }
    }

  f32 mfSizeX;                     // reflected
  f32 mfSizeY;                     // set to mfSizeX
  f32 mfSizeVariationX;            // reflected
  f32 mfSizeVariationY;            // set to mfSizeVariationX
  f32 mfPosVariation;              // reflected
  f32 mfSlopeAngleRangeBegin;      // reflected, degrees
  f32 mfSlopeAngleRangeEnd;        // reflected, degrees
  f32 mfSlopeCosMin;               // the smaller cosine of the two angles
  f32 mfSlopeCosMax;               // the larger one
  f32 mfDensity;                   // reflected
  cTexture* mpTerrainTexture;      // reflected
  cTexture* mpParticleTexture;     // reflected
  sSprite* mpSprite;               // made from mpParticleTexture
  eAlphaMode meMaterialAlphaMode;  // reflected as sAlphaMode
  eTerrainParticleFrame meTextureFrameFormat;   // reflected
  f32 mfTextureFrameWeights2X2[4];       // reflected
  f32 mfTextureFrameWeightTotal;          // their sum
  f32 mfTextureFrameSkewSize2X2[4];      // reflected
  f32 mfTextureFrameSizeVariation2X2[4]; // reflected
  u32 miBlendOverlapRange;         // reflected
  f32 mfBlendSizeScaleMin;         // reflected
  u32 miFlags;                     // reflected, eTerrainParticleFlags
  f32 mfAspectX;                   // the particle texture's aspect
  f32 mfAspectY;
  eTerrainParticleAnimation meAnimationType;    // reflected
  f32 mfAnimationStrength;         // reflected
};

// The virtual functions of the particle cells
class cTerrainParticleCells {
public:
    virtual int getTypeTag();                                                  // 'TPAR'
    virtual const char* getClassName();
    virtual void doNothing();
    virtual ~cTerrainParticleCells();
    virtual void setParams(const sTerrainParticleGenParams& params);
    virtual void setParamsAndDeactivateCells(const sTerrainParticleGenParams& params);
};

class cTerrainParticleGeneratorBase : public cBase, public sTerrainParticleGenParams {
public:
    REFLECT_DECLARE(cTerrainParticleGeneratorBase)
    static cTypeList sBaseTypes;

    cTerrainParticleGeneratorBase();
    virtual ~cTerrainParticleGeneratorBase();
    virtual void onPropertyChanged(const cFxString& name, int index);   // the cells take the new parameters
    virtual void onLevelLoaded();                                          // the cells take the parameters

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  sTerrainParticleCells mCells;
  bool mParamsSet;                                    // set by onLevelLoaded
  u8 pad_131[3];
};

#endif
