// Sprites: the basetype shared by sprites (sSpriteBasetype), the 2D screen sprite (cSprite) and the script object that
// holds one (cScriptSprite).
#include "game/sSpriteBasetype.h"
#include "game/cSprite.h"
#include "game/cScriptSprite.h"
#include "game/ReflectBoilerplate.h"
#include "game/sprite_calls.h"
#include "game/sVector4.h"
#include "game/cTexture.h"
#include "game/sSprite.h"
#include "game/sSpriteBounds.h"
#include "game/sSpriteTextureRequest.h"
#include "game/ReflectObject.h"
#include "game/cTextureResource.h"
#include "game/cFlagsDescriptor.h"
#include "game/cPropertyGroupEnd.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSFloatPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cCubicCurve.h"
#include "game/cSceneRenderer.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"
#include "game/textureLayer.h"

// sSpriteBasetype: the reflection functions
REFLECT_REGISTER_PROPERTY(sSpriteBasetype)
REFLECT_SAVE(sSpriteBasetype)
REFLECT_CREATE(sSpriteBasetype)
REFLECT_ISKINDOF(sSpriteBasetype, cEntity)
REFLECT_RESOLVE(sSpriteBasetype, cEntity)
REFLECT_GET_CLASS(sSpriteBasetype)
REFLECT_PROPERTIES(sSpriteBasetype, cEntity)

// cSprite: the reflection functions
REFLECT_REGISTER_PROPERTY(cSprite)
REFLECT_SAVE(cSprite)
REFLECT_CREATE(cSprite)
REFLECT_ISKINDOF(cSprite, cEntity)
REFLECT_RESOLVE(cSprite, cEntity)
REFLECT_GET_CLASS(cSprite)
REFLECT_PROPERTIES(cSprite, cEntity)

// cScriptSprite: the reflection functions
REFLECT_REGISTER_PROPERTY(cScriptSprite)
REFLECT_SAVE(cScriptSprite)
REFLECT_CREATE(cScriptSprite)
REFLECT_ISKINDOF(cScriptSprite, cObject)
REFLECT_RESOLVE(cScriptSprite, cObject)
REFLECT_GET_CLASS(cScriptSprite)
REFLECT_PROPERTIES(cScriptSprite, cObject)

int sSpriteBasetype::getPool() {
    return 1;
}

void sSpriteBasetype::endCreate() {
}

sSpriteBasetype::sSpriteBasetype() {
    texture = 0;
    properties = 0;
    tlUV.x = tlUV.z = 0.0f;
    brUV.x = brUV.z = 0.0f;
    scale.x = scale.z = 1.0f;
    colour.r = colour.g = colour.b = 255;
    colour.a = 255;
    frameTime = 0.0f;
    totalFrames = 0;
    numRows = 0;
    numColumns = 0;
    startLoop = 0;
    endLoop = 0;
}

cSprite::cSprite() {
    mpSprite = 0;
    mColour = sDefaultColour;
    mFlags = 0x80000000;
    mWidth = 0;
    mHeight = 0;
    mOrder = (u16)(gDrawLayerCount - 5);
    mTimer = 0.0f;
    mFrame = 0;
    mTotalFrames = 0;
    mForward = 1;
    mLoopTime = 0.0f;
    mBaseIndex = -1;
    mRotation = kSpriteNoRotation;
    mScale = kSpriteNoScale;
    mBase = 0;
}

int cSprite::getPool() {
    return 1;
}

void cSprite::endCreate() {
}

cSprite::~cSprite() {
    if (mpSprite) {
        spriteDestruct(mpSprite, 1);
        mpSprite = 0;
    }
    if (mBase) {
        delete mBase;
    }
}

f32 cSprite::setPosition(const sVector4& point, u32 view) {
    sVector4 projected = point;
    cViewer* screen = view < gNumLocalViews ? gLocalViews[view] : 0;
    f32 scale = viewProjectPointToScreen(screen, &projected);
    mPos.x = projected.x;
    if (gViewSplitMode == 1) {
        mPos.x = 2.0f * mPos.x;
    }
    mPos.y = projected.y;
    f32 depth = projected.z;
    mOrder = (u16)depth;
    return scale;
}

void cSprite::setPosition2D(const sVector4& point, u32 view) {
    sVector4 projected = point;
    cViewer* screen = view < gNumLocalViews ? gLocalViews[view] : 0;
    viewProjectPointToScreen(screen, &projected);
    mPos.x = projected.x;
    mPos.y = projected.y;
}

void cSprite::onLevelLoaded() {
    init();
}

void cSprite::destroyBaseType(sSpriteBasetype* base) {
    delete base;
}

void cSprite::shutdown() {
    sBaseTypeTable = 0;
    if (sBaseTypeList) {
        freelistForEach(sBaseTypeList, (cFreelistVisitor)destroyBaseType, 0);
        freelistDestroy(sBaseTypeList, 1);
        sBaseTypeList = 0;
    }
    sNumSprites = 0;
    memset(sSprites, 0, sizeof(sSprites));
}

// a - b (the vector helpers of the sprite code are inline functions returning by value)
inline sVec2 subtract(const sVec2& a, const sVec2& b) {
    sVec2 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    return result;
}

void cSprite::animateAll(f32 dt) {
    cSprite** sprite = sSprites;
    cSprite** end = sSprites + sNumSprites;
    while (*sprite != 0 && sprite < end) {
        (*sprite++)->animate(dt);
    }
}

void cSprite::init() {
    if (sNumSprites < 0x3FF) {
        sSprites[sNumSprites++] = this;
    }
    setup(mBase->texture, 0);
}

void cSprite::setBase(int index) {
    mBase = &sBaseTypeTable[index];
    mBaseIndex = index;
    init();
}

void cSprite::setup(cTexture* texture, int resetBase) {
    if (texture) {
        sSpriteTextureRequest request;
        strncpy(request.mName, texture->mName, 16);
        request.mName2[0] = 0;
        request.mFlagsB = 0x1460;
        request.mFlagsA = 0x1460;
        if (mpSprite) {
            spriteDestruct(mpSprite, 1);
        }
        void* object = spriteFreelistTake(0x4C);
        if (object) {
            object = spriteInitFromTextureRequest(object, &request, 0);
        }
        mpSprite = (sSprite*)object;
        mWidth = texture->mWidth;
        mHeight = texture->mHeight;
        if (resetBase) {
            if (!mBase) {
                mBase = new (gLevelTag, 0) sSpriteBasetype;
            }
            mBase->texture = texture;
            mBase->properties = 0;
            mBase->tlUV.x = mBase->tlUV.z = 0.0f;
            mBase->brUV.x = mBase->brUV.z = 1.0f;
            mBase->colour.r = mBase->colour.g = mBase->colour.b = mBase->colour.a = 255;
            mBase->frameTime = 0.0f;
            mBase->totalFrames = 0;
            mBase->numRows = 0;
            mBase->numColumns = 0;
            mBase->startLoop = 0;
            mBase->endLoop = 0;
        }
    }
    mColour = mBase->colour;
    mFlags = mBase->properties;
    if (mFlags & SPRPROP_USETEXCOORDS) {
        mTopLeftUV.x = mBase->tlUV.x;
        mTopLeftUV.y = mBase->tlUV.z;
        mBottomRightUV.x = mBase->brUV.x;
        mBottomRightUV.y = mBase->brUV.z;
        mTotalFrames = mBase->totalFrames;
        mWidth = (u16)(mBottomRightUV.x - mTopLeftUV.x);
        mHeight = (u16)(mBottomRightUV.y - mTopLeftUV.y);
    } else {
        mTopLeftUV.x = 0.0f;
        mTopLeftUV.y = 0.0f;
        if (mBase->texture) {
            mBottomRightUV.x = mBase->texture->getWidth();
            mBottomRightUV.y = mBase->texture->getHeight();
        } else {
            mBottomRightUV.x = 1.0f;
        }
    }
    if (mBase->properties & SPRPROP_SCALED) {
        mScale.x = mBase->scale.x;
        mScale.y = mBase->scale.z;
    } else {
        mScale.x = kSpriteNoScale.x;
        mScale.y = kSpriteNoScale.y;
        mFlags &= ~SPRPROP_SCALED;
    }
    if (mFlags & SPRPROP_TILEDFORANIM) {
        mFrameTime = mBase->frameTime;
        mTotalFrames = mBase->totalFrames;
        mNumRows = mBase->numRows;
        mNumColumns = mBase->numColumns;
        mStartLoop = mBase->startLoop;
        mEndLoop = mBase->endLoop;
        if (mNumColumns) {
            mFrameWidth = mWidth / mNumColumns;
        }
        if (mNumRows) {
            mFrameHeight = mHeight / mNumRows;
        }
    }
    mRotation.x = kSpriteNoRotation.x;
    mRotation.y = kSpriteNoRotation.y;
    mFlags &= ~SPRPROP_ROTATED;
    if (mFlags & SPRPROP_TILEDFORANIM) {
        mSize.x = mFrameWidth;
        mSize.y = mFrameHeight;
    } else if (mFlags & SPRPROP_USETEXCOORDS) {
        mSize.x = mBottomRightUV.x - mTopLeftUV.x;
        mSize.y = mBottomRightUV.y - mTopLeftUV.y;
    } else {
        mSize.x = mWidth;
        mSize.y = mHeight;
    }
    mFlags &= 0x7FFFFFFF;
    mTimer = 0.0f;
    mLoopTime = mFrameTime * mTotalFrames;
}

void cSprite::copyFrom(const cSprite* source) {
    if (mpSprite) {
        spriteDestruct(mpSprite, 1);
    }
    memcpy(this, source, sizeof(cSprite));
    if (source->mpSprite) {
        void* object = spriteFreelistTake(0x4C);
        if (object) {
            object = spriteConstructCopy(object, source->mpSprite);
        }
        mpSprite = (sSprite*)object;
    }
    mFrame = 0;
    mTimer = 0.0f;
    mFlags &= 0x7FFFFFFF;
}

void cSprite::prepare() {
    if (mpSprite) {
        spriteBindWithTevColour3(mpSprite);
    }
}

// -v by value
inline sVec2 negate(const sVec2& v) {
    sVec2 result;
    result.x = -v.x;
    result.y = -v.y;
    return result;
}

// v * s by value
inline sVec2 multiply(const sVec2& v, f32 s) {
    sVec2 result;
    result.x = v.x * s;
    result.y = v.y * s;
    return result;
}

// the x of a 4:3 layout on a wide screen (the layout is squeezed to 0.75 and centred)
inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 squeeze = 0.75f;
        x = offset + squeeze * x;
    }
    return x;
}

// the width of a 4:3 element on a wide screen
inline f32 narrowX(f32 x) {
    if (gWideScreen) {
        f32 squeeze = 0.75f;
        x = squeeze * x;
    }
    return x;
}

// the 0.75 squeeze is a local, the bounds' valid flag is set last, the swaps start from b;
// the rotated corners are scaled in the quad's order (bottom right before bottom left), then offset corner by corner
// (bottom left first)
void cSprite::draw(int squeezed, int viewScaled, sSpriteBounds* bounds) {
    prepare();
    setBlendMode();
    sVec2 uvTopLeft;
    sVec2 uvBottomRight;
    sVec2 lo = {0, 0};
    sVec2 hi = {0, 0};
    sVec2 scale;
    sVec2 pos = mPos;
    scale.x = 1.0f;
    scale.y = sViewScale.y;
    if (viewScaled) {
        pos.x = pos.x * scale.x;
        pos.y = pos.y * scale.y;
    }
    sU8Color colour = mColour;
    pos.x = pos.x + sViewOffset.x;
    pos.y = pos.y + sViewOffset.y;
    sVec2 half = multiply(mSize, 0.5f);
    u32 flags = mFlags;
    int scaled = flags & SPRPROP_SCALED;
    if (scaled) {
        half.x = half.x * mScale.x;
        half.y = half.y * mScale.y;
    }
    if (!(flags & SPRPROP_ROTATED) || bounds) {
        if (!squeezed) {
            half.x = narrowX(half.x);
        }
        if (!(flags & SPRPROP_FRONTEND)) {
            lo.x = lo.x - half.x;
            lo.y = lo.y - half.y;
            hi.x = hi.x + half.x;
            hi.y = hi.y + half.y;
        } else {
            half.x = mSize.x;
            half.y = mSize.y;
            if (scaled) {
                half.x = half.x * mScale.x;
                half.y = half.y * mScale.y;
            }
            hi.x = hi.x + half.x;
            hi.y = hi.y + half.y;
        }
        getUVCorners(&uvTopLeft, &uvBottomRight);
        if (mFlags & SPRPROP_SCALEDCOORDS) {
            crop(&uvTopLeft, &uvBottomRight, &lo, &hi);
        }
        lo.x = lo.x * scale.x;
        lo.y = lo.y * scale.y;
        hi.x = hi.x * scale.x;
        hi.y = hi.y * scale.y;
        lo.x = lo.x + pos.x;
        lo.y = lo.y + pos.y;
        hi.x = hi.x + pos.x;
        hi.y = hi.y + pos.y;
        if (squeezed) {
            lo.x = squeezeX(lo.x);
            hi.x = squeezeX(hi.x);
        } else {
            lo.x = videoScreenXToLayoutX(lo.x);
            hi.x = videoScreenXToLayoutX(hi.x);
        }
    }
    if (mFlags & SPRPROP_ROTATED) {
        sVec2 uvTopRight;
        sVec2 uvBottomLeft;
        getCorners(&uvTopLeft, &uvTopRight, &uvBottomLeft, &uvBottomRight);
        sVec2 topLeft;
        sVec2 topRight;
        sVec2 bottomLeft;
        sVec2 bottomRight;
        if (!(mFlags & SPRPROP_FRONTEND)) {
            sVec2 v = negate(half);
            topLeft.x = v.x * mRotation.y + v.y * mRotation.x;
            topLeft.y = -(v.x * mRotation.x) + v.y * mRotation.y;
            bottomRight = negate(topLeft);
            v.x = half.x;
            topRight.x = v.x * mRotation.y + v.y * mRotation.x;
            topRight.y = -(v.x * mRotation.x) + v.y * mRotation.y;
            bottomLeft = negate(topRight);
        } else {
            sVec2 size = mSize;
            if (mFlags & SPRPROP_SCALED) {
                size.x = size.x * mScale.x;
                size.y = size.y * mScale.y;
            }
            topLeft.x = 0.0f;
            topLeft.y = 0.0f;
            topRight.x = size.x * mRotation.x;
            topRight.y = size.x * mRotation.y;
            bottomLeft.x = -(size.y * mRotation.y);
            bottomLeft.y = size.y * mRotation.x;
            bottomRight.x = size.x * mRotation.x - size.y * mRotation.y;
            bottomRight.y = size.x * mRotation.y + size.y * mRotation.x;
        }
        if (!squeezed) {
            topLeft.x = narrowX(topLeft.x);
            topRight.x = narrowX(topRight.x);
            bottomLeft.x = narrowX(bottomLeft.x);
            bottomRight.x = narrowX(bottomRight.x);
        }
        topLeft.x = topLeft.x * scale.x;
        topLeft.y = topLeft.y * scale.y;
        topRight.x = topRight.x * scale.x;
        topRight.y = topRight.y * scale.y;
        bottomRight.x = bottomRight.x * scale.x;
        bottomRight.y = bottomRight.y * scale.y;
        bottomLeft.x = bottomLeft.x * scale.x;
        bottomLeft.y = bottomLeft.y * scale.y;
        topLeft.x = topLeft.x + pos.x;
        topLeft.y = topLeft.y + pos.y;
        topRight.x = topRight.x + pos.x;
        topRight.y = topRight.y + pos.y;
        bottomLeft.x = bottomLeft.x + pos.x;
        bottomLeft.y = bottomLeft.y + pos.y;
        bottomRight.x = bottomRight.x + pos.x;
        bottomRight.y = bottomRight.y + pos.y;
        if (squeezed) {
            topLeft.x = squeezeX(topLeft.x);
            bottomLeft.x = squeezeX(bottomLeft.x);
            topRight.x = squeezeX(topRight.x);
            bottomRight.x = squeezeX(bottomRight.x);
        } else {
            topLeft.x = videoScreenXToLayoutX(topLeft.x);
            bottomLeft.x = videoScreenXToLayoutX(bottomLeft.x);
            topRight.x = videoScreenXToLayoutX(topRight.x);
            bottomRight.x = videoScreenXToLayoutX(bottomRight.x);
        }
        draw2dTexturedQuad(&topLeft, &topRight, &bottomRight, &bottomLeft, &uvTopLeft, &uvTopRight, &uvBottomRight,
                    &uvBottomLeft, mOrder, &colour);
    } else {
        draw2dTexturedBoxFloats(&lo, &hi, mOrder, &uvTopLeft, &uvBottomRight, &colour);
    }
    if (bounds) {
        sVec2 a = lo;
        sVec2 b = hi;
        if (b.x < a.x) {
            f32 t = b.x;
            b.x = a.x;
            a.x = t;
        }
        if (b.y < a.y) {
            f32 t = b.y;
            b.y = a.y;
            a.y = t;
        }
        bounds->mMin.x = a.x;
        bounds->mMin.y = a.y;
        bounds->mMax.x = b.x;
        bounds->mMax.y = b.y;
        bounds->mValid = 1;
    }
}

void cSprite::getCorners(sVec2* topLeft, sVec2* topRight, sVec2* bottomLeft, sVec2* bottomRight) {
    if (mFlags & SPRPROP_TILEDFORANIM) {
        u32 row = mFrame / mNumColumns;
        u32 column = mFrame - mNumColumns * row;
        topLeft->x = mTopLeftUV.x + column * mFrameWidth;
        topLeft->y = mTopLeftUV.y + row * mFrameHeight;
        bottomRight->x = topLeft->x + mFrameWidth;
        bottomRight->y = topLeft->y + mFrameHeight;
        topRight->x = bottomRight->x;
        topRight->y = topLeft->y;
        bottomLeft->x = topLeft->x;
        bottomLeft->y = bottomRight->y;
        // the frame's corners are computed twice
        topLeft->x = mTopLeftUV.x + column * mFrameWidth;
        topLeft->y = mTopLeftUV.y + row * mFrameHeight;
        bottomRight->x = topLeft->x + mFrameWidth;
        bottomRight->y = topLeft->y + mFrameHeight;
        topRight->x = bottomRight->x;
        topRight->y = topLeft->y;
        bottomLeft->x = topLeft->x;
        bottomLeft->y = bottomRight->y;
    } else if (mFlags & SPRPROP_USETEXCOORDS) {
        topLeft->x = mTopLeftUV.x;
        topLeft->y = mTopLeftUV.y;
        bottomRight->x = mBottomRightUV.x;
        bottomRight->y = mBottomRightUV.y;
        topRight->x = mBottomRightUV.x;
        topRight->y = mTopLeftUV.y;
        bottomLeft->x = mTopLeftUV.x;
        bottomLeft->y = mBottomRightUV.y;
    } else {
        topLeft->x = topLeft->y = topRight->y = bottomLeft->x = 0.0f;
        bottomRight->x = topRight->x = mWidth;
        bottomRight->y = bottomLeft->y = mHeight;
    }
    if (mFlags & SPRPROP_XMIRRORED) {
        f32 x = topLeft->x;
        topLeft->x = topRight->x;
        topRight->x = x;
        x = bottomLeft->x;
        bottomLeft->x = bottomRight->x;
        bottomRight->x = x;
    }
}

void cSprite::setUVCorners(sVec2* topLeft, sVec2* bottomRight) {
    mTopLeftUV.x = topLeft->x;
    mTopLeftUV.y = topLeft->y;
    mBottomRightUV.x = bottomRight->x;
    mBottomRightUV.y = bottomRight->y;
    mSize.x = bottomRight->x - topLeft->x;
    mSize.y = bottomRight->y - topLeft->y;
}

void cSprite::getUVCorners(sVec2* topLeft, sVec2* bottomRight) {
    if (mFlags & SPRPROP_TILEDFORANIM) {
        u32 row = mFrame / mNumColumns;
        u32 column = mFrame - mNumColumns * row;
        topLeft->x = mTopLeftUV.x + column * mFrameWidth;
        topLeft->y = mTopLeftUV.y + row * mFrameHeight;
        bottomRight->x = topLeft->x + mFrameWidth;
        bottomRight->y = topLeft->y + mFrameHeight;
    } else if (mFlags & SPRPROP_USETEXCOORDS) {
        topLeft->x = mTopLeftUV.x;
        topLeft->y = mTopLeftUV.y;
        bottomRight->x = mBottomRightUV.x;
        bottomRight->y = mBottomRightUV.y;
    } else {
        topLeft->x = topLeft->y = 0.0f;
        bottomRight->x = mWidth;
        bottomRight->y = mHeight;
    }
    if (mFlags & SPRPROP_XMIRRORED) {
        f32 x = topLeft->x;
        topLeft->x = bottomRight->x;
        bottomRight->x = x;
    }
}

void cSprite::crop(sVec2* uvTopLeft, sVec2* uvBottomRight, sVec2* min, sVec2* max) {
    f32 w = mSize.x;
    f32 h = mSize.y;
    f32 left = w * mCrop[0];
    f32 right = w * mCrop[1];
    f32 bottom = h * mCrop[3];
    f32 top = h * mCrop[2];
    f32 x0 = uvTopLeft->x + left;
    f32 y0 = uvTopLeft->y + top;
    f32 x1 = uvTopLeft->x + right;
    f32 y1 = uvTopLeft->y + bottom;
    uvTopLeft->x = x0;
    uvTopLeft->y = y0;
    uvBottomRight->x = x1;
    uvBottomRight->y = y1;
    sVec2 extent = subtract(*max, *min);
    min->x += extent.x * mCrop[0];
    min->y += extent.y * mCrop[2];
    max->x -= extent.x - extent.x * mCrop[1];
    max->y -= extent.y - extent.y * mCrop[3];
}

// whether the frame has run past the loop's end (the wrap below tests through it)
static inline bool pastLoopEnd(const cSprite* sprite, u8 end) {
    return sprite->mFrame > end;
}

void cSprite::animate(f32 dt) {
    if (!(mFlags & SPRPROP_ANIMATE)) {
        return;
    }
    int timerOverFrameTime = (int)(mTimer / mFrameTime);
    int steps = timerOverFrameTime - mFrame;
    mTimer += dt;
    if (mTimer > mLoopTime) {
        mTimer -= mLoopTime;
    }
    if (steps == 0) {
        return;
    }
    if (mFlags & SPRPROP_ANIMATE_RANDOM) {
        u32 frame = randomU32Below(mTotalFrames);
        if (frame == mFrame) {
            mFrame++;
            if (mFrame == mTotalFrames) {
                mFrame = 0;
            }
        } else {
            mFrame = frame;
        }
        return;
    }
    if (mFlags & SPRPROP_LOOPED) {
        if (mFlags & SPRPROP_PINGPONG) {
            for (int i = 0; i != steps; i++) {
                if (mForward) {
                    mFrame++;
                    if (mFrame >= mEndLoop) {
                        mForward = !mForward;
                    }
                } else {
                    mFrame--;
                    if (mFrame <= mStartLoop) {
                        mForward = !mForward;
                    }
                }
            }
        } else {
            mFrame += (u8)steps;
            u8 end = mEndLoop;
            if (pastLoopEnd(this, end)) {
                do {
                    u8 next = mEndLoop;
                    // the frame through its getter
                    mFrame = mStartLoop + (getFrame() - 1 - end);
                    end = next;
                } while (mFrame > end);
            }
        }
    } else {
        mFrame += (u8)steps;
    }
    if (mFrame >= mTotalFrames) {
        mFrame = mTotalFrames - 1;
    }
}

// the renderer's alpha test state is cached in two bytes; it is only set when it changes
inline void setAlphaTest(int enabled) {
    if (gAlphaTestMode != enabled || gAlphaCompareReference != 10) {
        gxSetAlphaCompareMode(enabled, 10);
    }
}

void cSprite::setBlendMode() {
    if (mFlags & SPRPROP_ALPHATEST) {
        setAlphaTest(1);
    } else {
        setAlphaTest(0);
    }
    if (mFlags & SPRPROP_ADDITIVE) {
        drawStateSetBlendMode(2);
    } else if (mFlags & SPRPROP_SUBTRACTIVE) {
        drawStateSetBlendMode(3);
    } else {
        drawStateSetBlendMode(1);
    }
}

void cSprite::drawFrame() {
    if (mpSprite && mpSprite->mLayers[0].mpTexture) {
        textureSetFilters(mpSprite->mLayers[0].mpTexture, 0, 0);
    }
}

void cSprite::setViewTransform(const sVec2* scale, const sVec2* offset) {
    sViewScale.x = scale->x;
    sViewScale.y = scale->y;
    sViewOffset.x = offset->x;
    sViewOffset.y = offset->y;
}

int cScriptSprite::getPool() {
    return 1;
}

void cScriptSprite::endCreate() {
}

cScriptSprite::cScriptSprite() {
    mSprite = 0;
}

cScriptSprite::~cScriptSprite() {
    if (mSprite) {
        delete mSprite;
        mSprite = 0;
    }
}

// ---- reflection statics and property tables ----

// The texture member's definition
inline cTextureResource::cTextureResource(const char* typeName, const char* name, void (*registerFn)(cPropertyDef*),
                                          int offset, int count, int elemSize)
    : cResource(typeName, name, registerFn, offset, count, elemSize) {
}

#define SPRITE_FLAG(flag) cFlagValue(#flag, flag)

// The flags of sSpriteBasetype::properties
static cFlagsDescriptor sSpritePropertyFlags("eSpriteProperty",
    SPRITE_FLAG(SPRPROP_NONE) | SPRITE_FLAG(SPRPROP_ROTATED) | SPRITE_FLAG(SPRPROP_SCALED)
    | SPRITE_FLAG(SPRPROP_TILEDFORANIM) | SPRITE_FLAG(SPRPROP_ALPHATEST) | SPRITE_FLAG(SPRPROP_ANIMATE)
    | SPRITE_FLAG(SPRPROP_LOOPED) | SPRITE_FLAG(SPRPROP_ADDITIVE) | SPRITE_FLAG(SPRPROP_USETEXCOORDS)
    | SPRITE_FLAG(SPRPROP_SCALEDCOORDS) | SPRITE_FLAG(SPRPROP_FRONTEND) | SPRITE_FLAG(SPRPROP_ANIMATE_RANDOM)
    | SPRITE_FLAG(SPRPROP_XMIRRORED) | SPRITE_FLAG(SPRPROP_SUBTRACTIVE) | SPRITE_FLAG(SPRPROP_PINGPONG));

REFLECT_STATICS(sSpriteBasetype, cEntity, sSpriteBasetype::create, cTypeLink(0))

REFLECT_REGISTRAR(sSpriteBasetypeRegistrar, sSpriteBasetypeProperties)

inline sSpriteBasetypeRegistrar::sSpriteBasetypeRegistrar() {
    REFLECT_PROPERTY(cTextureResource, sSpriteBasetype, "cTexture", texture, 1, 4);
    REFLECT_PROPERTY(cSUInt32PropertyDef, sSpriteBasetype, "sUInt32", properties, 1, 4);
    REFLECT_PROPERTY(cSU8ColorPropertyDef, sSpriteBasetype, "sU8Color", colour, 1, 4);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, sSpriteBasetype, "sVectorXZ", tlUV, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, sSpriteBasetype, "sVectorXZ", brUV, 1, 8);
    REFLECT_PROPERTY(cSVectorXZPropertyDef, sSpriteBasetype, "sVectorXZ", scale, 1, 8);

    static cPropertyGroup sAnim(cFxString("anim"), cFxStringBuf("Animation Data"),
                                &sSpriteBasetype::sClass);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSpriteBasetype, "sUInt8", totalFrames, 1, 1);
    REFLECT_PROPERTY(cSFloatPropertyDef, sSpriteBasetype, "sFloat", frameTime, 1, 4);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSpriteBasetype, "sUInt8", numRows, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSpriteBasetype, "sUInt8", numColumns, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSpriteBasetype, "sUInt8", startLoop, 1, 1);
    REFLECT_PROPERTY(cSUInt8PropertyDef, sSpriteBasetype, "sUInt8", endLoop, 1, 1);
    static cPropertyGroupEnd sAnimEnd;
}

REFLECT_STATICS(cSprite, cEntity, cSprite::create, cTypeLink("sSpriteBasetype"))

REFLECT_REGISTRAR(cSpriteRegistrar, sSpriteProperties)

inline cSpriteRegistrar::cSpriteRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cSprite, "sSpriteBasetype", mBase, 1, 4);
}

REFLECT_STATICS(cScriptSprite, cObject, cScriptSprite::create, cTypeLink("cSprite"))

REFLECT_REGISTRAR(cScriptSpriteRegistrar, sScriptSpriteProperties)

inline cScriptSpriteRegistrar::cScriptSpriteRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cScriptSprite, "cSprite", mSprite, 1, 4);
}

const sVec2 kSpriteNoScale = {1.0f, 1.0f};
const sVec2 kSpriteNoRotation = {0.0f, 1.0f};
sVec2 cSprite::sViewScale = {1.0f, 1.0f};
cSprite* cSprite::sSprites[0x400];
void* cSprite::sBaseTypeList;
sSpriteBasetype* cSprite::sBaseTypeTable;
sU8ColorInit cSprite::sDefaultColour(255, 255, 255, 255);
sVec2 cSprite::sViewOffset;
s32 cSprite::sNumSprites;
