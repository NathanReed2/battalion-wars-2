// The list of running tagged effects of an object (cTaggedEffectList) and the camera fade (cCameraFade).
#include "game/cTaggedEffectList.h"
#include "game/cTaggedEffect.h"
#include "game/cTaggedEffectBase.h"
#include "game/cAnimatedModel.h"
#include "game/sNodeTagQuery.h"
#include "game/cLevelSettings.h"
#include "game/cCameraFade.h"
#include "game/cDetectMarker.h"
#include "game/cCamera.h"
#include "game/cWorld.h"
#include "game/cReflectionManager.h"
#include "game/net/sProbe.h"
#include "game/kuju_ps.h"
#include "game/camera_fade_calls.h"
#include "game/scalar_ops.h"
#include "game/vec_ops.h"
#include "game/cHUD.h"
#include "game/net/cGameLoop.h"
#include "game/soundEngine.h"
#include "game/cShoreGrids.h"
#include "game/drawState.h"

// Node tag per effect slot (cTaggedEffectBase** index 0-19): mode 1 (characters) and the other modes
static const u8 sCharacterTagTypes[20] = {0x27, 0x21, 0x29, 0x22, 0x2F, 0xB8, 0xB9, 0xBA, 0xBB, 0x27,
                                     0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27, 0x27};
static const u8 sObjectTagTypes[20] = {'>', '?', '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
                                       'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q'};

cTaggedEffectList::~cTaggedEffectList() {
    clear();
}

void cTaggedEffectList::clear() {
    while (mpHead) {
        cTaggedEffect* effect = mpHead;
        cTaggedEffect* next = effect->mpNext;
        delete effect;
        mpHead = next;
    }
}

// how many nodes of the tree have the tag type (the first `max` go into `nodes`)
static u8 collectTaggedNodes(cModelNode* root, cModelNode** nodes, u8 max, u8 type) {
    sNodeTagQuery query;
    psCutPad(root);
    query.mMaximum = max;
    query.mType = type;
    query.mpNodes = nodes;
    query.mCount = 0;
    query.mpParents = 0;
    modelNodeTreeWalk(root, modelNodeCollectByType, 0, &query);
    return query.mCount;
}

void cTaggedEffectList::createEffects(u8 type, cObject* owner, cModelNode** nodes, u8 count, cTaggedEffectBase* base) {
    if (base) {
        if (base->mAdditionalRadius > mRadius) {
            mRadius = base->mAdditionalRadius;
        }
        for (u8 i = 0; i < count; i++) {
            cTaggedEffect* effect = static_cast<cTaggedEffect*>(base->createEffect(owner, nodes[i]));
            if (effect) {
                effect->mTagType = type;
                effectAttachToNode(effect, nodes[i]);
                add(effect);
            }
        }
        if (base->mChained) {
            createEffects(type, owner, nodes, count, base->mChained);
        }
    }
}

// For each effect base slot the nodes with its tag type get an effect
static inline void attachEffects(cTaggedEffectList* list, cObject* owner, cModelNode* model, cTaggedEffectBase** bases, u32 maximum, u32 mode) {
    cModelNode* nodes[30];
    s16 count = maximum > 20 ? 20 : maximum;
    for (u8 i = 0; i < count; i++) {
        if (!bases[i]) {
            continue;
        }
        if ((i == 1 || i == 3) && mode != 0 && !gLevelSettings->mAllowBreathingAttachment) {
            continue;
        }
        u8 type = mode == 1 ? sCharacterTagTypes[i] : sObjectTagTypes[i];
        u8 found = collectTaggedNodes(model, nodes, 30, type);
        if (found) {
            list->createEffects(type, owner, nodes, found, bases[i]);
        }
    }
}

void cTaggedEffectList::attach(cObject* owner, cModelNode* model, cTaggedEffectBase** bases, u32 maximum, u32 mode) {
    attachEffects(this, owner, model, bases, maximum, mode);
}

void cTaggedEffectList::add(cTaggedEffect* effect) {
    effect->mpNext = mpHead;
    mpHead = effect;
}

void cTaggedEffectList::update(cObject* owner) {
    for (cTaggedEffect* effect = mpHead; effect; effect = effect->mpNext) {
        effect->update(owner);
    }
}

cTaggedEffect* cTaggedEffectList::find(u8 type, cTaggedEffect* start) {
    if (!start) {
        start = mpHead;
    }
    for (; start; start = start->mpNext) {
        if (start->mTagType == type) {
            return start;
        }
    }
    return 0;
}

cTaggedEffect* cTaggedEffectList::findSlot(u32 slot, cTaggedEffect* start) {
    if (slot >= 20) {
        return 0;
    }
    return find(sObjectTagTypes[slot], start);
}

void cTaggedEffectList::stop(cObject* owner) {
    for (cTaggedEffect* effect = mpHead; effect; effect = effect->mpNext) {
        effect->stop(owner);
    }
}

// ---- camera fade ----

static inline cCamera* asCamera(cObjectHeader* object) {
    return object ? static_cast<cCamera*>(object) : 0;
}

// the camera's view
static inline sCameraView* cameraViewOf(cCamera* camera) {
    sCameraView* view = camera->mpView;
    return view;
}

static inline f32 maxOf(f32 a, f32 b) { return maxSelectByReturn(a, b); }
static inline f32 minOf(f32 a, f32 b) { return minSelectByReturn(a, b); }

// while a fade in waits, whether the ground below the camera is loaded
bool cCameraFade::update() {
    if (mState == kFadeIn) {
        sCameraView* view;
        cObjectId id = gCurrentCameraIds[0];
        cCamera* camera = asCamera(cReflectionManager::get().findObject(id));
        if (!camera) {
            mReady = 0;
            return true;
        }
        view = cameraViewOf(camera);
        if (!view) {
            mReady = 0;
            return true;
        }
        sVector4 left;
        sVector4 right;
        sVector4 farRight;
        sVector4 farLeft;
        sWorldRect rect;
        sProbeBody* body = camera->getBody();
        psCopyVec4(&right, &body->mTransform[3]);
        psCopyVec4(&left, &body->mTransform[3]);
        f32 reach = 0.5f * view->mDistance;
        f32 halfFov = view->mFov / 2.0f;
        f32 halfWidth = reach * (f32)tan(halfFov);
        sVector4 side = psScale4XyFirst(*(sVector4*)camera->getBody()->mTransform[0], halfWidth);
        psSubVec3(&left, &left, &side);
        sVector4 side2 = psScale4XyFirst(*(sVector4*)camera->getBody()->mTransform[0], halfWidth);
        psAddVec3(&right, &right, &side2);
        sVector4 sum = psAdd3(right, psScale4XyFirst(*(sVector4*)camera->getBody()->mTransform[2], reach));
        psCopyVec4(&farRight, &sum);
        psCopyVec4(&farLeft, &psAdd3(left, psScale4ZwOwn(*(sVector4*)camera->getBody()->mTransform[2], reach)));
        rect.mMinX = minOf(minOf(left.x, right.x), minOf(farRight.x, farLeft.x));
        rect.mMaxX = maxOf(maxOf(left.x, right.x), maxOf(farRight.x, farLeft.x));
        rect.mMinZ = minOf(minOf(left.z, right.z), minOf(farRight.z, farLeft.z));
        rect.mMaxZ = maxOf(maxOf(left.z, right.z), maxOf(farRight.z, farLeft.z));
        if (rect.mMinX <= -2048.0f) {
            rect.mMinX = -2047.9f;
        }
        if (rect.mMinZ <= -2048.0f) {
            rect.mMinZ = -2047.9f;
        }
        if (rect.mMaxX >= 2048.0f) {
            rect.mMaxX = 2047.9f;
        }
        if (rect.mMaxZ >= 2048.0f) {
            rect.mMaxZ = 2047.9f;
        }
        if (worldAreCellsLoadedInRect(gWorld, &rect) || gGameTime > mTimeout) {
            mReady = 1;
        } else {
            mReady = 0;
        }
    } else {
        mReady = 1;
    }
    return true;
}

void cCameraFade::draw() {
    switch (mState) {
    case kFadeNone:
        break;
    case kFadeHeld: {
        sU8Color colour;
        colour = mColour;
        drawQuad(colour);
        break;
    }
    case kFadeFlash:
        drawFlash();
        break;
    case kFadeIn:
        if (mReady) {
            drawFadeIn();
        } else {
            sU8Color colour;
            colour = mColour;
            drawQuad(colour);
        }
        break;
    case kFadeOut:
        drawFadeOut();
        break;
    }
}

// stores the frames of a fade of `seconds` (at least 1)
static inline void setFrames(u16& field, f32 seconds) {
    f32 rate = gFrameRate;
    f32 scaled = seconds * rate;
    u16 frames = (u16)scaled;
    field = frames;
    if (frames == 0) {
        field = frames + 1;
    }
}

bool cCameraFade::flash(const sU8Color* colour, f32 secondsIn, f32 secondsOut, u8 priority) {
    if (mState == kFadeNone || (priority >= mPriority && mState == kFadeFlash)) {
        setFrames(mDuration, secondsIn);
        setFrames(mDuration2, secondsOut);
        mColour = *colour;
        mFlags &= ~1;
        mFrame = 0;
        mAlphaRate = (f32)mColour.a / (f32)mDuration;
        mState = kFadeFlash;
        mPriority = priority;
        return true;
    }
    return false;
}

bool cCameraFade::fadeIn(const sU8Color* colour, f32 seconds) {
    if (mState == kFadeNone || mState == kFadeHeld || mState == kFadeFlash) {
        mReady = 0;
        mColour = *colour;
        setFrames(mDuration, seconds);
        mFrame = 0;
        mAlphaRate = -((f32)colour->a / (f32)mDuration);
        mState = kFadeIn;
        f32 now = gGameTime;
        mTimeout = 5.0f + now;
        cObjectId id = gCurrentCameraIds[0];
        cCamera* camera = asCamera(cReflectionManager::get().findObject(id));
        if (camera && !(camera->mFlags & 4)) {
            for (int i = 0; i < 4; i++) {
                if (hudGetByPlayerIndex(i)) {
                    hudSetComponentsRenderEnabled(hudGetByPlayerIndex(i), 1, -1);
                }
            }
            cDetectMarker::setVisible(1);
        } else if (camera) {
            for (int i = 0; i < 4; i++) {
                if (hudGetByPlayerIndex(i)) {
                    hudSetComponentsRenderEnabled(hudGetByPlayerIndex(i), 0, 2);
                }
            }
            cDetectMarker::setVisible(1);
        }
        mVolumeRate = 1.0f / (f32)mDuration;
        return true;
    }
    return false;
}

bool cCameraFade::fadeOut(const sU8Color* colour, f32 seconds) {
    if (mState == kFadeNone) {
        mColour = *colour;
        setFrames(mDuration, seconds);
        mFrame = 0;
        mAlphaRate = (f32)mColour.a / (f32)mDuration;
        mState = kFadeOut;
        mVolume = 1.0f;
        mVolumeRate = -mVolume / (f32)mDuration;
        return true;
    }
    if (mState == kFadeIn || mState == kFadeFlash) {
        f32 left = 1.0f - (f32)mFrame / (f32)mDuration;
        left = clampInPlace(left, 0.0f, 1.0f);
        mColour = *colour;
        setFrames(mDuration, seconds);
        mFrame = (int)(left * (f32)mDuration);
        int next = mFrame + 1;
        if (next < mDuration) {
            mFrame = next;
        }
        mAlphaRate = (f32)mColour.a / (f32)mDuration;
        mState = kFadeOut;
        mVolume = 1.0f;
        mVolumeRate = -mVolume / (f32)mDuration;
        return true;
    }
    return false;
}

void cCameraFade::drawFlash() {
    if (mFrame >= mDuration + mDuration2) {
        mState = kFadeNone;
        return;
    }
    sU8Color colour;
    colour.r = mColour.r;
    colour.g = mColour.g;
    colour.b = mColour.b;
    if (mFlags & 1) {
        f32 base = (f32)mColour.a;
        f32 elapsed = (f32)(mFrame - mDuration);
        f32 alpha = mAlphaRate * elapsed + base;
        colour.a = (u8)clampInPlace(alpha, 0.0f, 255.0f);
        drawQuad(colour);
        mFrame++;
    } else {
        f32 alpha = mAlphaRate * (f32)mFrame;
        colour.a = (u8)clampInPlace(alpha, 0.0f, 255.0f);
        drawQuad(colour);
        mFrame++;
        if (mFrame >= mDuration) {
            mFlags |= 1;
            mAlphaRate = -((f32)mColour.a / (f32)mDuration2);
        }
    }
}

void cCameraFade::drawFadeIn() {
    sU8Color colour;
    colour.r = mColour.r;
    colour.g = mColour.g;
    colour.b = mColour.b;
    f32 base = (f32)mColour.a;
    f32 alpha = base + mAlphaRate * (f32)mFrame;
    colour.a = (u8)clampByOd(alpha, 0.0f, 255.0f);
    drawQuad(colour);
    u16 frame = mFrame + 1;
    mFrame = frame;
    if (frame >= mDuration) {
        mState = kFadeNone;
        soundSetVolume(mVolume);
    } else if (mVolumeRate > 0.0f) {
        f32 volume = mVolumeRate * (f32)frame;
        soundSetVolume(clampBySelects(volume, 0.0f, mVolume));
    }
}

void cCameraFade::drawFadeOut() {
    sU8Color colour;
    colour.r = mColour.r;
    colour.g = mColour.g;
    colour.b = mColour.b;
    f32 alpha = mAlphaRate * (f32)mFrame;
    colour.a = (u8)clampInPlace(alpha, 0.0f, 255.0f);
    drawQuad(colour);
    bool running = !gameIsPaused();
    if (running) {
        mFrame++;
    }
    if (mFrame >= mDuration) {
        mState = kFadeHeld;
        for (int i = 0; i < 4; i++) {
            if (hudGetByPlayerIndex(i)) {
                hudSetComponentsRenderEnabled(hudGetByPlayerIndex(i), 0, -1);
            }
        }
        cDetectMarker::setVisible(0);
        soundSetVolume(0.0f);
    } else if (mVolumeRate < 0.0f) {
        f32 zero = 0.0f;
        f32 volume = mVolume;
        volume += mVolumeRate * (f32)mFrame;
        soundSetVolume(clampInPlace(volume, zero, mVolume));
    }
}

// a quad over the whole screen
void drawQuad(sU8Color colour) {
    s16 topLeft[2];
    s16 bottomRight[2];
    screenGetCorners(topLeft, bottomRight);
    drawStateSetBlendMode(1);
    draw2dFillRect(topLeft, bottomRight, (u16)gDrawLayerCount, (const u8*)&colour);
}

void cCameraFade::clear() {
    mState = kFadeNone;
    mVolume = 1.0f;
    soundSetVolume(mVolume);
}

// (static initialiser)
inline cCameraFade::cCameraFade() : mAlpha(0x80), mState(kFadeNone), mPriority(0), mReady(0), mVolume(1.0f) {
}

inline void cCameraFade::operator delete(void*) {
}

inline cCameraFade::~cCameraFade() {
}

cCameraFade gCameraFade;
