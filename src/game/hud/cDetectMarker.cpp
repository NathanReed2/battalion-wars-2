// The markers the HUD draws over the objects the player can pick: cDetectList (the entries) and cDetectMarker (the markers).
#include "game/cDetectList.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cDetectMarker.h"
#include "game/cSprite.h"
#include "game/cObject.h"
#include "game/net/sProbe.h"
#include "game/sVector4.h"
#include "game/cProbeHit.h"
#include "game/sU8ColorAligned.h"
#include "game/cFreelist.h"
#include "game/cFlagsDescriptor.h"
#include "game/sprite_calls.h"
#include "game/camera_fade_calls.h"          // not script_calls.h
#include "game/net/cGameLoop.h"
#include "game/drawState.h"

// ---- statics ----

cFreelist* cDetectList::sPool;
cDetectList* cDetectList::sHead;
s32 cDetectList::sCount;

f32 cDetectMarker::sAppearTime = 0.3f;
f32 cDetectMarker::sAppearAngle = 1.5707964f;       // pi / 2
f32 cDetectMarker::sShrinkTime = 0.3f;
f32 cDetectMarker::sShrinkStartScale = 21.735f;
f32 cDetectMarker::sShrinkAngle = 1.5707964f;       // pi / 2
f32 cDetectMarker::sDistanceWeight = 0.5f;
f32 cDetectMarker::sWeightWeight = 0.5f;
f32 cDetectMarker::sFarDistance = 83.3f;

u8 cDetectMarker::sFlags;
cDetectMarker* cDetectMarker::sCurrent;
cFreelist* cDetectMarker::sPool;
cSprite* cDetectMarker::sActiveSprite;
cSprite* cDetectMarker::sIdleSprite;
cDetectMarker* cDetectMarker::sHead;
f32 cDetectMarker::sStartScale;

// ---- slots of cObject that return 0 (shared with other classes' vtables) ----

// (cObject slot 28)
extern "C" int isTankCrushable__7cObjectFv() {
    return 0;
}

// (cObject slot 25)
extern "C" int getHitTestInterface__7cObjectFv() {
    return 0;
}

// (cObject slot 23)
extern "C" int getRenderable__7cObjectFv() {
    return 0;
}

// (cObject slot 24)
extern "C" int getRenderableBase__7cObjectFv() {
    return 0;
}

// (cObject slot 19)
extern "C" int getTransformBody__7cObjectFv() {
    return 0;
}

cSVectorXZPropertyDef::~cSVectorXZPropertyDef() {
}

// ---- cDetectList ----

// the freelist name of the function that created sPool
extern const char sDetectListFreelistName[];
const char sDetectListFreelistName[] = "cDetectList";
extern const f32 gDetectMarkerZero;
const f32 gDetectMarkerZero = 0.0f;   // no code reads it

void cDetectList::operator delete(void* entry) {
    freelistRelease(sPool, entry);
}

cDetectList::~cDetectList() {
    if (mNext) {
        mNext->mPrev = mPrev;
    }
    if (mPrev) {
        mPrev->mNext = mNext;
    } else {
        sHead = mNext;
    }
    sCount--;
}

void cDetectList::destroy(cDetectList* entry) {
    delete entry;
}

void cDetectList::clear() {
    if (sPool) {
        freelistForEach(sPool, (cFreelistVisitor)destroy, 0);
        freelistDestroy(sPool, 1);
        sPool = 0;
    }
    sHead = 0;
}

void cDetectList::deleteAll() {
    cDetectList* entry = sHead;
    while (entry) {
        delete entry;
        entry = sHead;
    }
}

cDetectList* cDetectList::find(const s32& id) {
    for (cDetectList* entry = sHead; entry; entry = entry->mNext) {
        if (id == entry->mTarget) {
            return entry;
        }
    }
    return 0;
}

// ---- cDetectMarker ----

static const f32 PI = 3.1415927f;

// cSprite's rotation setter and sVec2's rotation
static inline void setRotation(cSprite* sprite, const sVec2& rotation) {
    sprite->mRotation = rotation;
    if (sprite->mRotation.x == kSpriteNoRotation.x && sprite->mRotation.y == kSpriteNoRotation.y) {
        sprite->mFlags &= ~SPRPROP_ROTATED;
    } else {
        sprite->mFlags |= SPRPROP_ROTATED;
    }
}

// cSprite members: scale (1, 1) and rotation (0, 1) without the comparison setScale makes
static inline void resetScale(cSprite* sprite) {
    sprite->mScale = kSpriteNoScale;
    sprite->mFlags &= ~SPRPROP_SCALED;
}

static inline void resetRotation(cSprite* sprite) {
    sprite->mRotation = kSpriteNoRotation;
    sprite->mFlags &= ~SPRPROP_ROTATED;
}

static inline void restartAnimation(cSprite* sprite) {
    sprite->mFrame = 0;
    sprite->mTimer = 0.0f;
}

// cSprite's colour as a word-copied value, and its setter (with sU8Color word-aligned)
static inline sU8ColorAligned getColour(const cSprite* sprite) {
    return *(const sU8ColorAligned*)&sprite->mColour;
}

static inline void setColour(cSprite* sprite, sU8ColorAligned colour) {
    sprite->mColour = colour;
}

static inline void rotate(sVec2& v, f32 angle) {
    f32 s = (f32)sin(angle);
    f32 c = (f32)cos(angle);
    f32 x = v.x;
    f32 y = v.y;
    v.x = c * x - s * y;
    v.y = s * x + c * y;
}

inline void cDetectMarker::setEntry(const cDetectList* entry) {
    mTarget = entry->mTarget;
    f32 weight = entry->mWeight;
    mPriority = sWeightWeight * weight;
    f32 nearness;
    if (entry->mDistance > sFarDistance) {
        nearness = 1.0f;
    } else {
        nearness = entry->mDistance / sFarDistance;
    }
    mPriority += nearness * sDistanceWeight;
    mKind = entry->mKind;
}

inline cDetectMarker::cDetectMarker(const cDetectList* entry) {
    mPrev = 0;
    mTarget = gNoObject[0];
    mState = 1;
    mFlags = MARKER_TARGET | MARKER_MOVE;
    mFrame = 0;
    setEntry(entry);
    if (mpSprite && sIdleSprite) {
        mpSprite->copyFrom(sIdleSprite);
    }
    if (sHead) {
        sHead->mPrev = this;
    }
    mNext = sHead;
    sHead = this;
}

void cDetectMarker::destroy(cDetectMarker* marker) {
    delete marker;
}

void cDetectMarker::shutdown() {
    if (sPool) {
        freelistForEach(sPool, (cFreelistVisitor)destroy, 0);
        freelistDestroy(sPool, 1);
        sPool = 0;
    }
    sHead = 0;
    sCurrent = 0;
    cDetectList::clear();
}

void cDetectMarker::update() {
    cDetectMarker* next;
    for (cDetectMarker* marker = sHead; marker; marker = next) {
        next = marker->mNext;
        if (!marker->updateOne()) {
            delete marker;
        }
    }
    for (cDetectList* entry = cDetectList::sHead; entry; entry = entry->mNext) {
        new cDetectMarker(entry);
    }
    cDetectList::deleteAll();
    if (!sCurrent) {
        cDetectMarker* best = findBest();
        if (best) {
            best->activate();
        }
    }
    if ((sFlags & TF_SELECTDOWN) && !(sFlags & TF_FIREPRESSED)) {
        sFlags |= TF_TOGGLE;
    }
    u8 flags = sFlags;
    sFlags &= ~TF_SELECTDOWN;
    if (flags & TF_TOGGLE) {
        sFlags &= (u8)~TF_TOGGLE;
        if (sCurrent) {
            if (sCurrent->mNext) {
                sCurrent->mNext->activate();
            } else if (sHead != sCurrent) {
                sHead->activate();
            }
        }
    }
}

cDetectMarker* cDetectMarker::findBest() {
    cDetectMarker* best = 0;
    f32 highest = 0.0f;
    for (cDetectMarker* marker = sHead; marker; marker = marker->mNext) {
        if (marker->mPriority > highest) {
            highest = marker->mPriority;
            best = marker;
        }
    }
    return best;
}

void cDetectMarker::setVisible(int visible) {
    if (visible) {
        sFlags &= ~TF_INVISIBLE;
    } else {
        sFlags |= TF_INVISIBLE;
    }
}

void cDetectMarker::drawAll() {
    if (!(sFlags & TF_INVISIBLE)) {
        for (cDetectMarker* marker = sHead; marker; marker = marker->mNext) {
            marker->draw();
        }
        drawStateSetBlendMode(1);
    }
}

// one frame of the sprite's scale and rotation (states 1 and 4)
inline void cDetectMarker::stepSprite() {
    f32 angle = mRotationStep;
    sVec2 rotation = mpSprite->mRotation;
    sVec2 scale = mpSprite->mScale;
    scale.x += mScaleStep;
    scale.y += mScaleStep;
    rotate(rotation, angle);
    mpSprite->setScale(scale);
    setRotation(mpSprite, rotation);
}

int cDetectMarker::updateOne() {
    sU8ColorAligned colour;
    if (mFlags & MARKER_DONE) {
        return 0;
    }
    cDetectList* entry = cDetectList::find((s32)mTarget);
    cObject* target = objectFindLiveById(&mTarget);
    if (entry && target) {
        if (!(mFlags & MARKER_TARGET)) {
            setState(1);
        }
        setEntry(entry);
        delete entry;
    } else {
        if (mFlags & MARKER_TARGET) {
            setState(2);
            mFlags &= ~MARKER_TARGET;
        }
        if (entry) {
            delete entry;
        }
    }
    switch (mState) {
    case 1:
        if (mFrame >= mDuration) {
            resetScale(mpSprite);
            resetRotation(mpSprite);
            setState(3);
        } else {
            stepSprite();
        }
        break;
    case 2:
        mFlags |= MARKER_DONE;
        break;
    case 4:
        if (mFrame >= mDuration) {
            sU8ColorAligned opaque;
            colour = getColour(mpSprite);
            opaque.r = colour.r;
            opaque.g = colour.g;
            opaque.b = colour.b;
            opaque.a = mAlpha;
            setColour(mpSprite, opaque);
            resetScale(mpSprite);
            resetRotation(mpSprite);
            if (mpSprite->mFlags & SPRPROP_TILEDFORANIM) {
                mpSprite->mFlags |= SPRPROP_ANIMATE;
            }
            setState(5);
        } else {
            stepSprite();
            sU8ColorAligned faded;
            f32 step = mAlphaStep;
            colour = getColour(mpSprite);
            faded.r = colour.r;
            faded.g = colour.g;
            faded.b = colour.b;
            faded.a = colour.a + (u8)step;
            setColour(mpSprite, faded);
        }
        break;
    case 6:
        if (mFlags & MARKER_TARGET) {
            setState(3);
        } else {
            setState(2);
        }
        break;
    }
    if (mFlags & MARKER_TARGET) {
        sProbeBody* body = target->getBody();
        mpSprite->setPosition2D(*(const sVector4*)body->mTransform[3], 0);
        mFlags &= (u8)~MARKER_MOVE;
    }
    mFrame++;
    return 1;
}

void cDetectMarker::setState(int state) {
    mState = state;
    mFrame = 0;
    switch (mState) {
    case 1: {
        f32 rate = gFrameRate;
        f32 frames = sAppearTime * rate;
        mDuration = (u32)frames;
        mScaleStep = -(sStartScale - 1.0f) / frames;
        mRotationStep = sAppearAngle / frames;
        sVec2 pair;    // the scale, then the rotation
        pair.x = sStartScale;
        pair.y = sStartScale;
        mpSprite->setScale(pair);
        pair.x = kSpriteNoRotation.x;
        pair.y = kSpriteNoRotation.y;
        rotate(pair, 2.0f * PI - sAppearAngle);
        setRotation(mpSprite, pair);
        mpSprite->mFlags &= ~SPRPROP_ANIMATE;
        restartAnimation(mpSprite);
        break;
    }
    case 4: {
        f32 rate = gFrameRate;
        f32 frames = sShrinkTime * rate;
        mDuration = (u32)frames;
        mScaleStep = -(sShrinkStartScale - 1.0f) / frames;
        mRotationStep = sShrinkAngle / frames;
        sVec2 pair;    // the scale, then the rotation
        pair.x = sShrinkStartScale;
        pair.y = sShrinkStartScale;
        mpSprite->setScale(pair);
        pair.x = kSpriteNoRotation.x;
        pair.y = kSpriteNoRotation.y;
        rotate(pair, 2.0f * PI - sShrinkAngle);
        setRotation(mpSprite, pair);
        sU8ColorAligned clear;
        sU8ColorAligned colour = getColour(mpSprite);
        clear.r = colour.r;
        clear.g = colour.g;
        clear.b = colour.b;
        mAlpha = colour.a;
        mAlphaStep = (f32)mAlpha / frames;
        clear.a = 0;
        setColour(mpSprite, clear);
        mpSprite->mFlags &= ~SPRPROP_ANIMATE;
        restartAnimation(mpSprite);
        break;
    }
    case 6:
        mpSprite->mFlags &= ~SPRPROP_ANIMATE;
        restartAnimation(mpSprite);
        break;
    }
}

void cDetectMarker::draw() {
    if (!(mFlags & MARKER_MOVE)) {
        mpSprite->draw(1, 1, 0);
    }
}

void cDetectMarker::activate() {
    if (sCurrent) {
        if (sCurrent != this) {
            sCurrent->deactivate();
        } else {
            return;
        }
    }
    mpSprite = sActiveSprite;
    mpSprite->init();
    mpSprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    sCurrent = this;
    setState(4);
}

void cDetectMarker::deactivate() {
    sCurrent = 0;
    mpSprite = sIdleSprite;
    mpSprite->copyFrom(sIdleSprite);
    mpSprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
    setState(6);
}

// ---- static initialiser: the flags type of cDetectMarker::sFlags ----

#define TF_FLAG(flag) cFlagValue(#flag, flag)

static cFlagsDescriptor sStaticFlags("eStaticFlag",
    TF_FLAG(TF_NONE) | TF_FLAG(TF_SELECTDOWN) | TF_FLAG(TF_FIREPRESSED) | TF_FLAG(TF_TOGGLE) | TF_FLAG(TF_INVISIBLE));
