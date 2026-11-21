// The terrain particle generator data (the cells).
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"

sTerrainParticleCells::sTerrainParticleCells() {
    mpVtbl = __vt__21sTerrainParticleCells;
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
    mParticleTexture = 0;
    mSprite = 0;
    meMaterialAlphaMode = 1;
    meTextureFrameFormat = 1;
    mfTextureFrameWeightTotal = 0.0f;
    miBlendOverlapRange = 0x20;
    mfBlendSizeScaleMin = 0.5f;
    miFlags = 3;
    mfAspectX = 1.0f;
    mfAspectY = 1.0f;
    meAnimationType = 0;
    mfAnimationStrength = 0.2f;
    mfTextureFrameWeight0 = 1.0f;
    mfTextureFrameSkewSize0 = 0.0f;
    mfTextureFrameSizeVariation0 = 0.0f;
    mfTextureFrameWeight1 = 1.0f;
    mfTextureFrameSkewSize1 = 0.0f;
    mfTextureFrameSizeVariation1 = 0.0f;
    mfTextureFrameWeight2 = 1.0f;
    mfTextureFrameSkewSize2 = 0.0f;
    mfTextureFrameSizeVariation2 = 0.0f;
    mfTextureFrameWeight3 = 1.0f;
    mfTextureFrameSkewSize3 = 0.0f;
    mfTextureFrameSizeVariation3 = 0.0f;
}

sTerrainParticleCells::~sTerrainParticleCells() {
    mpVtbl = __vt__21sTerrainParticleCells;
    if (mpTerrainTexture) {
        cTerrainObj* object = mpTerrainTexture->mpOwner;
        if (object) {
            object->onTextureReleased();
            textureSetOwner((sTexture*)mpTerrainTexture, 0);
        }
    }
}

extern "C" void terrainParticleGeneratorDataDoNothing() {
}

// The weights summed into mfTextureFrameWeightTotal itself; the second angle in a local
extern "C" void terrainParticleGeneratorDataSetParams(cTerrainObj* self, const sTerrainGenParams* params) {
    sTerrainGenParams& p = self->mParams;
    sSprite* sprite = p.mpSprite;
    p = *params;
    p.mpSprite = sprite;
    f32 first = (f32)cos(0.017453292f * p.mfSlopeAngleRangeBegin);
    p.mfSlopeCosMin = first;
    f32 angle = 0.017453292f * p.mfSlopeAngleRangeEnd;
    f32 second = (f32)cos(angle);
    p.mfSlopeCosMax = second;
    if (p.mfSlopeCosMin > second) {
        p.mfSlopeCosMax = p.mfSlopeCosMin;
        p.mfSlopeCosMin = second;
    }
    p.mfSizeY = p.mfSizeX;
    p.mfSizeVariationY = p.mfSizeVariationX;
    if (!p.mpSprite && p.mpTexture && p.mpTerrainTexture) {
        if (!p.mpSprite) {
            void* memory = spriteFreelistTake(sizeof(sSprite));
            if (memory) {
                memory = spriteConstructFromTexture(memory, p.mpTexture);
            }
            p.mpSprite = (sSprite*)memory;
        }
        if (p.mpTerrainTexture) {
            if (!p.mpTerrainTexture->mpOwner) {
                textureSetOwner(p.mpTerrainTexture, self);
            }
        }
    }
    if (p.mpSprite) {
        spriteSetLayerWrap(p.mpSprite, 0, 5);
        spriteSetKind(p.mpSprite, 0, p.meMaterialAlphaMode);
        p.mpSprite->mFlags = (p.mpSprite->mFlags & gSpriteFlagMask) | 2;
        if (p.mpTexture->mFlags & 0x400) {
            p.mpSprite->mFlags |= 4;
            spriteSetBlend(p.mpSprite, 0x1E);
        }
    }
    p.mfAspectX = 1.0f;
    p.mfAspectY = 1.0f;
    if (p.mpTexture) {
        u16 width = p.mpTexture->getWidth();
        u16 height = p.mpTexture->getHeight();
        if (width != height) {
            if (width > height) {
                p.mfAspectX = (f32)width / (f32)height;
            } else {
                p.mfAspectY = (f32)height / (f32)width;
            }
        }
    }
    p.mfTextureFrameWeightTotal = 0.0f;
    for (int i = 0; i < 4; i++) {
        p.mfTextureFrameWeightTotal += p.mWeights[i];
    }
}

extern "C" void terrainParticleGeneratorDataSetParamsAndDeactivateCells(cVirt1* object) {
    object->setParams();
    particleGridDeactivateAll(object);
}

extern "C" int terrainParticleGeneratorDataGetTypeTag() {
    return 0x54504152;
}

extern "C" const char* terrainParticleGeneratorDataGetClassName() {
    return "TerrainParticleGeneratorData";
}

// the terrain particle generator data; slot 5 is the cells' destructor
extern "C" void __dt__21sTerrainParticleCellsFv();
void* __vt__21sTerrainParticleCells[8] = {
    0, 0, (void*)terrainParticleGeneratorDataGetTypeTag, (void*)terrainParticleGeneratorDataGetClassName,
    (void*)terrainParticleGeneratorDataDoNothing, (void*)__dt__21sTerrainParticleCellsFv,
    (void*)terrainParticleGeneratorDataSetParams, (void*)terrainParticleGeneratorDataSetParamsAndDeactivateCells,
};
