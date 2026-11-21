// cTextureRenderTarget: a texture the scene is rendered into, with its "Textures" freelist and heap.
#include "game/cGameFile.h"
#include "game/cAsyncFileHost.h"
#include "game/gamefile_calls.h"
#include "game/sFreelistSlot.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/sFileReadRecord.h"
#include "game/cFreelist.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cTextureCopy.h"
#include "game/cTextureRenderTarget.h"
#include "game/sTexture.h"
#include "game/texture_layer_calls.h"
#include "game/sSprite.h"
#include "game/sU8Color.h"
#include "game/net/os_types.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cDiscErrorScreen.h"
#include <stdio.h>
#include <string.h>
#include "game/net/cControllerSlots.h"
#include "game/net/cFxMemoryHeapDougLea.h"
#include "game/net/sVec2.h"
#include "revolution/GX.h"
#include "revolution/OS.h"
#include "revolution/SC.h"
#include "revolution/VI.h"
#include "game/sprite_unit_calls.h"
#include "game/sHeapArena.h"
#include "game/engine_core_calls.h"
#include "game/video.h"
#include "game/cShoreGrids.h"
#include "game/cAnimatedModel.h"
#include "game/drawState.h"
#include "game/engineConstants.h"
#include "game/textureLayer.h"
#include "game/sU8ColorInit.h"

// Data of other units.
extern const sVec2 kVec2Zero;
extern s32 gDrawLayerCount;                     // draw order base
extern int gCurrentMemoryFrame;                     // 1 or 2 while a level is being set up

cFreelist* sRenderTargetFreelist;                           // "Textures": cTextureRenderTarget
u8 sRenderTargetHeapReady;                                   // the render target heap is set up

static cFxMemoryHeapDougLea sTextureRenderTargetHeap;           // "TextureRenderTarget Heap"

cTextureRenderTarget::cTextureRenderTarget() : mTexture(0), mSprite(0), mView(0) {
    mCount = 0;
    mMemory = 0;
    mHeap = 0;
    mSize = 0;
    mbFilterCopy = 0;
}

extern "C" void deleteRenderTargetsVisit(cTextureRenderTarget* target) {
    delete target;
}

// Deletes every render target of the "Textures" list.
void deleteRenderTargets() {
    freelistForEach(sRenderTargetFreelist, (cFreelistVisitor)deleteRenderTargetsVisit, 0);
}

cTextureRenderTarget::~cTextureRenderTarget() {
    release();
}

// Makes the target a texture of this size and format; a texture that already has them is kept.
bool cTextureRenderTarget::create(u32 width, u32 height, int format, cFxMemoryHeapDougLea* heap) {
    if (mTexture) {
        if (width == mTexture->mWidth && height == mTexture->mHeight && format == mTexture->mFormat) {
            return true;
        }
        release();
    }
    if (!textureIsFormatSupported(format)) {
        release();
        return false;
    }
    if (heap) {
        mHeap = heap;
    } else {
        mHeap = &sTextureRenderTargetHeap;
    }
    mSize = textureGetBufferSize(width, height, format, 0, 0);
    mMemory = mHeap->allocAligned(mSize, 0x20);
    if (!mMemory) {
        mHeap = 0;
        mSize = 0;
        release();
        return false;
    }
    return createTexture(width, height, format, mMemory);
}

// Builds the texture, named by the target's index in the "Textures" list, and the sprite that shows it, in the memory.
bool cTextureRenderTarget::createTexture(u32 width, u32 height, int format, void* memory) {
    if (!textureIsFormatSupported(format)) {
        release();
        return false;
    }
    mTexture = new sTexture;
    if (!mTexture) {
        release();
        return false;
    }
    u32 size = textureGetBufferSize(width, height, format, 0, 0);
    char name[0x100];
    sprintf(name, "TextureRendTarget%d", ((u8*)this - sRenderTargetFreelist->mpElements) / sRenderTargetFreelist->mElementSize);
    if (!textureSetUp(mTexture, name, width, height, format, 1, memory, 3, 0, 0)) {
        release();
        return false;
    }
    void* sprite = spriteFreelistTake(sizeof(sSprite));
    if (sprite) {
        sprite = spriteConstructFromTexture(sprite, mTexture);
    }
    mSprite = (sSprite*)sprite;
    if (!mSprite) {
        release();
        return false;
    }
    memset(memory, 0, size);
    DCInvalidateRange(memory, size);
    return true;
}

// Frees the texture, the view and the texture memory.
void cTextureRenderTarget::release() {
    if (mTexture) {
        gxWaitForDrawDone();
    }
    if (mTexture) {
        delete mTexture;
        mTexture = 0;
    }
    if (mView) {
        delete mView;
        mView = 0;
    }
    if (mHeap) {
        mHeap->freeAligned(mMemory, mSize);
        mHeap = 0;
    }
}

cViewer* cTextureRenderTarget::begin(u32 doubled, u32 count) {
    return begin(0, 0, 0, 0, doubled, count);
}

// Makes a view on the texture and starts drawing into it; viewWidth / viewHeight 0 take the texture's size (doubled
// when `doubled` is set, which also sets the pass count).
cViewer* cTextureRenderTarget::begin(u32 x, u32 y, u32 viewWidth, u32 viewHeight, int doubled, u32 count) {
    sTexture* texture = mTexture;
    u32 width = texture->mWidth;
    u32 height = texture->mHeight;
    if (doubled) {
        mCount = count;
        width <<= 1;
        height <<= 1;
    } else {
        mCount = 0;
    }
    sVec2 size;
    size.x = (f32)(viewWidth ? viewWidth : width);
    size.y = (f32)(viewHeight ? viewHeight : height);
    cViewer* view = new cViewer(&size, &kVec2Zero);
    mView = view;
    view->mbScaleToTvWidth = 0;
    mSub.setCopyRect(x, y, width, height);
    mSub.setCopyTexture(texture);
    return mView;
}

// Makes the view current and clears it to `colour` (black without one) when `enable` is set.
void cTextureRenderTarget::clear(const u8* colour, int enable) {
    viewMakeCurrent(mView);
    if (enable) {
        if (colour) {
            viewClearRect(mView, colour, 1, 1);
        } else {
            sU8ColorInit black(0, 0, 0, 0);
            viewClearRect(mView, &black.r, 1, 1);
        }
    }
}

static inline void setChannelControl() {
    if (gGraphicsState.mChan[0].mCtrl != 0xA006 || gGraphicsState.mChan[2].mCtrl != 0xA006) {
        gGraphicsState.mChan[0].mCtrl = 0xA006;
        gGraphicsState.mChan[2].mCtrl = 0xA006;
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    }
}

static inline void setTevAlphaPassThrough() {
    if (gGraphicsState.mStage[0].mTevAlphaIn != 0x4070707) {
        gGraphicsState.mStage[0].mTevAlphaIn = 0x4070707;
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    }
}

// Ends drawing into the texture: with `mCount` passes the texture is drawn over itself, shifted by the embedded object's
// position; then the embedded object is told and the view is deleted.
void cTextureRenderTarget::end(u32 a, u32 b, u32 c) {
    if (mSub.mEnabled && mCount) {
        sTexture* texture = mTexture;
        u32 width = texture->mWidth;
        u32 height = texture->mHeight;
        u32 doubledWidth = width << 1;
        u32 doubledHeight = height << 1;
        sSprite sprite;
        spriteConstruct(&sprite);
        spriteInitFromTexture(&sprite, texture);
        spriteSetLayerWrap(&sprite, 0, 5);
        for (u32 i = 0; i < mCount; i++) {
            mSub.copyToTexture(0, b, c);
            static sU8ColorInit colour(0x80, 0x80, 0x80, 0x80);
            s16 from[2];
            s16 to[2];
            u16 uvOrigin[2];
            u16 uvSize[2];
            from[0] = mSub.mX;
            from[1] = mSub.mY;
            to[0] = from[0] + doubledWidth;
            to[1] = from[1] + doubledHeight;
            uvOrigin[0] = 0;
            uvOrigin[1] = 0;
            uvSize[0] = width;
            uvSize[1] = height;
            spriteBindWithTevColour3(&sprite);
            spriteResetDrawState();
            setChannelControl();
            tevStageSetInputsForMode(0, 3);
            setTevAlphaPassThrough();
            draw2dTexturedBoxShorts(from, to, gDrawLayerCount, uvOrigin, uvSize, &colour.r);
        }
        spriteDestruct(&sprite, -1);
    }
    mSub.setUseCurrentCopyFilter(mbFilterCopy);
    mSub.copyToTexture(a, b, c);
    viewClearCurrent(mView);
    delete mView;
    mView = 0;
}

extern "C" u8 initRenderTargetHeap(void* buffer, u32 size) {
    sRenderTargetHeapReady = sTextureRenderTargetHeap.initFromBuffer("TextureRenderTarget Heap", buffer, size);
    return sRenderTargetHeapReady;
}

// Allocates the render target heap's memory (`bytes`, MEM1 when useMem1 is set) and sets it up.
// Caller: cLevelSettings' mbRenderToTextureUseMem1 (cSceneRenderer).
u8 createRenderTargetHeap(u32 bytes, int useMem1) {
    int kind = 4;
    if (useMem1) {
        kind = 10;
    }
    heapAlignTop(0x40, gCurrentMemoryFrame, kind);
    void* buffer = heapAlloc(bytes, gCurrentMemoryFrame, kind);
    if (!buffer) {
        return false;
    }
    return initRenderTargetHeap(buffer, bytes);
}

// Shuts the render target heap down.
void destroyRenderTargetHeap() {
    if (sRenderTargetHeapReady) {
        gxWaitForDrawDone();
        sTextureRenderTargetHeap.shutdown();
        sRenderTargetHeapReady = 0;
    }
}

// Makes the "Textures" freelist (`count` render targets).
int createRenderTargetList(int count) {
    cFreelist* freelist = (cFreelist*)findFreeSlot();
    if (freelist) {
        freelist = freelistCreate(freelist, sizeof(cTextureRenderTarget), count, 0, "Textures", 4);
    }
    sRenderTargetFreelist = freelist;
    return freelist != 0;
}

extern "C" void destroyRenderTargetListVisit(cTextureRenderTarget* target) {
    delete target;
}

// Deletes the "Textures" freelist with its render targets.
void destroyRenderTargetList() {
    if (sRenderTargetFreelist) {
        freelistForEach(sRenderTargetFreelist, (cFreelistVisitor)destroyRenderTargetListVisit, 0);
        freelistDestroy(sRenderTargetFreelist, 1);
        sRenderTargetFreelist = 0;
    }
}

void* cTextureRenderTarget::operator new(u32) {
    return freelistTake(sRenderTargetFreelist, 0);
}

void cTextureRenderTarget::operator delete(void* object) {
    freelistRelease(sRenderTargetFreelist, object);
}

// static initialiser of the unit
