// Sprite objects (sSprite): the freelist they come from, their list, the texture layers and the draw state caches.
#include "game/sprite_unit_calls.h"
#include "game/engine_unit_calls.h"
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/skinning_calls.h"
#include "game/cGameFile.h"
#include "game/cLog.h"
#include "game/sprite_calls.h"
#include "game/net/libc.h"
#include "game/sSpriteMaterial.h"
#include "game/sTexture.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "revolution/GX.h"
#include "game/texture_layer_calls.h"
#include "game/kuju_ps.h"
#include "game/scalar_ops.h"
#include "game/sSprite.h"
#include "game/cAnimatedModel.h"
#include "game/sHeapArena.h"
#include "game/textureLayer.h"

extern "C" {
int stricmp(const char*, const char*);
int strnicmp(const char*, const char*, int);
}

extern cLog* gActiveLog;              // active log

extern void* gDefaultTexture;                      // the default texture (name at +4)
extern u8 gAlphaLevel;
extern u8 gColourUpdateEnabled;
extern volatile s32 gFogMode;               // fog mode last set; volatile: spriteBind reads it again before each call
extern cViewer* gCurrentView;              // the view being drawn
extern sU8Color kColourByteBlack;           // the clear colour
extern sU8Color gCurrentFogColour;           // the fog colour
extern u32 gMaterialColour;                        // the material colour
extern GXColor gAmbientColour;                    // the ambient colour
extern u8 gModelLodLevel;                         // the LOD level of the model being drawn (cModelInstance)
extern f32 gModelLodDistance;                        // its distance
extern f32 gModelLodLevelDistance;                        // the distance of its LOD level
extern sTexture* gAlphaDistFadeRampTexture;                  // the texture "AlphaDistFadeRamp" (drawState)
extern sTexture* gAlphaDistChopTexture;                  // the texture "AlphaDistChop" (drawState)
extern sTexture* gBoundTextures[8];               // the texture current in each of the 8 texture slots
extern const u8 kTevColour2Red;                   // the red, green and blue of TEV colour 2 (three single bytes, defined at the end)
extern const u8 kTevColour2Green;
extern const u8 kTevColour2Blue;

u32 sBoundDrawStateFlags = -1;
u8 gTevColour2AlphaLimit = 0xDC;
u8 sTevColour2Alpha = 0xFF;
f32 gBumpSpecularFadeFactor = 0.35f;
u8 sBumpSpecularFadeEnabled = 1;
u16 gSpriteFlagMask = 0xFFFF;

cFreelist* sSpriteFreelist;                        // the sprite freelist
sSprite* sSpriteList;                          // all sprites
sSprite* sBoundSprite;                          // the sprite whose state is set in GX
sSpriteHook sSpriteBindHook;
void* gDrawStateTexture;
u8 gDrawStateKColor;
u32 gDrawStateFlags;  // the sprite flags
u32 gTevColourScale;
u8 sTevAlphaLevelActive;
u8 sTevStagesBuiltColourOff;
u8 sTevStagesColourDependent;
u8 sTevAlphaStageUsed;
u32 gRenderTargetTexture;
u32 sBoundSpriteLights;
u8 gSingleStageMode;
u8* sBucketBuffer;
u8* sBucketBufferEnd;
u8* sBucketBufferNext;
u8 gBucketSetInUse;

void spriteResetDrawState() {
    sBoundSprite = 0;
    sBoundDrawStateFlags = -1;
    gDrawStateKColor = 0;
    gDrawStateTexture = 0;
    tevInvalidateColour2Alpha();
}

void spriteUnbind() {
    sBoundSprite = 0;
}

sSprite* spriteLayerConstruct(sSpriteLayer* layer) {
    spriteLayerReset(layer);
    return (sSprite*)layer;
}

void spriteLayerReset(sSpriteLayer* layer) {
    layer->mpTexture = 0;
    layer->mWrapMode = 0;
    layer->mClampMode = 0;
    layer->mFilterMode = 0;
    layer->mFlags = 0;
    layer->mTexMtx = 30;
    layer->mTevStage = 0;
    layer->mTexCoord = 0;
    layer->mTexMap = 0;
}

void freelistLogFull(cFreelist* freelist) {
    cLog* log = gActiveLog;
    if (log) {
        log->printLevel(1, "**ERROR**: Freelist '%s' full!\n", freelist->mpName);
        log->print("Freelist '%s' full!\n", freelist->mpName);
    }
}

int spriteCreateFreelist(u32 count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, 0x4C, count, 0, "Material List", 10);
    }
    sSpriteFreelist = freelist;
    freelistSetFullCallback(freelist, freelistLogFull);
    if (sSpriteFreelist) {
        return 1;
    }
    sSpriteList = 0;
    spriteResetDrawState();
    return 0;
}

void spriteDelete(sSprite* sprite) {
    spriteDestruct(sprite, 1);
}

void spriteDestroyFreelist() {
    if (sSpriteFreelist) {
        freelistForEach(sSpriteFreelist, (cFreelistVisitor)spriteDelete, 0);
        freelistDestroy(sSpriteFreelist, 1);
        sSpriteFreelist = 0;
    }
    sSpriteList = 0;
    spriteResetDrawState();
}

void* spriteFreelistTake(unsigned long) {
    return freelistTake(sSpriteFreelist, 0);
}

void spriteFreelistRelease(void* sprite) {
    freelistRelease(sSpriteFreelist, sprite);
}

u16 spriteToIndex(void* sprite) {
    cFreelist* freelist = sSpriteFreelist;
    return ((u8*)sprite - freelist->mpElements) / freelist->mElementSize;
}

void* spriteFromIndex(u32 index) {
    return sSpriteFreelist->mpElements + sSpriteFreelist->mElementSize * index;
}

void* textureFindByNameOrDefault(const char* name) {
    void* texture = textureFindByName(name);
    if (texture == 0) {
        stricmp(name, (const char*)gDefaultTexture + 4);
        texture = gDefaultTexture;
    }
    return texture;
}

void spriteListPushFront(sSprite* sprite) {
    sprite->mpNext = sSpriteList;
    sSpriteList = sprite;
}

void spriteListRemove(sSprite* sprite) {
    sSprite* other = sSpriteList;
    if (other == sprite) {
        sSpriteList = sprite->mpNext;
        return;
    }
    while (other) {
        if (other->mpNext == sprite) {
            other->mpNext = sprite->mpNext;
            other = 0;
        } else {
            other = other->mpNext;
        }
    }
}

void spriteResetState(sSprite* sprite) {
    sprite->mFlags = 0;
    spriteSetColour(sprite, (const sU8Color*)gProbeColour);
    spriteSetColour2(sprite, (const sU8Color*)gProbeColour);
    sprite->mTextureCount = 0;
    sprite->mCullMode = 2;
    sprite->mNumTexGens = 0;
    sprite->mNumTevStages = 0;
    sprite->mNumIndStages = 0;
    sprite->mBlendStyle = 1;
    sprite->mPacked = 0;
    sprite->mEnvMapTexMtx = 0;
    sprite->mBlendAmount = 0;
    spriteSetCullMode(sprite, 1);
    spriteSetPackedBlendMode(sprite, 1, 4, 5, 0);
    spriteSetBlend(sprite, 0);
    for (u32 i = 0; i < 4; i++) {
        spriteLayerReset(&sprite->mLayers[i]);
    }
}

sSprite* spriteConstruct(sSprite* sprite) {
    sprite->mpNext = 0;
    sSpriteLayer* layer = sprite->mLayers;
    do {
        spriteLayerConstruct(layer);
        layer++;
    } while (layer < sprite->mLayers + 4);
    spriteResetState(sprite);
    return sprite;
}

void spriteSetColour(sSprite* sprite, const sU8Color* colour) {
    sprite->mColour = *colour;
    if (*(u32*)&sprite->mColour == *(u32*)gProbeColour) {
        sprite->mFlags &= ~0x100;
    } else {
        sprite->mFlags |= 0x100;
    }
}

void spriteSetColour2(sSprite* sprite, const sU8Color* colour) {
    sprite->mColour2 = *colour;
    if (colour->r == colour->g && colour->g == colour->b) {
        sprite->mFlags &= ~0x200;
    } else {
        sprite->mFlags |= 0x200;
    }
}

// the flag words hold the layers' wrap modes in bits 10..13; bits 14..16 of the first go to mRingBWorkEvent (spriteUpdateLayerState's blend style)
void spriteApplyTextureRequest(sSprite* sprite, const sSpriteTextureRequest* request, int blend) {
    spriteResetState(sprite);
    if (request->mName[0]) {
        spriteSetLayerTexture(sprite, textureFindByNameOrDefault(request->mName), 0);
        sprite->mLayers[0].mWrapMode = (request->mFlagsA >> 10) & 0xF;
    }
    sprite->mBlendStyle = (request->mFlagsA >> 14) & 7;
    if (request->mName2[0]) {
        spriteSetLayerTexture(sprite, textureFindByNameOrDefault(request->mName2), 1);
        sprite->mLayers[1].mWrapMode = (request->mFlagsB >> 10) & 0xF;
    }
    sprite->mBlendStyle = sprite->mBlendStyle ? sprite->mBlendStyle : 1;
    spriteSetBlend(sprite, blend);
    spriteUpdateLayerState(sprite);
}

void* spriteInitFromTextureRequest(void* memory, const sSpriteTextureRequest* request, int blend) {
    sSpriteLayer* layer;
    layer = ((sSprite*)memory)->mLayers;
    do {
        spriteLayerConstruct(layer);
        layer++;
    } while (layer < ((sSprite*)memory)->mLayers + 4);
    sSprite temp;
    spriteConstruct(&temp);
    spriteDestruct(&temp, -1);
    spriteApplyTextureRequest((sSprite*)memory, request, blend);
    spriteListPushFront((sSprite*)memory);
    return memory;
}

void spriteInitFromMaterial(sSprite* sprite, void* data) {
    const sSpriteMaterial* material = (const sSpriteMaterial*)data;
    u32 i;
    spriteResetState(sprite);
    sprite->mFlags |= 2;
    for (i = 0; i < 4; i++) {
        if (material->mNames[i][0]) {
            spriteSetLayerTexture(sprite, textureFindByNameOrDefault(material->mNames[i]), i);
        }
    }
    for (i = 0; i < material->mCommandCount; i++) {
        switch (material->mCommands[i].mCommand) {
        case 0:
            break;
        case 1:
            sprite->mLayers[material->mCommands[i].mArgument >> 8].mWrapMode = material->mCommands[i].mArgument;
            break;
        case 2:
            sprite->mBlendStyle = material->mCommands[i].mArgument;
            break;
        case 3:
            spriteSetBlend(sprite, material->mCommands[i].mArgument);
            break;
        case 4:
            switch (material->mCommands[i].mArgument) {
            case 0:
            default:
                spriteSetCullMode(sprite, 0);
                break;
            case 2:
                spriteSetCullMode(sprite, 2);
                break;
            case 1:
                spriteSetCullMode(sprite, 1);
                break;
            }
            break;
        case 5: {
            int argument = material->mCommands[i].mArgument;
            int layer = argument >> 8;
            if (argument & 0xFF) {
                sprite->mLayers[layer].mFlags |= 2;
                sprite->mFlags |= 0x20;
            }
            break;
        }
        case 6: {
            u16 argument = material->mCommands[i].mArgument;
            if (argument != 0) {
                sprite->mFlags |= 8;
                if (argument == 1) {
                    sprite->mFlags &= ~2;
                }
            }
            break;
        }
        }
    }
    sprite->mBlendStyle = sprite->mBlendStyle ? sprite->mBlendStyle : 1;
    spriteSetColour(sprite, &material->mColour);
    spriteSetColour2(sprite, (const sU8Color*)gProbeColour);
    spriteUpdateLayerState(sprite);
    spriteEnableAlphaTestFromTexture(sprite);
}

void* spriteConstructFromMaterial(void* memory, void* texture) {
    sSpriteLayer* layer = ((sSprite*)memory)->mLayers;
    do {
        spriteLayerConstruct(layer);
        layer++;
    } while (layer < ((sSprite*)memory)->mLayers + 4);
    sSprite temp;
    spriteConstruct(&temp);
    spriteDestruct(&temp, -1);
    spriteInitFromMaterial((sSprite*)memory, texture);
    spriteListPushFront((sSprite*)memory);
    return memory;
}

void spriteCopy(sSprite* sprite, const sSprite* source) {
    spriteResetState(sprite);
    sprite->mFlags = source->mFlags;
    spriteSetCullMode(sprite, spriteGetCullModeCode(source));
    const sSprite* from = source;
    for (u32 i = 0; i < 4; i++) {
        sprite->mLayers[i] = source->mLayers[i];
        spriteSetLayerTexture(sprite, from->mLayers[i].mpTexture, i);
    }
    sprite->mBlendStyle = source->mBlendStyle;
    spriteSetColour(sprite, &source->mColour);
    spriteSetColour2(sprite, &source->mColour2);
    spriteSetBlend(sprite, source->mBlend);
    sprite->mEnvMapTexMtx = source->mEnvMapTexMtx;
    sprite->mBlendAmount = 0;
    spriteUpdateLayerState(sprite);
}

void* spriteConstructCopy(void* memory, const sSprite* source) {
    sSpriteLayer* layer = ((sSprite*)memory)->mLayers;
    do {
        spriteLayerConstruct(layer);
        layer++;
    } while (layer < ((sSprite*)memory)->mLayers + 4);
    sSprite temp;
    spriteConstruct(&temp);
    spriteDestruct(&temp, -1);
    spriteCopy((sSprite*)memory, source);
    spriteListPushFront((sSprite*)memory);
    return memory;
}

void spriteInitFromTexture(sSprite* sprite, sTexture* texture) {
    spriteResetState(sprite);
    spriteSetLayerTexture(sprite, texture, 0);
    spriteUpdateLayerState(sprite);
}

void* spriteConstructFromTexture(void* memory, void* texture) {
    sSpriteLayer* layer = ((sSprite*)memory)->mLayers;
    do {
        spriteLayerConstruct(layer);
        layer++;
    } while (layer < ((sSprite*)memory)->mLayers + 4);
    sSprite temp;
    spriteConstruct(&temp);
    spriteDestruct(&temp, -1);
    spriteInitFromTexture((sSprite*)memory, (sTexture*)texture);
    spriteListPushFront((sSprite*)memory);
    return memory;
}

sSprite* spriteDestruct(sSprite* sprite, int flags) {
    if (sprite) {
        spriteListRemove(sprite);
        if (flags > 0) {
            spriteFreelistRelease(sprite);
        }
    }
    return sprite;
}

// the sprite's flags under the draw mask, read through a reference
static inline u16 maskedFlagsRef(const u16& flags) {
    return flags & gSpriteFlagMask;
}

// the masked flags read through a reference, so mFlags is read again for the or
void spriteEnableAlphaTestFromTexture(sSprite* sprite) {
    u8* texture = (u8*)sprite->mLayers[0].mpTexture;
    if (texture == 0) {
        return;
    }
    u16 flags = *(u16*)(texture + 0x2A);
    if ((flags & 0xC00) == 0) {
        return;
    }
    if ((flags & 0x400) == 0) {
        return;
    }
    if (maskedFlagsRef(sprite->mFlags) & 0x10) {
        return;
    }
    sprite->mFlags |= 4;
}

void spriteSetLateZFromTexture(sSprite* sprite) {
    u8* texture = (u8*)sprite->mLayers[0].mpTexture;
    if (texture == 0) {
        return;
    }
    if ((*(u16*)(texture + 0x2A) & 0xC00) == 0) {
        return;
    }
    sprite->mFlags |= 0x80;
}

// a layer's texture through an untyped sprite pointer
static inline sTexture* spriteLayerTexture(const void* sprite, u32 i) {
    return (sTexture*)((const sSprite*)sprite)->mLayers[i].mpTexture;
}

// b is const
int spriteIsDrawEqual(sSprite* a, const sSprite* b) {
    if (*(u32*)&b->mColour != *(u32*)&a->mColour) {
        return 0;
    }
    if (*(u32*)&b->mColour2 != *(u32*)&a->mColour2) {
        return 0;
    }
    int blend = a->mBlend;
    if (blend != b->mBlend) {
        return 0;
    }
    if (a->mTextureCount != b->mTextureCount) {
        return 0;
    }
    if (spriteGetCullModeCode(a) != spriteGetCullModeCode(b)) {
        return 0;
    }
    if (a->mBlendStyle != b->mBlendStyle) {
        return 0;
    }
    for (u32 i = 0; i < 4; i++) {
        if (a->mLayers[i].mWrapMode != b->mLayers[i].mWrapMode) {
            return 0;
        }
        if (a->mLayers[i].mClampMode != b->mLayers[i].mClampMode) {
            return 0;
        }
        if (a->mLayers[i].mFilterMode != b->mLayers[i].mFilterMode) {
            return 0;
        }
        if (a->mLayers[i].mFlags != b->mLayers[i].mFlags) {
            return 0;
        }
        if (a->mLayers[i].mTexMtx != b->mLayers[i].mTexMtx) {
            return 0;
        }
        sTexture* ta = spriteLayerTexture(a, i);
        sTexture* tb = spriteLayerTexture(b, i);
        if (ta != tb) {
            if (ta && tb) {
                if (strnicmp(ta->mName, tb->mName, 0x20) != 0) {
                    return 0;
                }
            } else {
                return 0;
            }
        }
    }
    return (a->mFlags & gSpriteFlagMask) == (b->mFlags & gSpriteFlagMask);
}

sSprite* spriteFindDrawEqual(sSprite* sprite) {
    for (sSprite* other = sSpriteList; other; other = other->mpNext) {
        if (other != sprite && spriteIsDrawEqual(other, sprite)) {
            return other;
        }
    }
    return 0;
}

sSprite* spriteFindByTextureRequest(const sSpriteTextureRequest* request, int blend) {
    sSprite temp;
    spriteConstructFromTexture(&temp, 0);
    spriteApplyTextureRequest(&temp, request, blend);
    sSprite* found = spriteFindDrawEqual(&temp);
    spriteDestruct(&temp, -1);
    return found;
}

sSprite* spriteFindByMaterial(void* texture) {
    sSprite temp;
    spriteConstructFromTexture(&temp, 0);
    spriteInitFromMaterial(&temp, texture);
    sSprite* found = spriteFindDrawEqual(&temp);
    spriteDestruct(&temp, -1);
    return found;
}

void* spriteFindByTexture(void* texture) {
    for (sSprite* sprite = sSpriteList; sprite; sprite = sprite->mpNext) {
        for (int i = 0; i < 4; i++) {
            if (sprite->mLayers[i].mpTexture == texture) {
                return sprite;
            }
        }
    }
    return 0;
}

static inline int blendOf(const sSprite* sprite) {
    return sprite->mBlend;
}

int spriteUpdateLayerState(sSprite* sprite) {
    sTexture* texture;
    if (blendOf(sprite) == 0x18) {
        sprite->mLayers[1].mWrapMode = 5;
        sprite->mLayers[1].mClampMode = 0;
        sprite->mLayers[2].mWrapMode = 5;
        sprite->mLayers[2].mClampMode = 0;
        sprite->mFlags |= 0x40;
        spriteSetColour2(sprite, &sprite->mColour);
        spriteSetColour(sprite, (const sU8Color*)gProbeColour);
        sprite->mFlags |= 0x400;
    }
    switch (blendOf(sprite)) {
    case 3:
    case 0x12:
    case 0x18:
        sprite->mFlags |= 0x800;
        break;
    }
    spriteSetPackedBlendMode(sprite, 1, 4, 5, 0);
    sprite->mTextureCount = 0;
    for (u32 i = 0; i < 4; i++) {
        sprite->mLayers[i].mClampMode = 0;
        if (sprite->mLayers[i].mpTexture) {
            sprite->mTextureCount++;
        }
        sprite->mLayers[i].mTexMtx = 30 + i * 3;
    }
    const sSprite* reader = sprite;
    for (u32 i = 0; i < 4; i++) {
        texture = (sTexture*)reader->mLayers[i].mpTexture;
        u8 wrap = reader->mLayers[i].mWrapMode;
        int clampS = (wrap & 1) ^ 1;
        int clampT = ((wrap >> 2) & 1) ^ 1;
        if (texture && (texture->mFlags & 0x2000)) {
            if (clampS || clampT) {
                clampS = 0;
                clampT = 0;
            }
        }
        sprite->mLayers[i].mClampMode = (u8)clampS | ((u8)clampT << 4);
    }
    switch (sprite->mBlendStyle) {
    case 0:
    case 1:
    default:
        spriteSetPackedBlendMode(sprite, 1, 4, 5, 0);
        sprite->mFlags &= ~1;
        break;
    case 2:
        spriteSetPackedBlendMode(sprite, 1, 4, 1, 0);
        sprite->mFlags |= 1;
        break;
    case 3:
        spriteSetPackedBlendMode(sprite, 3, 4, 1, 0);
        sprite->mFlags |= 1;
        break;
    case 4:
        spriteSetPackedBlendMode(sprite, 1, 4, 5, 0);
        sprite->mFlags &= ~1;
        break;
    case 5:
        spriteSetPackedBlendMode(sprite, 1, 5, 4, 0);
        sprite->mFlags &= ~1;
        break;
    case 6:
        spriteSetPackedBlendMode(sprite, 1, 1, 4, 0);
        sprite->mFlags &= ~1;
        break;
    case 7:
        spriteSetPackedBlendMode(sprite, 1, 0, 1, 3);
        sprite->mFlags &= ~1;
        break;
    }
    sprite->mEnvMapTexMtx = 0;
    u16 flags = sprite->mFlags & gSpriteFlagMask;
    if (flags & 0x20) {
        for (u32 i = 0; i < 4; i++) {
            if (sprite->mLayers[i].mFlags & 2) {
                sprite->mEnvMapTexMtx = sprite->mLayers[i].mTexMtx;
                break;
            }
        }
    }
    if (blendOf(sprite) == 3) {
        sprite->mFlags |= 0x18;
    }
    spriteSetLateZFromTexture(sprite);
    return 1;
}

void spriteSetKind(sSprite* sprite, int index, int value) {
    if (index >= 2) {
        return;
    }
    if (index < 0) {
        return;
    }
    sprite->mBlendStyle = value;
    spriteUpdateLayerState(sprite);
}

void spriteSetLayerWrap(sSprite* sprite, int index, int value) {
    if (index >= 2) {
        return;
    }
    if (index < 0) {
        return;
    }
    sprite->mLayers[index].mWrapMode = value;
    spriteUpdateLayerState(sprite);
}

void spriteSetPackedBlendMode(sSprite* sprite, u32 a, u32 b, u32 c, u32 d) {
    sprite->mPacked = (u16)a | ((u16)b << 2) | ((u16)c << 5) | ((u16)d << 8);
}

void spriteSetCullMode(sSprite* sprite, int mode) {
    switch (mode) {
    case 0:
        sprite->mCullMode = 0;
        break;
    case 2:
        sprite->mCullMode = 1;
        break;
    default:
        sprite->mCullMode = 2;
        break;
    }
}

int spriteGetCullModeCode(const sSprite* sprite) {
    int mode = sprite->mCullMode;
    if (mode == 0) {
        return 0;
    }
    int result = 1;
    if (mode == 1) {
        result = 2;
    }
    return result;
}

void spriteSetLayerTexture(sSprite* sprite, void* texture, int layer) {
    sprite->mLayers[layer].mpTexture = texture;
}

void spriteSetBlend(sSprite* sprite, int mode) {
    switch (mode) {
    case 5:
    case 6:
    case 7:
    case 8:
    case 12:
    case 13:
    case 14:
        mode = 0x10;
        break;
    case 0:
    case 1:
    case 9:
    case 11:
        mode = 4;
        break;
    case 2:
    case 19:
        mode = 0x12;
        break;
    case 10:
        mode = 3;
        break;
    }
    sprite->mBlend = mode;
}

static inline u32 asWord(const sU8Color& colour) {
    return *(const u32*)&colour;
}

// A TEV colour register as GXSetTevColorS10's four halves (the u8 colour form is marked 0x12345678),
// alpha gAlphaLevel - 255. The key is red over the green / blue / alpha half, written out for the compare and the store.
#define TEV_S10_GBA(g, b, a) ((u64)(u16)(a) | ((u64)(b) << 16) | ((u64)(g) << 32))
static inline void setTevColorS10Key(u32 id, u8 r, u64 gba) {
    if ((((u64)r << 48) | gba) != gGraphicsState.mTevColor[id].mColorS10) {
        gGraphicsState.mTevColor[id].mColorS10 = ((u64)r << 48) | gba;
        gGraphicsState.mTevColor[id].mColor = 0x12345678;
        GXSetTevColorS10((GXTevRegID)id, *(GXColorS10*)&gGraphicsState.mTevColor[id].mColorS10);
    }
}

static inline void setTevColorS10(u32 id, u8 r, u8 g, u8 b) {
    s16 alpha = gAlphaLevel - 255;
    setTevColorS10Key(id, r, TEV_S10_GBA(g, b, alpha));
}

// What spriteBind and spriteBindWithTevColour3 do after the hook: makes the sprite the current draw state
static inline void bindSprite(sSprite* sprite, bool refresh) {
    if (spriteUpdateTevAlphaLevel(sprite) != 0 || sBoundSprite != sprite || (sTevStagesColourDependent != 0 && sTevStagesBuiltColourOff == gColourUpdateEnabled) ||
        sBoundDrawStateFlags != gDrawStateFlags) {
        sBoundSprite = sprite;
        sBoundDrawStateFlags = gDrawStateFlags;
        u16 blend = sprite->mPacked;
        if (gGraphicsState.mBlendMode != blend) {
            gGraphicsState.mBlendMode = blend;
            GXSetBlendMode((GXBlendMode)(blend & 3), (GXBlendFactor)((blend >> 2) & 7), (GXBlendFactor)((blend >> 5) & 7), (GXLogicOp)((blend >> 8) & 0xF));
        }
        int cull = sprite->mCullMode;
        if (gCurrentView->mbMirroredAtWater == 1) {
            if (cull == 1) {
                cull = 2;
            } else if (cull == 2) {
                cull = 1;
            }
        }
        if (gGraphicsState.mCull != (u8)cull) {
            gGraphicsState.mCull = cull;
            GXSetCullMode((GXCullMode)cull);
        }
        int fog = gFogMode;
        if (fog != 0) {
            if (sprite->mFlags & 1) {
                sU8Color saved;
                saved = gCurrentFogColour;
                if (asWord(kColourByteBlack) != asWord(gCurrentFogColour)) {
                    gCurrentFogColour = kColourByteBlack;
                    drawStateSetFogMode(gFogMode);
                }
                if (asWord(saved) != asWord(gCurrentFogColour)) {
                    gCurrentFogColour = saved;
                    drawStateSetFogMode(-1);
                }
            } else if (fog != 1) {
                drawStateSetFogMode(1);
            }
        }
        if (sBoundDrawStateFlags & 4) {
            if (gGraphicsState.mZCompLoc != 0) {
                gGraphicsState.mZCompLoc = 0;
                GXSetZCompLoc(0);
            }
        } else if (gCurrentView->mbMirroredAtWater == 1) {
            if (gGraphicsState.mZCompLoc != 0) {
                gGraphicsState.mZCompLoc = 0;
                GXSetZCompLoc(0);
            }
        } else {
            u16 flags = sprite->mFlags & gSpriteFlagMask;
            u32 afterTexture = !(flags & 0x80);
            if (gGraphicsState.mZCompLoc != afterTexture) {
                gGraphicsState.mZCompLoc = afterTexture;
                GXSetZCompLoc(afterTexture);
            }
        }
        sTexture* texture;
        u32 count = gSingleStageMode ? 1 : sprite->mTextureCount;
        for (u32 i = 0; i < count; i++) {
            texture = (sTexture*)sprite->mLayers[i].mpTexture;
            if (texture && texture->mWrap != sprite->mLayers[i].mClampMode) {
                textureSetWrapModes(texture, sprite->mLayers[i].mClampMode);
            }
            if (gBoundTextures[i] != texture) {
                if (texture) {
                    textureBindToSlot(texture, i);
                } else {
                    gBoundTextures[i] = texture;
                }
            }
        }
        spriteSetTevStages(sprite);
    } else if (refresh && sTevAlphaLevelActive != 0 && sTevAlphaStageUsed == 0) {
        spriteApplyAlphaCompare(sprite);
    }
}

// returns its number of textures
int spriteBind(sSprite* sprite) {
    if (sSpriteBindHook) {
        return sSpriteBindHook(sprite);
    }
    bindSprite(sprite, true);
    return sprite->mTextureCount;
}

// the light mask kept to 16 bits in the channel words
int spriteBindWithLights(sSprite* sprite, u32 lights) {
    u32 masked = sprite->mFlags & gSpriteFlagMask;
    u8 lit = (masked >> 1) & 1;
    if (lights == 0) {
        lit = 0;
    }
    u16 flags = masked;
    u16 vertexMaterial = 0;
    if (masked & 8) {
        vertexMaterial = 1;
    }
    if (masked & 0x40) {
        if (lights <= 3) {
            lit = 0;
            lights = 0;
        } else {
            lights &= ~3;
        }
        if (sBoundSprite == sprite && (sBoundSpriteLights & ~3) != (lights & ~3)) {
            spriteResetDrawState();
        }
    }
    sBoundSpriteLights = lights;
    u32 litBits = lit | ((lights & 0xFFFF) << 3);
    u16 colour = litBits | (vertexMaterial << 2) | 0x6000;
    if (colour != gGraphicsState.mChan[0].mCtrl) {
        gGraphicsState.mChan[0].mCtrl = colour;
        GXSetChanCtrl(GX_COLOR0, lit, GX_SRC_REG, (GXColorSrc)vertexMaterial, (GXLightID)lights, GX_DF_CLAMP, GX_AF_SPOT);
    }
    u16 alpha = ((lights & 0xFFFF) << 3) | (vertexMaterial << 2) | 0xA000;
    if (alpha != gGraphicsState.mChan[2].mCtrl) {
        gGraphicsState.mChan[2].mCtrl = alpha;
        GXSetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, (GXColorSrc)vertexMaterial, (GXLightID)lights, GX_DF_CLAMP, GX_AF_NONE);
    }
    u32 material = gMaterialColour;
    if (gGraphicsState.mChan[0].mMaterial != material || gGraphicsState.mChan[2].mMaterial != material) {
        gGraphicsState.mChan[0].mMaterial = material;
        gGraphicsState.mChan[2].mMaterial = material;
        GXSetChanMatColor(GX_COLOR0A0, *(GXColor*)&material);
    }
    if (flags & 0x800) {
        u32 kcolour = gMaterialColour;
        if (kcolour != gGraphicsState.mTevKColor[0]) {
            gGraphicsState.mTevKColor[0] = kcolour;
            GXSetTevKColor(GX_KCOLOR0, *(GXColor*)&kcolour);
        }
    }
    if ((flags & 0x400) == 0) {
        setTevColorS10(3, 0, 0, 0);
    }
    return spriteBind(sprite);
}

// as spriteBind, with TEV colour 3 set first
int spriteBindWithTevColour3(sSprite* sprite) {
    if (sSpriteBindHook) {
        return sSpriteBindHook(sprite);
    }
    u16 flags = sprite->mFlags & gSpriteFlagMask;
    if ((flags & 0x400) == 0) {
        setTevColorS10(3, 0, 0, 0);
    }
    bindSprite(sprite, false);
    return sprite->mTextureCount;
}

static inline void setNumChans(u8 count) {
    if (gGraphicsState.mNumChans != count) {
        gGraphicsState.mNumChans = count;
        GXSetNumChans(count);
    }
}

static inline void setNumTexGens(u8 count) {
    if (gGraphicsState.mNumTexGens != count) {
        gGraphicsState.mNumTexGens = count;
        GXSetNumTexGens(count);
    }
}

static inline void setNumTevStages(u8 count) {
    if (gGraphicsState.mNumTevStages != count) {
        gGraphicsState.mNumTevStages = count;
        GXSetNumTevStages(count);
    }
}

static inline void setNumIndStages(u8 count) {
    if (gGraphicsState.mNumIndStages != count) {
        gGraphicsState.mNumIndStages = count;
        GXSetNumIndStages(count);
    }
}

static inline void setTevDirect(u32 stage) {
    if (!(gGraphicsState.mDirectMask & (1 << stage))) {
        GXSetTevDirect((GXTevStageID)stage);
        gGraphicsState.mDirectMask |= 1 << stage;
    }
}

static inline void setTevSwapMode(u32 stage, s32 ras, s32 tex) {
    sSwapModeCache& mode = gGraphicsState.mSwapMode[stage];
    if (mode.mRas != ras || mode.mTex != tex) {
        mode.mRas = ras;
        mode.mTex = tex;
        GXSetTevSwapMode((GXTevStageID)stage, (GXTevSwapSel)ras, (GXTevSwapSel)tex);
    }
}

static inline void setTevOrder(u32 stage, u32 texCoord, u32 texMap, u32 colour) {
    u32 packed = texCoord | (texMap << 8) | (colour << 17);
    if (gGraphicsState.mStage[stage].mTevOrder != packed) {
        gGraphicsState.mStage[stage].mTevOrder = packed;
        GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap, (GXChannelID)colour);
    }
}

static inline void setTexCoordGen(u32 id, u32 type, u32 source, u32 matrix, u32 normalize, u32 postMatrix) {
    u32 packed = type | (source << 4) | (matrix << 9) | (normalize << 17) | (postMatrix << 18);
    if (gGraphicsState.mTexCoordGen[id] != packed) {
        gGraphicsState.mTexCoordGen[id] = packed;
        GXSetTexCoordGen2((GXTexCoordID)id, (GXTexGenType)type, (GXTexGenSrc)source, matrix, normalize, postMatrix);
    }
}

static inline void setTevColorIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevColorIn != packed) {
        gGraphicsState.mStage[stage].mTevColorIn = packed;
        GXSetTevColorIn((GXTevStageID)stage, (GXTevColorArg)a, (GXTevColorArg)b, (GXTevColorArg)c, (GXTevColorArg)d);
    }
}

static inline void setTevAlphaIn(u32 stage, u32 a, u32 b, u32 c, u32 d) {
    u32 packed = (d << 24) | (c << 16) | (b << 8) | a;
    if (gGraphicsState.mStage[stage].mTevAlphaIn != packed) {
        gGraphicsState.mStage[stage].mTevAlphaIn = packed;
        GXSetTevAlphaIn((GXTevStageID)stage, (GXTevAlphaArg)a, (GXTevAlphaArg)b, (GXTevAlphaArg)c, (GXTevAlphaArg)d);
    }
}

static inline void setTevColorOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | ((u16)scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevColorOp != packed) {
        gGraphicsState.mStage[stage].mTevColorOp = packed;
        GXSetTevColorOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

static inline void setTevAlphaOp(u32 stage, u32 op, u32 bias, u32 scale, u32 clamp, u32 outReg) {
    u16 packed = op | (bias << 4) | (scale << 6) | (clamp << 9) | (outReg << 10);
    if (gGraphicsState.mStage[stage].mTevAlphaOp != packed) {
        gGraphicsState.mStage[stage].mTevAlphaOp = packed;
        GXSetTevAlphaOp((GXTevStageID)stage, (GXTevOp)op, (GXTevBias)bias, (GXTevScale)scale, clamp, (GXTevRegID)outReg);
    }
}

// binds the texture to the map unless the cache says it is there already
static inline void setTexture(int slot, sTexture* texture) {
    if (gBoundTextures[slot] != texture) {
        if (texture) {
            textureBindToSlot(texture, slot);
        } else {
            gBoundTextures[slot] = texture;
        }
    }
}

static inline u16 activeFlags(const sSprite* sprite) {
    return sprite->mFlags & gSpriteFlagMask;
}

// one texture stage: the texture times the vertex colour
static inline void setSingleStage(sSprite* sprite, u32 scale, u8 flag4Set, u32& alpha) {
    sprite->mNumTexGens = 1;
    sprite->mNumTevStages = 1;
    setTevOrder(0, 0, 0, 4);
    setTexCoordGen(0, 1, 4, 0x3C, 0, 0x7D);
    setTevColorIn(0, 0xF, 8, 0xA, 0xF);
    setTevColorOp(0, 0, 0, scale, 1, 0);
    if (flag4Set != 0 || (activeFlags(sprite) & 0x10)) {
        alpha = 1;
        setTevAlphaIn(0, 4, 2, 4, 3);
        setTevAlphaOp(0, 0xE, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(0, 7, 4, 5, 3);
        setTevAlphaOp(0, 0, 0, 0, 1, 0);
    }
}

// gSingleStageMode forces mode 1
void spriteSetTevStages(sSprite* sprite) {
    u32 mode;
    bool cbb2Clear;
    u8 flag4Set;                                // sTevAlphaLevelActive, set from the sprite's flags & 4
    u32 scale;                                  // gTevColourScale: the TEV colour scale
    u32 alpha;                                  // 1 when a stage's alpha op is 0xE
    mode = gSingleStageMode ? 1 : sprite->mBlend;
    alpha = 0;
    sTevStagesColourDependent = 0;
    flag4Set = sTevAlphaLevelActive;
    sTevStagesBuiltColourOff = 0;
    cbb2Clear = gColourUpdateEnabled == 0;
    sprite->mNumIndStages = 0;
    setNumChans(1);
    setTevSwapMode(1, 0, 0);
    scale = gTevColourScale;
    switch (mode) {
    case 1:
        setSingleStage(sprite, scale, flag4Set, alpha);
        break;
    case 30:
        if (flag4Set != 0) {
            sprite->mNumTexGens = 1;
            sprite->mNumTevStages = 2;
            setTevOrder(0, 0, 0, 4);
            setTexCoordGen(0, 1, 4, 0x3C, 0, 0x7D);
            setTevOrder(1, 0xFF, 0xFF, 4);
            setTevColorIn(0, 0xF, 8, 0xA, 0xF);
            setTevColorOp(0, 0, 0, scale, 1, 0);
            alpha = 1;
            setTevAlphaIn(0, 4, 2, 4, 7);
            setTevAlphaOp(0, 0xE, 0, 0, 1, 0);
            setTevColorIn(1, 0xF, 0xF, 0xF, 0);
            setTevColorOp(1, 0, 0, 0, 1, 0);
            setTevAlphaIn(1, 7, 0, 5, 3);
            setTevAlphaOp(1, 0, 0, 0, 1, 0);
            break;
        }
        // fall through
    case 4:
        setSingleStage(sprite, scale, flag4Set, alpha);
        break;
    case 18:
        sprite->mNumTexGens = 1;
        sprite->mNumTevStages = 2;
        GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
        GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
        setTevOrder(0, 0, 0, 0xFF);
        setTevOrder(1, 0xFF, 0xFF, 4);
        setTexCoordGen(0, 1, 4, 0x3C, 0, 0x7D);
        setTevColorIn(0, 0xF, 8, 0xE, 0xF);
        setTevColorOp(0, 0, 0, 0, 1, 0);
        setTevAlphaIn(0, 7, 4, 6, 3);
        setTevAlphaOp(0, 0, 0, 0, 1, 0);
        sTevStagesColourDependent = 1;
        if (cbb2Clear) {
            sprite->mNumTevStages--;
            sTevStagesBuiltColourOff = 1;
            break;
        }
        setTevColorIn(1, 0xF, 0xA, 0, 0xF);
        setTevColorOp(1, 0, 0, scale, 1, 0);
        if (flag4Set == 0) {
            setTevAlphaOp(1, 0, 0, 0, 1, 0);
            setTevAlphaIn(1, 0, 7, 7, 7);
        } else {
            alpha = 1;
            setTevAlphaOp(1, 0xE, 0, 0, 1, 0);
            setTevAlphaIn(1, 0, 2, 0, 7);
        }
        break;
    case 3:
        spriteSetTevStagesBlend3(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 15:
        spriteSetTevStagesBlend15(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 23:
        spriteSetTevStagesBlend23(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 16:
        spriteSetTevStagesBlend16(sprite);
        break;
    case 20:
        spriteSetTevStagesBlend20(sprite);
        break;
    case 21:
        spriteSetTevStagesBlend21(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 17:
        spriteSetTevStagesBlend17(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 22:
        spriteSetTevStagesBlend22(sprite);
        break;
    case 27:
        alpha = spriteSetTevStagesBlend27(sprite);
        break;
    case 28:
        spriteSetTevStagesBlend28(sprite);
        break;
    case 24:
        spriteSetTevStagesBlend24(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 25:
        spriteSetTevStagesBlend25(sprite, flag4Set);
        alpha = flag4Set;
        break;
    case 29:
        sprite->mNumTexGens = 1;
        sprite->mNumTevStages = 1;
        GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_8_8);
        setTevOrder(0, 0, 0, 4);
        setTexCoordGen(0, 1, 4, 0x3C, 0, 0x7D);
        setTevColorIn(0, 0xF, 8, 0xA, 0xF);
        setTevColorOp(0, 0, 0, scale, 1, 0);
        if (flag4Set == 0 || gAlphaLevel != 0xFF) {
            setTevAlphaIn(0, 7, 6, 5, 3);
            setTevAlphaOp(0, 0, 0, 0, 1, 0);
        } else {
            alpha = 1;
            setTevAlphaIn(0, 6, 2, 6, 3);
            setTevAlphaOp(0, 0xE, 0, 0, 1, 0);
        }
        break;
    }
    u32 flags = gDrawStateFlags;
    if (*(volatile u32*)&gDrawStateFlags & 2) {
        if (cbb2Clear) {
            sTevStagesColourDependent = 1;
            sTevStagesBuiltColourOff = 1;
        } else {
            u32 fromAlpha = flag4Set != 0 && alpha == 0;
            if (spriteAppendDrawStateTextureStages(sprite, &sprite->mNumTexGens, &sprite->mNumTevStages, fromAlpha)) {
                alpha = (alpha | fromAlpha) != 0;
            }
        }
    }
    if (flags & 4) {
        spriteAppendAlphaDistChopStage(sprite, &sprite->mNumTexGens, &sprite->mNumTevStages);
    }
    u32 resetAlphaTest = 1;
    if (gCurrentView->mbMirroredAtWater == 0 && alpha == 0 && (activeFlags(sprite) & 4)) {
        if (spriteApplyAlphaCompare(sprite) != 0) {
            resetAlphaTest = 0;
        } else {
            spriteAppendAlphaCompareStage(sprite, &sprite->mNumTexGens, &sprite->mNumTevStages);
            alpha = 1;
        }
    }
    sTevAlphaStageUsed = alpha;
    if (flags & 1) {
        spriteAppendAlphaDistFadeRampStage(sprite, &sprite->mNumTexGens, &sprite->mNumTevStages);
    }
    if (resetAlphaTest) {
        int alphaTestMode = gAlphaTestMode;
        if (alphaTestMode != 1 || gAlphaCompareReference != 0) {
            gxSetAlphaCompareMode(1, 0);
        }
    }
    setNumTexGens(sprite->mNumTexGens);
    setNumTevStages(sprite->mNumTevStages);
    setNumIndStages(sprite->mNumIndStages);
    if (sprite->mNumIndStages == 0) {
        for (u32 i = 0; i < sprite->mNumTevStages; i++) {
            setTevDirect(i);
        }
    }
}

int spriteAppendAlphaDistFadeRampStage(sSprite*, u8* texGens, u8* stages) {
    u32 stage = *stages;
    u32 tex = *texGens;
    setTexture(tex, gAlphaDistFadeRampTexture);
    setTevOrder(stage, tex, tex, 0xFF);
    setTexCoordGen(tex, 0, 0, 0x39, 0, 0x76);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 0);
    setTevAlphaIn(stage, 7, 0, 4, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    (*texGens)++;
    (*stages)++;
    return 1;
}

extern "C" void tevSetColour2Alpha(u8 value) {
    if (sTevColour2Alpha != value) {
        u8 colour[4];
        colour[0] = kTevColour2Red;
        sGraphicsState* gx = &gGraphicsState;
        colour[1] = kTevColour2Green;
        colour[2] = kTevColour2Blue;
        colour[3] = value;
        sTevColour2Alpha = value;
        if (*(u32*)colour != gx->mTevColor[2].mColor) {
            gx->mTevColor[2].mColor = *(u32*)colour;
            gx->mTevColor[2].mMarker0C = 0x12345678;
            gx->mTevColor[2].mMarker08 = 0x12345678;
            const GXColor& tev = *(const GXColor*)colour;   // read again for the argument
            GXSetTevColor(GX_TEVREG1, tev);
        }
    }
}

// TEV colour 2's red, green and blue (tevSetColour2Alpha), defined after their last use
const u8 kTevColour2Red = 0xFF;
const u8 kTevColour2Green = 0xFF;
const u8 kTevColour2Blue = 0xFF;

void tevInvalidateColour2Alpha() {
    sTevColour2Alpha = 0xFF;
}

int spriteAppendAlphaCompareStage(sSprite*, u8*, u8* stages) {
    u32 stage = *stages;
    setTevOrder(stage, 0xFF, 0xFF, 0xFF);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 0);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaIn(stage, 0, 2, 0, 7);
    setTevAlphaOp(stage, 0xE, 0, 0, 1, 0);
    (*stages)++;
    return 1;
}

// the smaller of two bytes taken by reference (each read again for the result)
static inline u8 minRefU8(const u8& a, const u8& b) {
    return a < b ? a : b;
}

// the min through references reads the limit twice
int spriteUpdateTevAlphaLevel(sSprite* sprite) {
    u16 masked = sprite->mFlags & gSpriteFlagMask;
    if ((masked & 4) == 0) {
        u8 old = sTevAlphaLevelActive;
        sTevAlphaLevelActive = 0;
        return old;
    }
    u8 level = gAlphaLevel;
    int first = sTevAlphaLevelActive == 0;
    sTevAlphaLevelActive = 1;
    if (level) {
        level--;
    }
    tevSetColour2Alpha(minRefU8(level, gTevColour2AlphaLimit));
    return first;
}

int spriteApplyAlphaCompare(sSprite*) {
    if (gDrawStateFlags & 1) {
        return 0;
    }
    u8 level = gAlphaLevel;
    if (level) {
        level--;
    }
    u8 limit = gTevColour2AlphaLimit;
    u8 chosen = level < limit ? level : limit;
    int mode = gAlphaTestMode;
    if (mode != 1 || gAlphaCompareReference != chosen) {
        gxSetAlphaCompareMode(1, chosen);
    }
    return 1;
}

// constant colour 3 = gDrawStateKColor; 0 when unset
int spriteAppendDrawStateTextureStages(sSprite*, u8* texGens, u8* stages, int flag) {
    if (gDrawStateTexture == 0 || gDrawStateKColor == 0) {
        return 0;
    }
    u32 stage;
    u32 next;
    u32 tex = *texGens;
    stage = *stages;
    next = stage + 1;
    textureBindToSlot((sTexture*)gDrawStateTexture, tex);
    setTevOrder(stage, tex, tex, 4);
    setTevOrder(next, 0xFF, 0xFF, 4);
    setTexCoordGen(tex, 1, 4, 0x3C, 0, 0x7D);
    GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K3);
    setTevColorIn(stage, 0xC, 8, 0xE, 0xF);
    setTevAlphaIn(stage, 7, 7, 7, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 1);
    setTevAlphaOp(stage, 0, 0, 0, 1, 1);
    setTevColorIn(next, 0xF, 0, 2, 0xF);
    setTevColorOp(next, 0, 0, 0, 1, 0);
    if (flag) {
        setTevAlphaOp(next, 0xE, 0, 0, 1, 0);
        setTevAlphaIn(next, 0, 2, 0, 7);
    } else {
        setTevAlphaIn(next, 7, 7, 7, 0);
        setTevAlphaOp(next, 0, 0, 0, 1, 0);
    }
    (*texGens)++;
    *stages += 2;
    return 1;
}

void spriteAppendAlphaDistChopStage(sSprite*, u8* texGens, u8* stages) {
    u32 stage = *stages;
    u32 tex = *texGens;
    setTexture(tex, gAlphaDistChopTexture);
    setTevOrder(stage, tex, tex, 0xFF);
    setTexCoordGen(tex, 0, 0, 0x39, 0, 0x73);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 0);
    setTevAlphaIn(stage, 7, 0, 4, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    (*texGens)++;
    (*stages)++;
}

// the layer's texture coordinates: its own matrix when bit 0 or 1 of its flags is set, taken from the normal when bit 1 is set
static inline void setLayerTexCoordGen(const sSpriteLayer& layer, u32 id, u32 source) {
    u8 flags = layer.mFlags;
    if (flags & 3) {
        u32 matrix = layer.mTexMtx;
        if (flags & 2) {
            setTexCoordGen(id, 0, 1, matrix, 1, 0x79);
        } else {
            setTexCoordGen(id, 1, source, matrix, 0, 0x7D);
        }
    } else {
        setTexCoordGen(id, 1, source, 0x3C, 0, 0x7D);
    }
}

// blend mode 3
void spriteSetTevStagesBlend3(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 4;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setTevOrder(3, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 8, 0xF, 0xB, 0xF);
    setTevAlphaIn(0, 7, 7, 7, 4);
    setTevColorOp(0, 0, 0, 0, 0, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 8, 0xB, 0);
    setTevAlphaIn(1, 7, 4, 0, 7);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE2, GX_TEV_KASEL_K0_A);
    setTevColorIn(2, 0xF, 0xE, 0, 0xF);
    setTevAlphaIn(2, 7, 6, 0, 7);
    setTevColorOp(2, 0, 0, 0, 1, 0);
    setTevAlphaOp(2, 0, 0, 0, 1, 0);
    setTevColorIn(3, 0xF, 0xA, 0, 0xF);
    setTevColorOp(3, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(3, 0, 7, 7, 3);
        setTevAlphaOp(3, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(3, 0, 2, 0, 3);
        setTevAlphaOp(3, 0xE, 0, 0, 1, 0);
    }
}

// blend mode 15
void spriteSetTevStagesBlend15(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 3;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 8, 0xF, 9, 0xF);
    setTevAlphaIn(0, 7, 7, 7, 4);
    setTevColorOp(0, 0, 0, 0, 0, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 8, 1, 0);
    setTevAlphaIn(1, 7, 4, 5, 7);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 0xA, 0, 0xF);
    setTevColorOp(2, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(2, 0, 7, 7, 3);
        setTevAlphaOp(2, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(2, 0, 2, 0, 3);
        setTevAlphaOp(2, 0xE, 0, 0, 1, 0);
    }
}

// blend mode 23 (blend mode 15 with the two textures swapped)
void spriteSetTevStagesBlend23(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 3;
    setTevOrder(0, 1, 1, 4);
    setTevOrder(1, 0, 0, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 0xF, 8, 9, 0xF);
    setTevAlphaIn(0, 7, 7, 7, 4);
    setTevColorOp(0, 0, 0, 0, 0, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 8, 0xF, 1, 0);
    setTevAlphaIn(1, 7, 4, 5, 7);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 0xA, 0, 0xF);
    setTevColorOp(2, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(2, 0, 7, 7, 3);
        setTevAlphaOp(2, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(2, 0, 2, 0, 3);
        setTevAlphaOp(2, 0xE, 0, 0, 1, 0);
    }
}

// blend mode 16
void spriteSetTevStagesBlend16(sSprite* sprite) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 2;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 0xF, 0xA, 8, 0xF);
    setTevAlphaIn(0, 7, 4, 5, 7);
    setTevColorOp(0, 0, 0, scale, 1, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 8, 0, 0xF);
    setTevAlphaIn(1, 7, 4, 0, 3);
    setTevColorOp(1, 0, 0, 1, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
}

// blend mode 20
void spriteSetTevStagesBlend20(sSprite* sprite) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 4;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setTevOrder(3, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    setTevColorIn(0, 0xF, 0xA, 8, 0xF);
    setTevAlphaIn(0, 6, 7, 4, 7);
    setTevColorOp(0, 0, 0, 0, 1, 1);
    setTevAlphaOp(0, 0, 0, 0, 1, 1);
    setTevColorIn(1, 8, 0xF, 3, 0xF);
    setTevAlphaIn(1, 7, 7, 7, 4);
    setTevColorOp(1, 0, 0, 1, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 0xD, 3, 0);
    setTevAlphaIn(2, 7, 7, 7, 0);
    setTevColorOp(2, 0, 0, 0, 1, 0);
    setTevAlphaOp(2, 0, 0, 0, 1, 0);
    setTevColorIn(3, 0xF, 2, 0, 0xF);
    setTevAlphaIn(3, 7, 5, 0, 3);
    setTevColorOp(3, 0, 0, scale, 1, 0);
    setTevAlphaOp(3, 0, 0, 0, 1, 0);
}

// blend mode 21
void spriteSetTevStagesBlend21(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 4;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setTevOrder(3, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_1);
    setTevColorIn(0, 0xF, 0xA, 8, 0xF);
    setTevAlphaIn(0, 6, 7, 4, 7);
    setTevColorOp(0, 0, 0, 0, 1, 1);
    setTevAlphaOp(0, 0, 0, 0, 1, 1);
    setTevColorIn(1, 8, 0xF, 9, 0xF);
    setTevAlphaIn(1, 7, 7, 4, 7);
    setTevColorOp(1, 0, 0, 1, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 0xD, 1, 0);
    setTevAlphaIn(2, 7, 5, 1, 3);
    setTevColorOp(2, 0, 0, 0, 1, 0);
    setTevAlphaOp(2, 0, 0, 0, 1, 0);
    setTevColorIn(3, 0xF, 2, 0, 0xF);
    setTevColorOp(3, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(3, 7, 7, 7, 0);
        setTevAlphaOp(3, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(3, 0, 2, 0, 7);
        setTevAlphaOp(3, 0xE, 0, 0, 1, 0);
    }
}

// blend mode 17
void spriteSetTevStagesBlend17(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 2;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 0xF, 0xA, 8, 0xF);
    setTevAlphaIn(0, 7, 7, 7, 4);
    setTevColorOp(0, 0, 0, 0, 1, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 1, 0, 8);
    setTevColorOp(1, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(1, 4, 7, 7, 3);
        setTevAlphaOp(1, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(1, 4, 2, 4, 3);
        setTevAlphaOp(1, 0xE, 0, 0, 1, 0);
    }
}

// blend mode 22
void spriteSetTevStagesBlend22(sSprite* sprite) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 2;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setTevColorIn(0, 0xF, 0xA, 8, 0xF);
    setTevAlphaIn(0, 4, 7, 7, 7);
    setTevColorOp(0, 0, 0, 0, 1, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 1, 8, 0);
    setTevAlphaIn(1, 7, 5, 4, 3);
    setTevColorOp(1, 0, 0, scale, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
}

// blend mode 25
void spriteSetTevStagesBlend25(sSprite* sprite, int alphaFlag) {
    u32 scale = gTevColourScale;
    sprite->mNumTexGens = 3;
    sprite->mNumTevStages = 4;
    setTevOrder(0, 1, 1, 4);
    setTevOrder(1, 0, 0, 4);
    setTevOrder(2, 2, 2, 4);
    setTevOrder(3, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 5);
    setLayerTexCoordGen(sprite->mLayers[2], 2, 6);
    setTevColorIn(0, 0xF, 8, 9, 0xF);
    setTevAlphaIn(0, 7, 7, 7, 4);
    setTevColorOp(0, 0, 0, 0, 0, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 8, 0xF, 1, 0);
    setTevAlphaIn(1, 7, 4, 5, 7);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 8, 0, 0xF);
    setTevAlphaIn(2, 7, 7, 7, 0);
    setTevColorOp(2, 0, 0, 1, 1, 0);
    setTevAlphaOp(2, 0, 0, 0, 1, 0);
    setTevColorIn(3, 0xF, 0xA, 0, 0xF);
    setTevColorOp(3, 0, 0, scale, 1, 0);
    if (alphaFlag == 0) {
        setTevAlphaIn(3, 0, 7, 7, 3);
        setTevAlphaOp(3, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(3, 0, 2, 0, 3);
        setTevAlphaOp(3, 0xE, 0, 0, 1, 0);
    }
}

static inline void setTevKColor(u32 id, const GXColor& colour) {
    u32 packed = *(u32*)&colour;
    if (packed != gGraphicsState.mTevKColor[id]) {
        gGraphicsState.mTevKColor[id] = packed;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

static inline void setTevKColorMut(u32 id, GXColor& colour) {
    u32 packed = *(u32*)&colour;
    if (packed != gGraphicsState.mTevKColor[id]) {
        gGraphicsState.mTevKColor[id] = packed;
        GXSetTevKColor((GXTevKColorID)id, colour);
    }
}

static inline void setIndTexOrder(u32 stage, s32 texCoord, s32 texMap) {
    sIndTexOrderCache& order = gGraphicsState.mIndTexOrder[stage];
    if (order.mTexCoord != texCoord || order.mTexMap != texMap) {
        order.mTexCoord = texCoord;
        order.mTexMap = texMap;
        GXSetIndTexOrder((GXIndTexStageID)stage, (GXTexCoordID)texCoord, (GXTexMapID)texMap);
    }
}

// a matrix on the stack differs from the shadow's every time: set without the compare
static inline void loadIndTexMtx(u32 id, const f32 (*offset)[3], s8 scaleExp) {
    sIndTexMtxCache& mtx = gGraphicsState.mIndTexMtx[id - 1];
    mtx.mOffset = offset;
    mtx.mScaleExp = scaleExp;
    GXSetIndTexMtx((GXIndTexMtxID)id, offset, scaleExp);
}

// blend mode 24: the water surface: stage 0 takes the alpha of layer 0's texture (map 2), stages 1 and 2 offset
// the reflection and refraction coordinates by it through the indirect stage (map 1 and slot 3's texture), stage 3 mixes
// them by konst alpha with the lit colour (the vertex colour when sBoundSpriteLights is above 3, else the ambient times the
// material colour in TEV colour 3), stage 4 fades by mColour2 (faded out by the LOD distance when sBumpSpecularFadeEnabled is set),
// an extra stage for flag 0x200, and the last multiplies by the vertex colour (the alpha from the ramp when alphaFlag)
void spriteSetTevStagesBlend24(sSprite* sprite, int alphaFlag) {
    u32 map;
    u32 stage;
    int extra;
    u32 last;
    u32 scale = gTevColourScale;
    u8 stages = 0;
    u8 maps = 0;
    u8 baseMap = maps++;
    u8 bumpMap = maps++;
    u8 layerMap = maps++;
    sprite->mNumTevStages = 6;
    sprite->mNumIndStages = 1;
    sprite->mNumTexGens = 4;
    int lit = 0;
    if (sBoundSpriteLights > 3) {
        setNumChans(1);
        lit = 1;
    } else {
        setNumChans(0);
    }
    setTexture(3, (sTexture*)gRenderTargetTexture);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setTexCoordGen(1, 1, 2, 0x24, 0, 0x7D);
    setTexCoordGen(2, 1, 3, 0x24, 0, 0x7D);
    setTexCoordGen(3, 1, 1, 0x21, 0, 0x7D);
    map = bumpMap + 2;
    setIndTexOrder(0, 0, bumpMap);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    stage = stages++;
    setTevDirect(stage);
    setTevOrder(stage, 0, layerMap, 0xFF);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 8);
    setTevAlphaIn(stage, 7, 7, 7, 4);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    gxSetTevIndirectTriple(1, 0, 1);
    stage = stages++;
    setTevOrder(stage, 1, map | 0x100, 0xFF);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 0);
    setTevAlphaIn(stage, 7, 7, 7, 0);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    stage = stages++;
    setTevOrder(stage, 2, map | 0x100, 0xFF);
    setTevColorIn(stage, 0xF, 0xF, 0xF, 0);
    setTevAlphaIn(stage, 7, 7, 7, 0);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    stage = stages++;
    setTevOrder(stage, 3, map, lit ? 4 : 0xFF);
    GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K0);
    if (!lit) {
        GXColor colour;
        colour = gAmbientColour;
        psModulateColourBLow(&colour, gMaterialColour);
        s16 alpha = gAlphaLevel - 255;
        u64 gba = TEV_S10_GBA(colour.g, colour.b, alpha);
        setTevColorS10Key(3, colour.r, gba);
    } else {
        setTevColorS10(3, 0, 0, 0);
    }
    setTevColorIn(stage, 0xF, 0xE, 8, lit ? 0xA : 6);

    setTevAlphaIn(stage, 7, 0, 4, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    stage = stages++;
    extra = (activeFlags(sprite) >> 9) & 1;
    GXColor fade = *(const GXColor*)&sprite->mColour2;
    if (sBumpSpecularFadeEnabled && !gModelLodLevel) {
        f32 range = gModelLodLevelDistance;
        f32 distance = range - gModelLodDistance;
        f32 start = clampInPlace(distance, 0.0f, range);
        f32 near = range * (1.0f - renderGetBumpSpecularFadeFactor());
        f32 span = range - near;
        f32 t = 0.0f;
        if (__fabsf(span) > 1e-5f) {
            t = start / span;
        }
        f32 amount = clampInPlace(t, 0.0f, 1.0f);
        psScaleColourRgba(&fade, amount);
        spriteUnbind();
    }
    setTevKColorMut(1, fade);
    if (extra) {
        GXSetTevKAlphaSel((GXTevStageID)stage, (GXTevKAlphaSel)0);
    } else {
        GXSetTevKAlphaSel((GXTevStageID)stage, (GXTevKAlphaSel)0x11);
    }
    setTevOrder(stage, 0xFF, 0xFF, 0xFF);
    setTevColorIn(stage, 0xF, 0, 0xC, 0xF);
    setTevAlphaIn(stage, 7, 0, 6, 7);
    setTevColorOp(stage, 0, 0, 0, 1, 0);
    setTevAlphaOp(stage, 0, 0, 0, 1, 0);
    u32 colourIn = 1;
    if (extra) {
        stage++;
        GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K1);
        setTevOrder(stage, 0xFF, 0xFF, 0xFF);
        setTevColorIn(stage, 0xF, 1, 0xE, 0xF);
        setTevAlphaIn(stage, 7, 7, 7, 7);
        setTevColorOp(stage, 0, 0, 0, 1, 1);
        setTevAlphaOp(stage, 0, 0, 0, 1, 1);
        colourIn = 2;
        sprite->mNumTevStages++;
    }
    last = stage + 1;   // a variable of its own
    setTevOrder(last, 0, baseMap, 0xFF);
    setTevColorIn(last, 0xF, 0, 8, colourIn);
    setTevColorOp(last, 0, 0, scale, 1, 0);
    if (!alphaFlag) {
        setTevAlphaIn(last, 4, 7, 7, 3);
        setTevAlphaOp(last, 0, 0, 0, 1, 0);
    } else {
        setTevAlphaIn(last, 4, 2, 4, 3);
        setTevAlphaOp(last, 0xE, 0, 0, 1, 0);
    }
    f32 offset[2][3] = {{0.5f, 0.0f, 0.0f}, {0.0f, 0.5f, 0.0f}};
    loadIndTexMtx(1, offset, 0);
}

// blend mode 27: the texture's colour times the vertex colour in stage 0 (its alpha unused) and the vertex
// alpha through stage 1 with the green swap of the texture (the ramp alpha when sTevAlphaLevelActive is set and gAlphaLevel is
// 0xFF); returns 1 when the alpha comes from the ramp
int spriteSetTevStagesBlend27(sSprite* sprite) {
    u32 scale = gTevColourScale;
    setTevSwapMode(1, 0, 3);
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 2;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 0, 1, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setTevColorIn(0, 0xF, 8, 0xA, 0xF);
    setTevColorOp(0, 0, 0, scale, 1, 0);
    setTevAlphaIn(0, 7, 7, 7, 7);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 0xF, 0xF, 0);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    if (sTevAlphaLevelActive == 0 || gAlphaLevel != 0xFF) {
        setTevAlphaIn(1, 7, 4, 5, 3);
        setTevAlphaOp(1, 0, 0, 0, 1, 0);
        return 0;
    }
    setTevAlphaIn(1, 4, 2, 4, 3);
    setTevAlphaOp(1, 0xE, 0, 0, 1, 0);
    return 1;
}

// blend mode 28: konst colour 0 is mBlendAmount in every channel; stage 0 blends layer 0's texture by it, stage 1
// adds layer 1's texture by it, stage 2 multiplies by the vertex colour (the colour scale); the alpha is layer 0's
void spriteSetTevStagesBlend28(sSprite* sprite) {
    u32 scale = gTevColourScale;
    GXColor colour;
    colour.r = sprite->mBlendAmount;
    colour.g = sprite->mBlendAmount;
    colour.b = sprite->mBlendAmount;
    colour.a = sprite->mBlendAmount;
    setTevKColor(0, colour);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K0);
    sprite->mNumTexGens = 2;
    sprite->mNumTevStages = 3;
    setTevOrder(0, 0, 0, 4);
    setTevOrder(1, 1, 1, 4);
    setTevOrder(2, 0xFF, 0xFF, 4);
    setLayerTexCoordGen(sprite->mLayers[0], 0, 4);
    setLayerTexCoordGen(sprite->mLayers[1], 1, 4);
    setTevColorIn(0, 8, 0xF, 0xE, 0xF);
    setTevAlphaIn(0, 4, 7, 7, 3);
    setTevColorOp(0, 0, 0, 0, 0, 0);
    setTevAlphaOp(0, 0, 0, 0, 1, 0);
    setTevColorIn(1, 0xF, 8, 0xE, 0);
    setTevAlphaIn(1, 7, 7, 7, 0);
    setTevColorOp(1, 0, 0, 0, 1, 0);
    setTevAlphaOp(1, 0, 0, 0, 1, 0);
    setTevColorIn(2, 0xF, 0xA, 0, 0xF);
    setTevAlphaIn(2, 7, 7, 7, 0);
    setTevColorOp(2, 0, 0, scale, 1, 0);
    setTevAlphaOp(2, 0, 0, 0, 1, 0);
}

extern "C" {

void spriteSetOverlayTexture(sSprite* sprite, void* texture) {
    if (texture) {
        spriteSetLayerTexture(sprite, texture, 1);
    }
    spriteSetBlend(sprite, 0x1C);
    spriteUpdateLayerState(sprite);
}

void drawStateSetTextureAndKColor(void* texture, u8 value) {   // texture: binds gDrawStateTexture
    if (texture && value) {
        if (gDrawStateTexture != texture) {
            spriteResetDrawState();
            gDrawStateTexture = texture;
        }
        u32 flags = gDrawStateFlags;
        if (gDrawStateKColor != value) {
            u32 packed = (value << 24) | (value << 16) | (value << 8) | value;
            gDrawStateKColor = value;
            if (packed != gGraphicsState.mTevKColor[3]) {
                gGraphicsState.mTevKColor[3] = packed;
                GXSetTevKColor(GX_KCOLOR3, *(GXColor*)&packed);
            }
        }
        gDrawStateFlags = flags | 2;
    }
}

sSpriteHook spriteExchangeBindHook(sSpriteHook value) {
    sSpriteHook old = sSpriteBindHook;
    sSpriteBindHook = value;
    return old;
}

// whether the texture is translucent: its flag 0x800 when exact, else either of 0x400 and 0x800
static inline int textureTranslucent(const sTexture* texture, int exact) {
    if (exact) {
        return (texture->mFlags >> 11) & 1;
    }
    return (texture->mFlags & 0xC00) != 0;
}

// the same for a layer's texture; 0 without one
static inline int layerTextureTranslucent(void* layerTexture, int exact) {
    sTexture* texture = (sTexture*)layerTexture;
    if (texture) {
        return textureTranslucent(texture, exact);
    }
    return 0;
}

// whether the sprite draws translucent: by its kind (mRingBWorkEvent 2, 3 and 6 always), else by its blend mode: the
// texture of layer 1 (modes 15, 16, 20 and 22), of either layer (mode 3), always (mode 27), else of layer 0
int spriteIsTranslucent(void* object, int exact) {
    sSprite* sprite = (sSprite*)object;
    switch (sprite->mBlendStyle) {
    case 2:
    case 3:
    case 6:
        return 1;
    }
    switch (sprite->mBlend) {
    case 15:
    case 16:
    case 20:
    case 22:
        return layerTextureTranslucent(sprite->mLayers[1].mpTexture, exact);
    case 3:
        if (sprite->mLayers[0].mpTexture && textureTranslucent((sTexture*)sprite->mLayers[0].mpTexture, exact)) {
            return 1;
        }
        if (sprite->mLayers[1].mpTexture && textureTranslucent((sTexture*)sprite->mLayers[1].mpTexture, exact)) {
            return 1;
        }
        return 0;
    case 27:
        return 1;
    default:
        return layerTextureTranslucent(sprite->mLayers[0].mpTexture, exact);
    }
}

int tevExchangeColourScale(int value) {
    int old = gTevColourScale;
    gTevColourScale = value;
    return old;
}

void spriteReport(sSprite* sprite) {
    u8 count = sprite->mTextureCount;
    OSReport("Material(%08X): Texture '%s' (%d textures)\n", sprite,
             sprite->mLayers[0].mpTexture ? (char*)sprite->mLayers[0].mpTexture + 4 : "no-name", count);
}

void spriteReportAll() {
    if (spriteGetCount()) {
        OSReport("Num materials: %d\n", spriteGetCount());
        if (sSpriteFreelist) {
            freelistForEach(sSpriteFreelist, (cFreelistVisitor)spriteReport, 0);
        }
        textureReportAll();
    }
}

int spriteGetCount() {
    cFreelist* freelist = sSpriteFreelist;
    if (freelist) {
        return *(int*)((u8*)freelist + 0x14) - *(int*)((u8*)freelist + 0x28);
    }
    return 0;
}

void spriteDeleteAll() {
    if (sSpriteFreelist) {
        freelistForEach(sSpriteFreelist, (cFreelistVisitor)spriteDelete, 0);
    }
}

void* materialGetNext(u8* object) {
    return object + 0x88 + *(u32*)(object + 0x84) * 4;
}

void renderSetBumpSpecularFadeFactor(f32 value) {
    gBumpSpecularFadeFactor = value;
}

f32 renderGetBumpSpecularFadeFactor() {
    return gBumpSpecularFadeFactor;
}

void renderSetBumpSpecularFadeEnable(u8 value) {
    sBumpSpecularFadeEnabled = value;
}

void spriteSetLayerFlag(sSprite* sprite, int layer, int set) {
    if (set) {
        sprite->mLayers[layer].mFlags |= 1;
    } else {
        sprite->mLayers[layer].mFlags &= ~1;
    }
}

u8 spriteExchangeSingleStageMode(u8 mode) {
    u8 old = gSingleStageMode;
    gSingleStageMode = mode;
    gSpriteFlagMask = mode ? 0xF08F : 0xFFFF;
    return old;
}

int bucketBufferAllocate() {
    sBucketBuffer = (u8*)heapAlloc(0x2000, 0, 10);
    sBucketBufferEnd = sBucketBuffer + 0x2000;
    return sBucketBuffer != 0;
}

u8* bucketBufferTakeSlots(int index) {
    sBucketBufferNext = sBucketBuffer + index * 12;
    return sBucketBuffer;
}

void bucketSetAllocateBuckets(u8* object) {
    u8* buffer = bucketBufferTakeSlots(0x40);
    *(u8**)(object + 8) = buffer;
    memset(buffer, 0, 0x300);
}

struct sBucketEntry {
    void* mpFirst;
    void* mpSecond;
    sBucketEntry* mpNext;
};

struct sBucket {
    void* mpOwner;
    void* mpKey;
    sBucketEntry* mpEntries;
};

struct sBucketSet {
    void (*mpCallback)(void*, void*, int);
    u32 mFlags;
    sBucket* mpBuckets;

    sBucketSet() : mpBuckets(0) {}
    sBucketSet(u32 callback, u32 flags);
    ~sBucketSet();
    static void operator delete(void*) { gBucketSetInUse = 0; }   // the destructor stores 0 here when asked to delete
};

sBucketSet::sBucketSet(u32 callback, u32 flags) {
    mpCallback = (void (*)(void*, void*, int))callback;
    mFlags = flags;
    bucketSetAllocateBuckets((u8*)this);
}

void bucketSetForEachEntry(sBucketSet* set, int clear) {
    int count;
    sBucket* bucket = set->mpBuckets;
    if (bucket) {
        count = 63;
        do {
            sBucketEntry* entry = bucket->mpEntries;
            if (entry) {
                void* key = bucket->mpKey;
                int size;
                if (set->mFlags & 1) {
                    size = spriteBind((sSprite*)key);
                } else {
                    size = spriteBindWithTevColour3((sSprite*)key);
                }
                while (entry) {
                    sBucketEntry* next = entry->mpNext;
                    set->mpCallback(entry->mpFirst, entry->mpSecond, size);
                    entry = next;
                }
            }
            bucket++;
        } while (count-- != 0);
        if (clear) {
            set->mpBuckets = 0;
        }
    }
}

// the destructor
sBucketSet::~sBucketSet() {
    bucketSetForEachEntry(this, 1);
}

// the next 12-byte entry of the bucket buffer, 0 when the buffer is used up
static inline sBucketEntry* bucketEntryTake() {
    u8* next = sBucketBufferNext + sizeof(sBucketEntry);
    u8* entry;
    if (next > sBucketBufferEnd) {
        entry = 0;
    } else {
        entry = sBucketBufferNext;
        sBucketBufferNext = next;
    }
    return (sBucketEntry*)entry;
}

// queues the pair (first, second) under key: in the bucket that holds key, else in the first empty one of the
// 64; when the buffer has no entry left, the set is drawn and emptied (bucketSetForEachEntry) and takes new buckets
void bucketSetQueuePair(void* object, void* first, void* second, u32 key) {
    for (;;) {
        int i = 64;
        sBucket* bucket = ((sBucketSet*)object)->mpBuckets;
        while (i-- != 0) {
            if ((u32)bucket->mpKey == key || !bucket->mpKey) {
                sBucketEntry* entry = bucketEntryTake();
                if (entry) {
                    bucket->mpKey = (void*)key;
                    entry->mpFirst = first;
                    entry->mpSecond = second;
                    entry->mpNext = bucket->mpEntries;
                    bucket->mpEntries = entry;
                    return;
                }
            }
            bucket++;
        }
        bucketSetForEachEntry((sBucketSet*)object, 1);
        bucketSetAllocateBuckets((u8*)object);
    }
}

// static initialiser: constructs the set and registers its destructor
sBucketSet gDrawBucketSet;

}
