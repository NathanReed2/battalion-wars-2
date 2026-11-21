#include "game/physics/cPhysHandle.h"
#include "game/scalar_ops.h"
#include "game/drawState.h"
#include "game/engineConstants.h"
#include "game/cRenderTarget.h"
#include "game/terrainParticleCell.h"

// declared here: they differ from other units' declarations
extern "C" {
void viewGetPlaneAhead(void* a, void* b, f32 c);
sRecordTop* worldFindLoadedPatchAt(void* owner, f32* pos);
void __register_global_object(void* object, void* destructor, void* registration);
}

u8 sParticlePassActive[8];
u32 sTerrainParticlePatchFreelist;
s32 sFogModeBeforeParticles;                               // fog mode before the particle pass
s32 sColourScaleBeforeParticles;                               // before the particle pass
u32 gParticleCounterA;
u32 gParticleCounterB;
u32 gParticleCounterC;
f32 gParticleViewRange = 30.0f;
f32 gParticleAlphaDistance = 22.0f;
u8 gTerrainParticlesEnabled = 1;
u8 gTerrainParticlesLit = 1;                            // a byte, unaligned

extern "C" void particleObjectLoadViewAndStart(u8* self) {
    memcpy(self + 0x150, gParticleSineSumBuffer, 0x640);
    u8* view = (u8*)gCurrentView;
    u8* camera = view + 0x2C0;
    psCopyVec4(self + 0x00, camera);
    psCopyVec4(self + 0x10, camera + 0x10);
    ((f32*)self)[4] *= 2.0f;
    ((f32*)self)[5] *= 2.0f;
    ((f32*)self)[6] *= 2.0f;
    psCopyVec4(self + 0x20, &gParticleFadePlane);
    f32 pair[2];
    pair[0] = *(f32*)(view + 0x5BC);
    f32 range = gParticleViewRange;
    pair[1] = range;
    f32 water = gWorldInstance->mWaterLevel;
    frustumBuildFromCamera((cFrustum*)(self + 0x30), (const cMatrix4x4*)camera, pair, (const f32*)(view + 0x570), *(view + 0x5EC), water);
    sParticlePassActive[0] = 1;
}

extern "C" void particleClearActiveFlag(u8*) {
    sParticlePassActive[0] = 0;
}

extern "C" sParticleCell* particleCellInit(sParticleCell* self) {
    sParticleGroup* group = self->mGroups;
    do {
        group->mFirst = 0;
        group->mCount = 0;
        group->mDry = 0;
        group->mWet = 0;
        group->mpGenerator = 0;
        group++;
    } while (group < &self->mGroups[2]);
    self->mBoundsMin.z = -1.0f;
    self->mBoundsMin.y = -1.0f;
    self->mBoundsMin.x = -1.0f;
    self->mBoundsMax.z = 1.0f;
    self->mBoundsMax.y = 1.0f;
    self->mBoundsMax.x = 1.0f;
    self->mBoundsMax.w = 1.0f;
    self->mBoundsMin.w = 1.0f;
    self->mRandomSeed = 0;
    psCopyVec4(&self->mBoundsMin, &gAxisW);
    psCopyVec4(&self->mBoundsMax, &gAxisW);
    self->mPos[0] = 0.0f;
    self->mPos[1] = 0.0f;
    self->mActive = 0;
    self->mWet = 0;
    self->mRest = 0;
    return self;
}

extern "C" sParticleCell* particleCellDestroy(sParticleCell* self, int flag) {
    if (self) {
        self->mActive = 0;
        if (flag > 0) {
            particleCellFree(self);
        }
    }
    return self;
}

extern "C" int particleCellFindGenerators(sParticleCell* self) {
    sTerrainOwner* a;
    sRecord108* record = worldFindLoadedPatchAt(gWorldInstance, self->mPos)->mpSprite;
    sTerrainOwner* b;
    cTerrainObj* object;
    int found = 0;
    a = record->mpA;
    b = record->mpB;
    if (a) {
        object = a->mpOwner;
        if (object) {
            if (object->getTypeTag() == 0x54504152) {
                self->mGroups[0].mpGenerator = object;
                found = 1;
            }
        }
    }
    if (b) {
        cTerrainObj* second = b->mpOwner;
        if (second) {
            if (second->getTypeTag() == 0x54504152) {
                self->mGroups[1].mpGenerator = second;
                found++;
            }
        }
    }
    return found;
}

extern "C" void particleCellDeactivate(sParticleCell* self) {
    self->mActive = 0;
    particleCellPopulate(self, self->mPos);
}

extern "C" int particleCellHasGenerator(sParticleCell* self, void* filter) {
    if (!filter) {
        return 1;
    }
    if (!self->mActive) {
        return 0;
    }
    if (self->mGroups[0].mpGenerator == filter) {
        return 1;
    }
    return self->mGroups[1].mpGenerator == filter;
}

extern int gTevColourScale;

// the cell's random sequence (a 32-bit linear congruential generator): the top 28 bits
static inline u32 nextRandom(sParticleCell* cell) {
    cell->mRandomSeed = cell->mRandomSeed * 1664525 + 1013904223;
    return (u32)cell->mRandomSeed >> 4;
}

static inline f32 toUnit(u32 random) {
    return 3.7252903e-9f * (f32)random;
}

// a random value from -range to range
static inline f32 randomSigned(sParticleCell* cell, f32 range) {
    return 2.0f * (range * toUnit(nextRandom(cell))) - range;
}

// cProbeHit's constructor body, run again on the same object before each probe
static inline void clearProbePosition(cProbeHit* hit) {
    const void* origin = &gOrigin;
    psCopyVec4Pairs(hit->mPosition, origin);
    hit->mPosition.y = -1.0f;
}

static inline void resetProbe(cProbeHit* hit, u8 mask) {
    clearProbePosition(hit);
    const void* axis = &gAxisY;
    psCopyVec4HiFirst(&hit->mNormal, axis);
    hit->mCellX = 0;
    hit->mCellZ = 0;
    hit->mColour[0] = gProbeColour[0];
    hit->mColour[1] = gProbeColour[1];
    hit->mColour[2] = gProbeColour[2];
    hit->mColour[3] = gProbeColour[3];
    hit->mpObject = 0;
    hit->mMask = mask;
    hit->mFlags = 0;
}

// scatters the particles of the cell: 20 x 20 samples of the terrain 0.8 apart at the cell's position, each a particle of
// one of the two generators when the surface suits it; returns whether the cell has any
extern "C" int particleCellPopulate(sParticleCell* cell, f32* pos) {
    sTerrainGenParams* params;
    f32 x = pos[0];
    f32 z = pos[1];
    cell->mPos[0] = x;
    cell->mPos[1] = z;
    cell->mActive = 0;
    if (particleCellFindGenerators(cell) == 0) {
        return 0;
    }
    // the seed: x's first value plus z's
    cell->mRandomSeed = ((((u32)z * 1664525 + 1013904223) >> 4) - 1) +
                     (((u32)(cell->mRandomSeed = (u32)x * 1664525 + 1013904223) >> 4) + 1);
    cProbeHit hit;
    cell->mBoundsMin.x = x;
    cell->mBoundsMin.y = 50000.0f;
    cell->mBoundsMin.z = z;
    cell->mBoundsMax.x = 16.0f + x;
    cell->mBoundsMax.y = -50000.0f;
    cell->mBoundsMax.z = 16.0f + z;
    f32 waterLevel = gWorldInstance->mWaterLevel;
    u32 shade = 255;
    if (gTevColourScale == 1) {
        shade = 128;
    } else if (gTevColourScale == 2) {
        shade = 64;
    }
    int front = 0;
    int back = 399;
    f32 offsetZ = 0.0f;
    for (u32 row = 0; row < 20; row++) {
        f32 offsetX = 0.0f;
        for (u32 column = 0; column < 20; column++, offsetX += 0.8f) {
            u32 wet = 0;
            f32 position[2];
            position[0] = cell->mPos[0];   // copied, then offset
            position[1] = cell->mPos[1];
            position[0] += offsetX;
            position[1] += offsetZ;
            resetProbe(&hit, 15);
            worldProbeTerrainAt(gWorldInstance, position, &hit);
            int first = hit.mColour[3] >= 0x80;
            cTerrainObj* generator = cell->mGroups[first].mpGenerator;
            if (!generator) {
                continue;
            }
            f32 jitterX = randomSigned(cell, generator->mParams.mfPosVariation);
            f32 jitterZ = randomSigned(cell, generator->mParams.mfPosVariation);
            position[0] += jitterX;
            position[1] += jitterZ;
            f32 localX = offsetX + jitterX;
            f32 localZ = offsetZ + jitterZ;
            resetProbe(&hit, 15);
            worldProbeTerrainAt(gWorldInstance, position, &hit);
            f32 ground = hit.mPosition.y;
            if (hit.mFlags & 0x10) {
                continue;
            }
            u8 blend = hit.mColour[3];
            u32 band = generator->mParams.miBlendOverlapRange;
            int second;
            if (blend < 0x80 - band) {
                second = 0;
            } else if (blend > 0x80 + band) {
                second = 1;
            } else {
                second = (nextRandom(cell) & 0x3F) >= 0x20;
            }
            cTerrainObj* chosen = cell->mGroups[second].mpGenerator;
            if (!chosen) {
                continue;
            }
            params = &chosen->mParams;
            if (params->mfSlopeCosMin > hit.mNormal.y) {
                continue;
            }
            if (params->mfSlopeCosMax < hit.mNormal.y) {
                continue;
            }
            u8 variant = 0;
            if (params->meTextureFrameFormat == 1) {
                f32 pick = params->mfTextureFrameWeightTotal * toUnit(nextRandom(cell));
                f32 sum = 0.0f;
                for (int i = 0; i < 4; i++) {
                    sum += params->mWeights[i];
                    if (sum >= pick) {
                        variant = i;
                        break;
                    }
                }
            } else if (params->meTextureFrameFormat == 2) {
                variant = nextRandom(cell) & 0xF;
            } else {
                nextRandom(cell);
            }
            if (params->miFlags & 4) {
                if ((nextRandom(cell) & 0x3F) >= 0x20) {
                    variant = variant + 0x10;
                }
            }
            f32 width = params->mfSizeX;
            f32 height = params->mfSizeY;
            f32 growX, growY;
            if ((params->miFlags & 8) && params->meTextureFrameFormat == 1) {
                if (params->miFlags & 0x10) {
                    growX = params->mfTextureFrameSizeVariation2X2[variant & 3] * toUnit(nextRandom(cell));
                } else {
                    growX = randomSigned(cell, params->mfTextureFrameSizeVariation2X2[variant & 3]);
                }
                growY = growX;
            } else {
                if (params->miFlags & 0x10) {
                    growX = params->mfSizeVariationX * toUnit(nextRandom(cell));
                    growY = params->mfSizeVariationY * toUnit(nextRandom(cell));
                } else {
                    growX = randomSigned(cell, params->mfSizeVariationX);
                    growY = randomSigned(cell, params->mfSizeVariationY);
                }
                if (params->mfSizeVariationX == params->mfSizeVariationY) {
                    growY = growX;
                }
            }
            width += growX;
            height += growY;
            if (params->miFlags & 2) {
                f32 scale = 0.003921569f * (f32)blend;
                if (!second) {
                    scale = 1.0f - scale;
                }
                scale = clampInPlace(scale, params->mfBlendSizeScaleMin, 1.0f);
                width *= scale;
                height *= scale;
            }
            if (width <= 0.0f || height <= 0.0f) {
                continue;
            }
            width *= params->mfAspectX;
            width *= 0.5f;
            height *= params->mfAspectY;
            height *= 0.5f;
            // the cell's height range: the differences are locals made after the three values
            f32 top = ground + height;
            f32 lowest = cell->mBoundsMin.y;
            f32 highest = cell->mBoundsMax.y;
            f32 below = top - lowest;
            f32 above = highest - top;
            if (below < 0.0f) {
                lowest = top;
            }
            highest = above >= 0.0f ? highest : top;
            cell->mBoundsMin.y = lowest;
            cell->mBoundsMax.y = highest;
            if (toUnit(nextRandom(cell)) > params->mfDensity) {
                continue;
            }
            if (ground <= waterLevel) {
                if (params->miFlags & 1) {
                    continue;
                }
                wet = 1;
            }
            sTerrainParticle* particle = &cell->mParticles[!second ? front : back];
            u32 red;
            u32 green;
            u32 blue;
            if (gTerrainParticlesLit) {
                red = hit.mColour[0];
                green = hit.mColour[1];
                blue = hit.mColour[2];
            } else {
                red = shade;
                green = shade;
                blue = shade;
            }
            f32 lean = params->mfTextureFrameSkewSize2X2[variant & 3];
            lean = 2.0f * (lean * toUnit(nextRandom(cell))) - lean;
            particle->mX = (s16)(16.0f * localX);
            particle->mY = (s16)(16.0f * ground);
            particle->mZ = (s16)(16.0f * localZ);
            particle->mW = 16;
            particle->mColour = (red << 24) | (green << 16) | (blue << 8);
            particle->mSizeX = (u8)(16.0f * width);
            particle->mSizeY = (u8)(16.0f * height);
            particle->mVariant = variant;
            particle->mWet = wet;
            particle->mLean = (u8)(16.0f * lean);
            if (wet) {
                cell->mWet = 1;
            }
            if (!second) {
                front++;
            }
            if (second) {
                back--;
            }
        }
        offsetZ += 0.8f;
    }
    cell->mGroups[0].mFirst = 0;
    cell->mGroups[0].mCount = front;
    cell->mGroups[0].mDry = 0;
    cell->mGroups[0].mWet = 0;
    cell->mGroups[1].mFirst = back + 1;
    cell->mGroups[1].mCount = 399 - back;
    cell->mGroups[1].mDry = 0;
    cell->mGroups[1].mWet = 0;
    if (cell->mGroups[0].mCount != 0 || cell->mGroups[1].mCount != 0) {
        cell->mActive = 1;
        for (u32 g = 0; g < 2; g++) {
            sParticleGroup* group = &cell->mGroups[g];
            u32 end = group->mFirst + group->mCount;
            for (u32 i = group->mFirst; i < end; i++) {
                sTerrainParticle& particle = cell->mParticles[i];
                if (particle.mWet) {
                    group->mWet++;
                } else {
                    group->mDry++;
                }
            }
        }
    }
    return cell->mActive;
}

typedef __vec2x32float__ f32x2;

// one vertex to the write-gather pipe: the position pair, z, the colour and the texture index
static inline void fifoVertex(f32x2 xy, f32 z, u32 colour, u16 uv) {
    *(volatile f32x2*)&gGxFifo = xy;
    gGxFifo.f = z;
    gGxFifo.ui = colour;
    gGxFifo.us = uv;
}

// draws the particles of one group of the cell, the dry or the wet ones, as camera-facing quads standing on the surface; a
// particle behind the camera is four empty vertices. The positions are float pairs: (x, y) and (z, w) of the particle
// plus the cell's corner, the half width and the height, and the lean (dequantised loads)
extern "C" void particleCellDrawGroup(sParticleCell* cell, int group, int wet) {
    sParticleGroup* range = &cell->mGroups[group];
    if (wet && (range->mpGenerator->mParams.miFlags & 1)) {
        return;
    }
    u32 first = range->mFirst;
    u32 count = range->mCount;
    if (count == 0) {
        return;
    }
    s32 quads = wet ? range->mWet : range->mDry;
    if (quads == 0) {
        return;
    }
    sTerrainGenParams* params = &range->mpGenerator->mParams;
    u32 uvBase = (params->meTextureFrameFormat & 0x1FF) << 7;
    int animation = params->meAnimationType;
    f32 speed = params->mfAnimationStrength;
    GXBegin(GX_QUADS, GX_VTXFMT6, (u16)(quads << 2));
    sParticleDrawCache* cache = (sParticleDrawCache*)OS_CACHE_BASE;
    f32x2 corner = psLoadPairVec(cell->mPos);
    f32x2 zero = psSubPairs(corner, corner);
    f32x2 cornerXY = psPair00(corner, zero);
    f32x2 cornerZW = psMerge10Pairs(corner, zero);
    register f32x2 viewXY, viewZW;
    register const void* viewLo = &cache->mView[0];
    register const void* viewHi = &cache->mView[2];
    PS_LOAD_PAIR_INTO(viewXY, viewLo);
    PS_LOAD_PAIR_INTO(viewZW, viewHi);
    u32 end = first + count;
    for (u32 i = first; i < end; i++) {
        sTerrainParticle* particle = &cell->mParticles[i];
        if ((u8)wet != particle->mWet) {
            continue;
        }
        f32x2 rawXY = psLoadPairQ5(&particle->mX);   // dequantised pair load
        f32x2 rawZW = psLoadPairQ5(&particle->mZ);
        f32x2 xy = psAddPairs(rawXY, cornerXY);
        f32x2 zw = psAddPairs(rawZW, cornerZW);
        register f32 size;
        register const void* sizeAt = &particle->mSizeX;
        PS_LOAD_PAIR_Q_INTO(size, sizeAt, 6);
        u32 colour = particle->mColour;
        u8 variant = particle->mVariant;
        f32 depth = psDot4Pairs(xy, zw, viewXY, viewZW);
        if (depth <= 0.0f) {
            fifoVertex(zero, psPairLane0(zero), 0, 0);
            fifoVertex(zero, psPairLane0(zero), 0, 0);
            fifoVertex(zero, psPairLane0(zero), 0, 0);
            fifoVertex(zero, psPairLane0(zero), 0, 0);
            continue;
        }
        volatile u8 alpha[4];                       // the depth as a byte through a quantised store
        psStoreOneQ2(alpha, depth);
        register f32x2 rightXY, rightZW;
        register const void* rightHi = &cache->mRight[2];
        register const void* rightLo = &cache->mRight[0];
        PS_LOAD_PAIR_INTO(rightXY, rightLo);
        PS_LOAD_PAIR_INTO(rightZW, rightHi);
        f32x2 upXY = psLoadPairVec(&cache->mUp[0]);
        f32x2 upZW = psLoadPairVec(&cache->mUp[2]);
        f32x2 topXY = psMuls1Pair(upXY, size);
        f32x2 topZW = psMuls1Pair(upZW, size);
        colour |= alpha[0];
        f32x2 rightXYc = psMadds0Pair(rightXY, size, xy);
        f32x2 rightZ = psMadds0Pair(rightZW, size, zw);
        f32x2 leftXY = psMadds0Pair(psNegPair(rightXY), size, xy);
        f32x2 leftZ = psMadds0Pair(psNegPair(rightZW), size, zw);
        if (animation == 2) {
            volatile u8 frame;                     // as alpha above: the byte through a quantised store, read back
            psStoreOneQ2(&frame, speed * cache->mPhase[i]);
            variant = frame & 0xF;
        }
        u16 uv = uvBase + variant * 4;
        if (particle->mLean != 0 || animation != 0) {
            f32 shear = psLoadOneQ7(&particle->mLean);
            if (animation == 1) {
                shear = speed * cache->mPhase[i] + shear;
            }
            topXY = psMadds0Pair(rightXY, shear, topXY);
            topZW = psMadds0Pair(rightZW, shear, topZW);
        }
        fifoVertex(leftXY + topXY, psPairLane0(leftZ + topZW), colour, uv);
        fifoVertex(rightXYc + topXY, psPairLane0(rightZ + topZW), colour, uv + 1);
        fifoVertex(rightXYc, psPairLane0(rightZ), colour, uv + 2);
        fifoVertex(leftXY, psPairLane0(leftZ), colour, uv + 3);
    }
}

extern "C" u8* particleCellWriteRecords(sParticleCell* self, void* a, u8* buffer, int kind) {
    cTerrainObj* first = self->mGroups[0].mpGenerator;
    u32 firstValue = first ? (u32)first->mParams.mpSprite : 0;
    cTerrainObj* second = self->mGroups[1].mpGenerator;
    u32 secondValue = second ? (u32)second->mParams.mpSprite : 0;
    if (firstValue) {
        buffer[1] = kind;
        buffer[0] = 0;
        bucketSetQueuePair(a, self, buffer, firstValue);
        buffer += 2;
    }
    if (secondValue) {
        buffer[0] = 1;
        buffer[1] = kind;
        bucketSetQueuePair(a, self, buffer, secondValue);
        buffer += 2;
    }
    return buffer;
}

extern "C" void particleCellApplyPair(sParticleCell* a, const u8* pair) {
    particleCellDrawGroup(a, pair[0], pair[1] != 0);
}

// the GX state of the terrain particle pass: quads of float positions, colours and the texture coordinates of
// particleTexCoords by index; the view's depth row to alpha (255 at the near distance, 0 at the far one); the GQRs of the
// draw's dequantising loads (s16, u8, s8, by 1/16)
extern "C" void particleDrawBegin() {
    spriteResetDrawState();
    particlePassGlobalParams(gCurrentView);
    gxSetVtxDescCached(1, 1, 0, 3, 0, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, particleTexCoords, sizeof(sVec2));
    drawStateSetDepthUpdate(1);
    drawStateSetDepthTest(1);
    sFogModeBeforeParticles = gFogMode;
    if (gFogMode != 1) {
        drawStateSetFogMode(1);
    }
    gxResetMaterialColor();
    sColourScaleBeforeParticles = gTevColourScale;
    if (gTevColourScale == 0) {
        tevExchangeColourScale(1);
    } else if (gTevColourScale == 1) {
        tevExchangeColourScale(2);
    }
    gxSetTexMatrixOffsetPair(&kVec2Zero.x, &kVec2Zero.x, 1.0f);
    if (gGraphicsState.mChan[0].mCtrl != 0x8006 || gGraphicsState.mChan[2].mCtrl != 0x8006) {
        gGraphicsState.mChan[0].mCtrl = 0x8006;
        gGraphicsState.mChan[2].mCtrl = 0x8006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
    cMatrix4x4 source = gIdentityMatrix;
    f32 mtx[3][4];
    mtx[0][0] = source.m[0][0];
    mtx[0][1] = source.m[1][0];
    mtx[0][2] = source.m[2][0];
    mtx[0][3] = source.m[3][0];
    mtx[1][0] = source.m[0][1];
    mtx[1][1] = source.m[1][1];
    mtx[1][2] = source.m[2][1];
    mtx[1][3] = source.m[3][1];
    mtx[2][0] = source.m[0][2];
    mtx[2][1] = source.m[1][2];
    mtx[2][2] = source.m[2][2];
    mtx[2][3] = source.m[3][2];
    PSMTXConcat(gCurrentView->mViewMatrix, mtx, mtx);
    GXLoadPosMtxImm(mtx, 0);
    GXSetCurrentMtx(0);
    f32 scale = 1.0f / (gParticleAlphaDistance - gParticleViewRange);
    f32 offset = scale * -gParticleViewRange;
    sVector4& fade = gParticleFadePlane;
    fade.x = gCurrentView->mCameraMatrix[0][2];
    fade.y = gCurrentView->mCameraMatrix[1][2];
    fade.z = gCurrentView->mCameraMatrix[2][2];
    fade.w = gCurrentView->mCameraMatrix[3][2];
    psScaleVec4(&fade, &fade, scale);
    fade.w += offset;
    fade.x *= 255.0f;
    fade.y *= 255.0f;
    fade.z *= 255.0f;
    fade.w *= 255.0f;
    particleObjectLoadViewAndStart((u8*)OS_CACHE_BASE);
    OSSetGQR5(OS_GQR_TYPE_S16, 4);
    OSSetGQR6(OS_GQR_TYPE_U8, 4);
    OSSetGQR7(OS_GQR_TYPE_S8, 4);
}

// puts back what particleDrawBegin changed
extern "C" void particleDrawEnd() {
    OSInitFastCast();
    if (sFogModeBeforeParticles != gFogMode) {
        drawStateSetFogMode(sFogModeBeforeParticles);
    }
    tevExchangeColourScale(sColourScaleBeforeParticles);
    particleGlobalsClear();
    particleClearActiveFlag((u8*)OS_CACHE_BASE);
}

extern "C" void particlePassGlobalParams(void* a) {
    viewGetPlaneAhead(a, &gParticleViewPlane, gParticleViewRange);
}

extern "C" void particleParamsUpdateGlobal() {
    particleParamsFillSineSumBuffer(&gTerrainParticleAnimation, gParticleSineSumBuffer, 400);
    particleParamsAdvancePositions(&gTerrainParticleAnimation);
}

extern "C" void particleTablesInit() {
    for (int i = 0; i < 400; i++) {
        gParticleSineSumBuffer[i] = 0.0f;
    }
    sineTableFill();
}

extern "C" void particleParamsCopyToGlobal(cTerrainParticleAnimation* object) {
    gTerrainParticleAnimation.mParams = object->mParams;
}

extern "C" void particleGlobalsClear() {
    gParticleCounterA = 0;
    gParticleCounterB = 0;
    gParticleCounterC = 0;
}

static inline void setQuadTexCoords(sVec2* quad, f32 left, f32 top, f32 right, f32 bottom) {
    quad[0].x = left;
    quad[0].y = top;
    quad[1].x = right;
    quad[1].y = top;
    quad[2].x = right;
    quad[2].y = bottom;
    quad[3].x = left;
    quad[3].y = bottom;
}

// fills particleTexCoords: layout 0 the whole texture, layout 1 three quarters of a 2 x 2 sheet (top left, top
// right, bottom right), layout 2 the cells of a 4 x 4 sheet; quads 16-31 of each layout are 0-15 mirrored left to right
extern "C" void particleTexCoordsInit() {
    for (int i = 0; i < 4; i++) {
        setQuadTexCoords(particleTexCoords[0][i], 0.0f, 0.0f, 1.0f, 1.0f);
    }
    for (int i = 0; i < 4; i++) {
        setQuadTexCoords(particleTexCoords[0][i + 4], 0.0f, 0.0f, 1.0f, 1.0f);
    }
    for (int i = 0; i < 4; i++) {
        setQuadTexCoords(particleTexCoords[0][i + 8], 0.0f, 0.0f, 1.0f, 1.0f);
    }
    for (int i = 0; i < 4; i++) {
        setQuadTexCoords(particleTexCoords[0][i + 12], 0.0f, 0.0f, 1.0f, 1.0f);
    }
    f32 half = 0.5f;
    for (int i = 0; i < 16; i += 4) {
        setQuadTexCoords(particleTexCoords[1][i], 0.0f, 0.0f, half, half);
        setQuadTexCoords(particleTexCoords[1][i + 1], half, 0.0f, 1.0f, half);
        setQuadTexCoords(particleTexCoords[1][i + 2], half, half, 1.0f, 1.0f);
    }
    f32 top = 0.0f;
    int index = 0;
    for (int row = 0; row < 4; row++) {
        f32 left = 0.0f;
        for (int column = 0; column < 4; column++) {
            f32 right = 0.25f + left;
            f32 bottom = 0.25f + top;
            setQuadTexCoords(particleTexCoords[2][index], left, top, right, bottom);
            index++;
            left += 0.25f;
        }
        top += 0.25f;
    }
    for (u32 layout = 0; layout < 3; layout++) {
        for (index = 0; index < 16; index++) {
            f32 left = particleTexCoords[layout][index][0].x;
            f32 top = particleTexCoords[layout][index][0].y;
            f32 right = particleTexCoords[layout][index][2].x;
            f32 bottom = particleTexCoords[layout][index][2].y;
            setQuadTexCoords(particleTexCoords[layout][index + 16], right, top, left, bottom);
        }
    }
}

extern "C" void particleCellCreateFreelist(u32 count) {
    particleTexCoordsInit();
    particleTablesInit();
    sFreelistSlot* found = findFreeSlot();
    void* list = found;
    if (found) {
        list = freelistCreate(found, 0x1958, count, 1, "TerrainParticlePatch", 4);
    }
    sTerrainParticlePatchFreelist = (u32)list;
}

extern "C" void particleCellDestroyFreelist() {
    if (sTerrainParticlePatchFreelist) {
        freelistDestroy((void*)sTerrainParticlePatchFreelist, 1);
        sTerrainParticlePatchFreelist = 0;
    }
}

extern "C" void particleSetViewRange(f32 value) {
    gParticleViewRange = value;
}

extern "C" void particleSetAlphaDistance(f32 value) {
    gParticleAlphaDistance = value;
}

extern "C" int particleCellGetFreelistCount() {
    if (sTerrainParticlePatchFreelist) {
        return ((int*)sTerrainParticlePatchFreelist)[10];
    }
    return 0;
}

extern "C" void* particleCellAlloc(u32) {
    return freelistTake((void*)sTerrainParticlePatchFreelist, 0);
}

extern "C" void particleCellFree(void* object) {
    freelistRelease((cFreelist*)sTerrainParticlePatchFreelist, object);
}

// static initialiser: two copies of the z axis, then the terrain
// particle object registered for destruction
sVector4 gParticleViewPlane = gAxisZ;
sVector4 gParticleFadePlane = gAxisZ;
cTerrainParticleAnimation gTerrainParticleAnimation;
f32 gParticleSineSumBuffer[400];
sVec2 particleTexCoords[3][32][4] __attribute__((aligned(32)));   // GXSetArray's texture coordinates, which the GPU fetches; 32-byte aligned
