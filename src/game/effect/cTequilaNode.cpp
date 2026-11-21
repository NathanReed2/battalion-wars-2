// The Tequila effect graph's node classes,
// the vector helpers the effect code uses, and the helpers of the trail and sprite nodes.
#include "game/cTequilaNode.h"
#include "game/cTequilaSimpleSprite.h"
#include "game/cTequilaEmitter.h"
#include "game/cTequilaModifier.h"
#include "game/cTequilaSelector.h"
#include "game/cTequilaColourRange.h"
#include "game/cTequilaTimeline.h"
#include "game/cTequilaShape.h"
#include "game/cTequilaPomPom.h"
#include "game/cTequilaTrail.h"
#include "game/cTequilaMover.h"
#include "game/cTequilaFunction.h"
#include "game/cTequilaMesh.h"
#include "game/cTequilaFrameOfReference.h"
#include "game/cTequilaProcMesh.h"
#include "game/cTequilaCommand.h"
#include "game/gNoObject.h"
#include "game/cGroundProbe.h"
#include "game/cParticleInterface.h"
#include "game/cHandleBase.h"
#include "game/cEffectHandle.h"
#include "game/drawState.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/net/libc.h"
#include "game/sTequilaFrame.h"
#include "game/sTequilaAxes.h"
#include "game/sTequilaNodeArray.h"
#include "game/sTequilaTrail.h"
#include "game/sTequilaParam.h"
#include "game/tequila.h"
#include "game/tequilaCalls.h"
#include "game/tequilaFile.h"
#include "game/tequilaNew.h"
#include "game/msl_math_calls.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"
#include "game/scalar_ops.h"
#include "game/tequilaParticleDepth.h"
#include "game/fxMath.h"

extern "C" {
double exp(double);              // MSL's <math.h>, which the game cannot include
double log(double);
}

int gTequilaModeFilterMode;
int gTequilaFlaggedNodesOnly;
s32 gTequilaParticlePhaseCounter[2];

extern "C" {

bool tequilaNodeIsDrawnInCurrentMode(const cTequilaNode* node) {
    return (node->mDrawFlags & (1 << gDrawMode)) != 0;
}

bool tequilaNodeIsEmitterTimelineOrFrame(cTequilaNode* node) {
    switch (node->getType()) {
    case 1:
    case 8:
    case 11:
    case 13:
    case 14:
    case 15:
        return false;
    case 2:
    case 6:
    case 12:
        return true;
    }
    return false;
}

void tequilaSetModeFilter(int a, int b) {
    gTequilaModeFilterMode = b;
    gTequilaModeFilterCompare = a;
}

void tequilaNodeSetMode(cTequilaNode* node, int mode) {
    node->mMode = mode;
}

void tequilaNodeSetDrawFlagsFromMode(cTequilaNode* node, int mode) {
    switch (mode) {
    case 0:
        node->mDrawFlags = 1;
        break;
    case 1:
        node->mDrawFlags = 2;
        break;
    case 2:
        node->mDrawFlags = 4;
        break;
    case 3:
        node->mDrawFlags = 8;
        break;
    default:
        node->mDrawFlags = 4;
        break;
    }
}

}

void cTequilaNode::markRenderInReflection() {
    mMarkFlags |= 8;
}

void cTequilaNode::setMode(int mode) {
    tequilaNodeSetMode(this, mode);
}

// the mode goes to the four children
void cTequilaSelector::setMode(int mode) {
    tequilaNodeSetMode(this, mode);
    for (u32 i = 0; i < 4; i++) {
        if (mpChildren[i]) {
            mpChildren[i]->setMode(mode);
        }
    }
}

void cTequilaSelector::markRenderInReflection() {
    mMarkFlags |= 8;      // the base default's flag, set here
    for (u32 i = 0; i < 4; i++) {
        if (mpChildren[i]) {
            mpChildren[i]->markRenderInReflection();
        }
    }
}

void cTequilaTimeline::setMode(int mode) {
    tequilaNodeSetMode(this, mode);
    for (u32 i = 0; i < mCount; i++) {
        if (mEntries[i].mpNode) {
            mEntries[i].mpNode->setMode(mode);
        }
    }
}

void cTequilaTimeline::markRenderInReflection() {
    mMarkFlags |= 8;      // the base default's flag, set here
    for (u32 i = 0; i < mCount; i++) {
        if (mEntries[i].mpNode) {
            mEntries[i].mpNode->markRenderInReflection();
        }
    }
}

void cTequilaTrail::setMode(int mode) {
    tequilaNodeSetMode(this, mode);
    if (mpColourRange) {
        mpColourRange->setMode(mode);
    }
    if (mpImpactSpawnee) {
        mpImpactSpawnee->setMode(mode);
    }
}

void cTequilaTrail::markRenderInReflection() {
    mMarkFlags |= 8;      // the base default's flag, set here
    if (mpColourRange) {
        mpColourRange->markRenderInReflection();
    }
    if (mpImpactSpawnee) {
        mpImpactSpawnee->markRenderInReflection();
    }
}

void cTequilaFrameOfReference::setMode(int mode) {
    tequilaNodeSetMode(this, mode);
    if (mpInitial) {
        mpInitial->setMode(mode);
    }
    if (mpDeath) {
        mpDeath->setMode(mode);
    }
    if (mpMover) {
        mpMover->setMode(mode);
    }
}

void cTequilaFrameOfReference::markRenderInReflection() {
    mMarkFlags |= 8;      // the base default's flag, set here
    if (mpInitial) {
        mpInitial->markRenderInReflection();
    }
    if (mpDeath) {
        mpDeath->markRenderInReflection();
    }
    if (mpMover) {
        mpMover->markRenderInReflection();
    }
}

void cTequilaEmitter::setMode(int mode) {
    if (mpParticleDescriptor) {
        mpParticleDescriptor->setMode(mode);
    }
}

void cTequilaEmitter::markRenderInReflection() {
    if (mpParticleDescriptor) {
        mpParticleDescriptor->markRenderInReflection();
    }
}

// the larger of two
static inline f32 maxOf(f32 a, f32 b) {
    return a - b >= 0.0f ? a : b;
}

// a value read again from memory
template <class T> static inline T valueOf(const T& value) { return value; }

// A parameter's value at a time: its node's value, or the constant (tequilaEvaluateParam is its out-of-line copy)
static inline f32 valueAt(sTequilaParam* param, sTequilaParticle* particle, f32 time) {
    if (param->mpNode) {
        return tequilaEvaluateDrivenParam(param, particle, param->mpNode, time);
    }
    return param->mfValue;
}

// The effect code's own generator: the next value in [0, 1) (the top 28 bits)
static inline f32 randomUnit() {
    gTequilaRandomSeed = gTequilaRandomSeed * 1664525 + 1013904223;
    return 3.7252903e-9f * (f32)(gTequilaRandomSeed >> 4);
}

// A random number in (-range, range) (tequilaRandomInRange is its out-of-line copy).
static inline f32 randomIn(f32 range) {
    return 2.0f * (range * randomUnit()) - range;
}

// out = (row 0 . v, row 1 . v, row 2 . v)
static inline void dotRows(sVector4* out, const sVector4* rows, const sVector4* v) {
    psDotRows3Store(out, rows, v);
}

// a turn by the rows; tequilaRowsTransformVector is its out-of-line copy
static inline void rowsDot(sVector4* out, const sVector4* rows, const sVector4* v) {
    dotRows(out, rows, v);
}

// v moved by the frame's translation
static inline void addTranslation(sVector4* v, const sTequilaFrame* frame) {
    psAddVec3(v, v, &frame->mTranslation);
}

// addTranslation with v's z read through a pointer of its own
static inline void addTranslationAzPtr(sVector4* v, const sTequilaFrame* frame) {
    psAddVec3AzPtr(v, v, &frame->mTranslation);
}

// What a Function node (type 10) makes of a parameter: its kind (mParamFunction) applied to time * a + b, scaled and offset by
// mParamA / mParamD, then folded into [-1, 1] by its wrap mode (mClip); the three copies in tequilaEvaluateDrivenParam are this inline
static inline f32 functionValue(const sTequilaParam* param, sTequilaParticle* particle, cTequilaFunction* fn, f32 time) {
    u32 wrap = fn->mClip;
    u32 kind = fn->mParamFunction;
    f32 x = time * valueAt(&fn->mParamB, particle, time) + valueAt(&fn->mParamC, particle, time);
    switch (kind) {
    case 1:
        x = x * x;
        break;
    case 2:
        x = (f32)exp(x);
        break;
    case 3:
        x = mathSine(x);
        break;
    case 4:
        x = mathCosine(x);
        break;
    case 5:
        if (x != 0.0f) {
            x = 1.0f / x;
        }
        break;
    case 6:
        x = (f32)log(x);
        break;
    case 7:
        x = randomIn(1.0f);
        break;
    case 8:
        if (particle) {
            x = particle->mRandom;
        } else {
            x = 1.0f;
        }
        break;
    }
    f32 y = x * valueAt(&fn->mParamA, particle, time) + valueAt(&fn->mParamD, particle, time);
    switch (wrap) {
    case 0:
        if (y > 1.0f) {
            y = 1.0f;
        }
        if (y < -1.0f) {
            y = -1.0f;
        }
        break;
    case 1:
        if (y > -1.0f) {
            y = (f32)fmod(1.0f + y, 2.0) - 1.0f;
        } else {
            y = -((f32)fmod(1.0f + -y, 2.0) - 1.0f);
        }
        break;
    }
    return param->mfValue * y;
}

extern "C" {

// mode (mMode) 0: time as given; 1: point of the particle's looping life; 2: one of the frame's intensity channels; else the constant
f32 tequilaEvaluateDrivenParam(sTequilaParam* param, sTequilaParticle* particle, cTequilaNode* node, f32 time) {
    cTequilaFunction* fn = static_cast<cTequilaFunction*>(node);
    switch (param->mMode) {
    case 0:
        return functionValue(param, particle, fn, time);
    case 1: {
        f32 period = param->mfPeriod;
        f32 at = gTequilaParticleSystem.mTime;            // the engine's time
        f32 elapsed = at - particle->mBirthTime;
        if (param->mRandomPhase && particle) {
            elapsed -= particle->mRandom * period;
        }
        return functionValue(param, particle, fn, period == 0.0f ? 0.0f : (f32)fmod(elapsed, period) / period);
    }
    case 2:
        if (particle && particle->mpFrame) {
            return functionValue(param, particle, fn, particle->mpFrame->mIntensity[param->mChannel]);
        }
        return param->mfValue;
    case 3:
        return param->mfValue;
    default:
        return param->mfValue;
    }
}

f32 tequilaEvaluateParam(sTequilaParam* param, sTequilaParticle* particle, f32 time) {
    return valueAt(param, particle, time);
}

f32 tequilaRandomInRange(f32 range) {
    return randomIn(range);
}

// the particle comes last (the callers' argument order)
f32 tequilaEvaluateParamOverDuration(sTequilaParam* param, f32 elapsed, f32 duration, sTequilaParticle* particle) {
    if (duration == 0.0f) {
        if (param->mpNode) {
            return tequilaEvaluateDrivenParam(param, particle, param->mpNode, 0.0f);
        }
        return param->mfValue;
    }
    if (param->mpNode) {
        return tequilaEvaluateDrivenParam(param, particle, param->mpNode, (duration - elapsed) / duration);
    }
    return param->mfValue;
}

// the fractions are written into time with /=
// mColourMode 1: one colour, 2: two keys, else three keys (the middle at fraction mfTransitionPoint); mUseTransition: channels driven by nodes, read one by one
void tequilaColourRangeEvaluate(cTequilaColourRange* range, u8* out, sTequilaParticle* particle, f32 time) {
    sTequilaColourKey* first = &range->mKey0;
    sTequilaColourKey* last = &range->mKey1;
    sTequilaColourKey* middle = &range->mKey2;
    if (range->mColourMode > 0) {
        if (range->mColourMode == 1) {
            *(u32*)out = range->mConstantColour;
        } else if (range->mColourMode == 2) {
            if (time == 0.0f) {
                *(u32*)out = first->mColour;
            } else if (time == 1.0f) {
                *(u32*)out = last->mColour;
            } else {
                tequilaColourBlend(out, (u8*)&first->mColour, (u8*)&last->mColour, time);
            }
        } else if (time < range->mfTransitionPoint) {
            time /= range->mfTransitionPoint;
            tequilaColourBlend(out, (u8*)&first->mColour, (u8*)&middle->mColour, time);
        } else {
            time = (time - range->mfTransitionPoint) / (1.0f - range->mfTransitionPoint);
            tequilaColourBlend(out, (u8*)&middle->mColour, (u8*)&last->mColour, time);
        }
    } else if (range->mUseTransition) {
        if (time < range->mfTransitionPoint) {
            time /= range->mfTransitionPoint;
            f32 u = 1.0f - time;
            f32 a = valueAt(&first->mRed, particle, time);
            f32 b = valueAt(&middle->mRed, particle, time);
            out[0] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&first->mGreen, particle, time);
            b = valueAt(&middle->mGreen, particle, time);
            out[1] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&first->mBlue, particle, time);
            b = valueAt(&middle->mBlue, particle, time);
            out[2] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&first->mAlpha, particle, time);
            b = valueAt(&middle->mAlpha, particle, time);
            out[3] = (u8)(255.0f * (u * a + time * b));
        } else {
            time = (time - range->mfTransitionPoint) / (1.0f - range->mfTransitionPoint);
            f32 u = 1.0f - time;
            f32 a = valueAt(&middle->mRed, particle, time);
            f32 b = valueAt(&last->mRed, particle, time);
            out[0] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&middle->mGreen, particle, time);
            b = valueAt(&last->mGreen, particle, time);
            out[1] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&middle->mBlue, particle, time);
            b = valueAt(&last->mBlue, particle, time);
            out[2] = (u8)(255.0f * (u * a + time * b));
            a = valueAt(&middle->mAlpha, particle, time);
            b = valueAt(&last->mAlpha, particle, time);
            out[3] = (u8)(255.0f * (u * a + time * b));
        }
    } else if (range->mUseEnd) {
        f32 u = 1.0f - time;
        f32 a = valueAt(&first->mRed, particle, time);
        f32 b = valueAt(&last->mRed, particle, time);
        out[0] = (u8)(255.0f * (u * a + time * b));
        a = valueAt(&first->mGreen, particle, time);
        b = valueAt(&last->mGreen, particle, time);
        out[1] = (u8)(255.0f * (u * a + time * b));
        a = valueAt(&first->mBlue, particle, time);
        b = valueAt(&last->mBlue, particle, time);
        out[2] = (u8)(255.0f * (u * a + time * b));
        a = valueAt(&first->mAlpha, particle, time);
        b = valueAt(&last->mAlpha, particle, time);
        out[3] = (u8)(255.0f * (u * a + time * b));
    } else {
        out[0] = (u8)(255.0f * valueAt(&first->mRed, particle, time));
        out[1] = (u8)(255.0f * valueAt(&first->mGreen, particle, time));
        out[2] = (u8)(255.0f * valueAt(&first->mBlue, particle, time));
        out[3] = (u8)(255.0f * valueAt(&first->mAlpha, particle, time));
    }
}

}

void cTequilaNode::stopParticle(sTequilaParticle* p) {
    p->mTimeLeft = 0.0f;
}

extern "C" {

// attach: remember the frame; else position and velocity move into the frame's axes (plus the frame's travel since the last step times dt)
void tequilaPlaceParticleInFrame(cTequilaNode*, sTequilaParticle* particle, sTequilaFrame* frame, int attach, f32 dt) {
    if (attach) {
        particle->mpFrame = frame;
        return;
    }
    if (!frame) {
        return;
    }
    sVector4* velocity = reinterpret_cast<sVector4*>(&particle->mVelocityX);
    if (frame->mRotationSet) {
        rowsDot(&particle->mPosition, frame->mRow, &particle->mPosition);
        tequilaAxesMultiply(reinterpret_cast<sTequilaAxes*>(particle->mRow), reinterpret_cast<sTequilaAxes*>(particle->mRow),
                    reinterpret_cast<sTequilaAxes*>(frame->mRow));
        rowsDot(velocity, frame->mRow, velocity);
    }
    addTranslation(&particle->mPosition, frame);
    if (dt && frame->mMotion.mPrevious[2] != 10000.0f) {
        const sVector4* previous = reinterpret_cast<const sVector4*>(frame->mMotion.mPrevious);
        sVector4 moved;
        psSubVec3(&moved, &frame->mTranslation, previous);
        psScaleVec3InPlace(&moved, dt);
        sumVec3(velocity, velocity, &moved);
    }
}

void* tequilaFrameIsRotationSet(sTequilaFrame* frame) {
    return frame->mpRotationSet;
}

void tequilaRowsTransformVector(sVector4* out, const sVector4* rows, const sVector4* v) {
    psDotRows3Keep(out, rows, v);
}

sVector4* tequilaFrameGetRows(sTequilaFrame* frame) {
    return frame->mRow;
}

void tequilaVec3AddInPlace(sVector4* a, const sVector4* b) {
    psAddVec3To(a, b);
}

void tequilaVec3Add(sVector4* d, const sVector4* a, const sVector4* b) {
    psAddVec3StoreZ(d, a, b);
}

sVector4* tequilaFrameGetTranslation(sTequilaFrame* frame) {
    return &frame->mTranslation;
}

void* tequilaFrameGetPreviousTranslation(sTequilaFrame* frame) {
    return frame->mMotionBytes;
}

// empty (a vector constructor)
void vec4DefaultConstructTequila(sVector4*) {}

void tequilaVec3Sub(sVector4* d, const sVector4* a, const sVector4* b) {
    psSubVec3Fn(d, a, b);
}

void tequilaVec3ScaleInPlace(sVector4* v, f32 s) {
    psScaleVec3(v, v, s);
}

void tequilaVec3Scale(sVector4* d, const sVector4* v, f32 s) {
    psScaleVec3(d, v, s);
}

// the add's z read from the stack: addTranslationAzPtr
void tequilaApplyParticleToHandle(cTequilaNode*, sTequilaParticle* particle, sTequilaFrame* frame, cHandleBase* handle) {
    if (frame) {
        sVector4 position(0.0f, 0.0f, 0.0f, 0.0f);
        sTequilaAxes axes;
        rowsDot(&position, frame->mRow, &particle->mPosition);
        addTranslationAzPtr(&position, frame);
        tequilaAxesMultiply(&axes, reinterpret_cast<sTequilaAxes*>(frame->mRow), reinterpret_cast<sTequilaAxes*>(particle->mRow));
        effectHandleSetPosition(handle, &position);
        effectHandleSetRotationRows(handle, reinterpret_cast<sVector4*>(&axes));
        for (int i = 0; i < 4; i++) {
            handle->setIntensity((const void*)i, frame->mIntensity[i]);
        }
    } else {
        effectHandleSetPosition(handle, &particle->mPosition);
        effectHandleSetRotationRows(handle, particle->mRow);
    }
}

sVector4* tequilaVec4Make(sVector4* v, f32 x, f32 y, f32 z, f32 w) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
    return v;
}

}

int cTequilaNode::updateParticle(sTequilaParticle* p) {
    p->mbFinished = 1;
    return 1;
}

void cTequilaNode::updateParticles() {
    if (mpHead) {
        sTequilaParticle* p = mpUpdateTail;
        do {
            p->mbFinished |= updateParticle(p);
            p = p->mpPrev;
        } while (p);
    }
}

void cTequilaNode::drawParticles(int dueOnly) {
    for (sTequilaParticle* p = mpHead; p; p = p->mpNext) {
        if (!dueOnly || p->mTimeLeft >= 0.0f || p->mTimeLeft == -2.0f) {
            drawParticle(p);
        }
    }
}

extern "C" {

void tequilaNodeAppendParticle(cTequilaNode* node, sTequilaParticle* particle) {
    if (node->mpHead == 0) {
        tequilaSetAppendNode(particle->mpOwner->getNodeList(), node);
        node->mpTail = particle;
        node->mpHead = particle;
        particle->mpPrev = 0;
        particle->mpNext = 0;
    } else {
        node->mpTail->mpNext = particle;
        particle->mpPrev = node->mpTail;
        node->mpTail = particle;
    }
}

}

sTequilaNodeList* cTequilaNode::getNodeList() {
    return gTequilaDefaultNodeSet;
}

extern "C" {

void tequilaNodeRemoveParticle(cTequilaNode* node, sTequilaParticle* particle) {
    if (particle->mpPrev == 0) {
        node->mpHead = particle->mpNext;
    } else {
        particle->mpPrev->mpNext = particle->mpNext;
    }
    if (particle->mpNext == 0) {
        node->mpTail = particle->mpPrev;
    } else {
        particle->mpNext->mpPrev = particle->mpPrev;
    }
    particle->mpPrev = 0;
    particle->mpNext = 0;
    if (node->mpHead == 0) {
        tequilaSetUnlinkNode(particle->mpOwner->getNodeList(), node);
    }
}

const char* cTequilaSimpleSprite::getTypeName() {
    return "Simple Sprite";
}

const char* cTequilaSimpleSprite::getTypeShortName() {
    return "SPR";
}

// reads the sprite's properties; the draw flags are 1 until the file gives a mode, 0x10 when the count (tag 0xF) is 3 or more
int cTequilaSimpleSprite::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    bool countGiven = false;
    mDrawFlags = 1;
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 7:
            tequilaReaderCopyParam(reader, value, &param, &mRadius);
            break;
        case 0xA9:
            tequilaReaderCopyParam(reader, value, &param, &mTexUGenMin);
            break;
        case 0xAA:
            tequilaReaderCopyParam(reader, value, &param, &mTexVGenMin);
            break;
        case 0xAB:
            tequilaReaderCopyParam(reader, value, &param, &mTexUGenMax);
            break;
        case 0xAC:
            tequilaReaderCopyParam(reader, value, &param, &mTexVGenMax);
            break;
        case 8:
            mfFinalRadius = aux;
            break;
        case 0x24:
            mLife = value;
            break;
        case 0x18:
            mfLifePct = maxByDifference(0.0f, aux);
            break;
        case 0xA:
            mfGravityScalar = aux;
            break;
        case 0xB:
            mBounce = value;
            break;
        case 0xC:
            mFadeCol = value;
            break;
        case 0xD:
            mpTexture = tequilaFindOrCreateSet(text, mBlendMode + 1);
            break;
        case 0xE:
            tequilaReaderSetNodeSlot(reader, value, &mpModifier);
            break;
        case 0x12:
            tequilaReaderSetNodeSlot(reader, value, &mpColourRange);
            break;
        case 0xF:
            int mode = value;
            mBlendMode = mode;
            if (mode >= 3) {
                mDrawFlags = 0x10;
                countGiven = true;
            }
            break;
        case 0x4F:
            tequilaNodeSetMode(this, value);
            if (!countGiven) {
                tequilaNodeSetDrawFlagsFromMode(this, value);
            }
            break;
        case 0x10:
            mTextureNumber = value;
            break;
        case 0x16:
            mTextureSize = value;
            break;
        case 0x17:
            mfVelocityDamp = aux;
            break;
        case 0x11:
            mAxisAligned = value;
            break;
        case 0x13:
            mAnimType = value;
            break;
        case 0x14:
            mEndFrame = value;
            break;
        case 0x15:
            mfAnimSpeed = aux;
            break;
        case 0x19:
            mRandomStartFrame = value;
            break;
        case 0x1A:
            tequilaReaderCopyParam(reader, value, &param, &mLengthParam);
            break;
        case 0x1B:
            m2D = value;
            break;
        case 0x1C:
            tequilaReaderCopyParam(reader, value, &param, &mRotation);
            break;
        case 0x1D:
            mPositionFromBottom = value;
            break;
        case 0x4E:
            mSorted |= (value ? 1 : 0);
            break;
        case 0xA8:
            mfLODBias = aux;
            break;
        case 0x1E:
            mFadeLargeParticles = value;
            break;
        case 0x1F:
            mLength = aux;
            break;
        case 0x20:
            mfWrappingBoxAlphaBand = aux;
            break;
        case 0x21:
            if (param.mfValue != 0.0f || param.mpNode) {
                mpXImpulse = new sTequilaParam;
                tequilaReaderCopyParam(reader, value, &param, mpXImpulse);
            }
            break;
        case 0x22:
            if (param.mfValue != 0.0f || param.mpNode) {
                mpYImpulse = new sTequilaParam;
                tequilaReaderCopyParam(reader, value, &param, mpYImpulse);
            }
            break;
        }
    } while (tag != 6);
    tequilaSpriteSetFrameCorners(this, mTextureNumber, mTextureSize);
    if (mAnimType == 1) {
        int steps = mLife;
        int span = mEndFrame - mTextureNumber;
        if (steps < 0) {
            steps = 0;
        }
        mfAnimSpeed = (f32)span / (f32)(steps + 1);
    }
    return 1;
}

// writes the sprite's properties (the tags slot 9 reads)
void cTequilaSimpleSprite::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 7, &mRadius);
    tequilaWriteParam(writer, 0xA9, &mTexUGenMin);
    tequilaWriteParam(writer, 0xAA, &mTexVGenMin);
    tequilaWriteParam(writer, 0xAB, &mTexUGenMax);
    tequilaWriteParam(writer, 0xAC, &mTexVGenMax);
    tequilaWriteFloat(writer, 8, mfFinalRadius);
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteFloat(writer, 0x18, mfLifePct);
    tequilaWriteFloat(writer, 0xA, mfGravityScalar);
    tequilaWriteInt(writer, 0xF, mBlendMode);
    if (mpTexture) {
        tequilaWriteText(writer, 0xD, reinterpret_cast<const char*>(mpTexture));     // a list starts with its name
    }
    tequilaWriteInt(writer, 0xB, mBounce);
    tequilaWriteInt(writer, 0xC, mFadeCol);
    tequilaWriteNodeName(writer, 0xE, mpModifier);
    tequilaWriteNodeName(writer, 0x12, mpColourRange);
    tequilaWriteInt(writer, 0x10, mTextureNumber);
    tequilaWriteInt(writer, 0x16, mTextureSize);
    tequilaWriteFloat(writer, 0x17, mfVelocityDamp);
    tequilaWriteInt(writer, 0x11, mAxisAligned);
    tequilaWriteInt(writer, 0x13, mAnimType);
    tequilaWriteInt(writer, 0x14, mEndFrame);
    tequilaWriteFloat(writer, 0x15, mfAnimSpeed);
    tequilaWriteInt(writer, 0x19, mRandomStartFrame);
    tequilaWriteParam(writer, 0x1A, &mLengthParam);
    tequilaWriteInt(writer, 0x1B, m2D);
    tequilaWriteParam(writer, 0x1C, &mRotation);
    tequilaWriteInt(writer, 0x1D, mPositionFromBottom);
    tequilaWriteInt(writer, 0x4E, mSorted & 1);
    tequilaWriteInt(writer, 0x4F, mMode);
    tequilaWriteFloat(writer, 0xA8, mfLODBias);
    tequilaWriteInt(writer, 0x1E, mFadeLargeParticles);
    tequilaWriteFloat(writer, 0x1F, mLength);
    tequilaWriteFloat(writer, 0x20, mfWrappingBoxAlphaBand);
    if (mpXImpulse) {
        tequilaWriteParam(writer, 0x21, mpXImpulse);
    }
    if (mpYImpulse) {
        tequilaWriteParam(writer, 0x22, mpYImpulse);
    }
}

// the sprite's texture cell of a frame (slot 9 passes mTextureNumber and the layout mTextureSize): cells of count x count in a
// square (16, 8, 4, 2, 1 per row for the layouts 0, 1, 2, 3, 4), frame & (count - 1) across and frame >> shift down; the
// corners go to mUMin / mVMin (low) and mUMax / mVMax (high), the whole texture without a list or a frame of -1
void tequilaSpriteSetFrameCorners(cTequilaSimpleSprite* sprite, int frame, int layout) {
    int count;
    int shift;
    switch (layout) {
    case 0:
    default:
        count = 16;
        shift = 4;
        break;
    case 1:
        count = 8;
        shift = 3;
        break;
    case 2:
        count = 4;
        shift = 2;
        break;
    case 3:
        count = 2;
        shift = 1;
        break;
    case 4:
        count = 1;
        shift = 0;
        break;
    }
    if (!sprite->mpTexture || sprite->mTextureNumber == -1) {
        sprite->mUMin = sprite->mVMin = 0.0f;
        sprite->mUMax = sprite->mVMax = 1.0f;
    } else {
        sprite->mUMin = (f32)(frame & (count - 1)) / (f32)count;
        sprite->mVMin = (f32)(frame >> shift) / (f32)count;
        sprite->mUMax = sprite->mUMin + 1.0f / (f32)count;
        sprite->mVMax = sprite->mVMin + 1.0f / (f32)count;
    }
}

void tequilaParticleCopySpriteValues(cTequilaSimpleSprite* sprite, sTequilaParticle* particle) {
    particle->mSpriteU0 = sprite->mUMin;
    particle->mSpriteU1 = sprite->mUMax;
    particle->mSpriteV0 = sprite->mVMin;
    particle->mSpriteV1 = sprite->mVMax;
}

// particleWorldDistanceSq (tequilaParticleDepth.h) as its out-of-line copy tequilaGetParticleDistanceSquared has it
static inline f32 worldDistanceSq(void* engine, sTequilaParticle* particle) {
    sTequilaFrame* frame = particle->mpFrame;
    if (frame) {
        sVector4 world;
        psDotRows3Store(&world, frame->mRow, &particle->mPosition);
        psAddVec3PairsTo(world, &particle->mpFrame->mTranslation);
        return tequilaGetPointDistanceSquared(engine, &world);
    }
    return tequilaGetPointDistanceSquared(engine, &particle->mPosition);
}

// worldDistanceSq
static inline f32 depthOf(void* engine, sTequilaParticle* particle) {
    return worldDistanceSq(engine, particle);
}

// a frameless particle of a sprite with m2D 0 is stopped (slot 23) when (320 * mRadius * mfLODBias) squared is under
// half its depth
void cTequilaSimpleSprite::cullParticle(sTequilaParticle* particle) {
    if (!particle->mpFrame) {
        void* system = &gTequilaParticleSystem;
        f32 depth = particleDepth(system, particle);
        f32 radius = mRadius.mfValue;
        if (m2D == 0) {
            f32 size = 320.0f * (radius * mfLODBias);
            if (depth > 0.0f && size * size < 0.5f * depth) {
                stopParticle(particle);
            }
        }
    }
}

// the first parameter is handed on to tequilaGetPointDistanceSquared (slot 17 passes gTequilaParticleSystem)
f32 tequilaGetParticleDistanceSquared(void* engine, sTequilaParticle* particle) {
    return depthOf(engine, particle);
}

// the half as `/ 2.0f`
// starts a particle: the particle's mTimeLeft is the length (mLife), its mRadius the value of the node's mRadius, its mAnimFrame 0, or
// a random number in [0, mEndFrame - mTextureNumber + 1) when mRandomStartFrame is set
void cTequilaSimpleSprite::startParticle(sTequilaParticle* particle) {
    particle->mTimeLeft = (f32)mLife;
    particle->mRadius = tequilaEvaluateParamOverDuration(&mRadius, 1.0f, 1.0f, particle);
    particle->mAnimFrame = 0.0f;
    if (mRandomStartFrame) {
        f32 half = (f32)(mEndFrame - mTextureNumber + 1) / 2.0f;
        particle->mAnimFrame = half + randomIn(half);
    }
    tequilaParticleCopySpriteValues(this, particle);
    particle->mStep = (gTequilaParticlePhaseCounter[0] & 0xF) + 0x40;
    gTequilaParticlePhaseCounter[0] += 7;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
}

// one step of a particle: the size follows mRadius over the length (and mfFinalRadius times that at the end of it), the
// drift mfGravityScalar pulls on mVelocityY, the velocity is scaled by mfVelocityDamp (when the engine's flag is set), the position is folded into
// the box when the sprite has a length, the modifier node sees the particle, and the animated texture frame advances
int cTequilaSimpleSprite::updateParticle(sTequilaParticle* particle) {
    f32 value = tequilaEvaluateParamOverDuration(&mRadius, particle->mTimeLeft, (f32)mLife, particle);
    if (mLife == 0) {
        particle->mRadius = value;
    } else {
        particle->mRadius = value + (mfFinalRadius * value - value) * ((f32)mLife - particle->mTimeLeft) / (f32)mLife;
    }
    f32 drift = mfGravityScalar;
    if (drift) {
        f32 step = gTequilaParticleSystem.mStep;
        particle->mVelocityY += 0.2452f * drift * step;
    }
    if (mfVelocityDamp != 1.0f && gTequilaParticleSystem.mFlag != 0) {
        f32 scale = mfVelocityDamp;
        psScaleXyInPlace(&particle->mVelocityX, scale);
        particle->mVelocityZ *= scale;
    }
    if (mLength > 0.0f) {
        tequilaFoldParticleIntoBox(this, particle);
    }
    if (mpModifier) {
        mpModifier->modifyParticle(particle);
    }
    if (mAnimType != 3 && mAnimType != 0) {
        f32 step = gTequilaParticleSystem.mStep;
        particle->mAnimFrame += mfAnimSpeed * step;
        if (particle->mAnimFrame >= (f32)(mEndFrame - mTextureNumber)) {
            particle->mAnimFrame = 0.0f;
        }
    }
    return 0;
}

f32 tequilaSystemGetStep(const cTequilaParticleSystem* config) {
    return config->mStep;
}

s32 tequilaSystemGetFlag(const cTequilaParticleSystem* config) {
    return config->mFlag;
}

}

void cTequilaNode::modifyParticle(sTequilaParticle*) {
}

extern "C" {

// steps every particle of the sprite: the size, the drift of mfGravityScalar, the push along the camera's first axis
// (mpXImpulse) and along mVelocityY (mpYImpulse), the velocity scale; then the box fold, the modifier node and the texture frame
void cTequilaSimpleSprite::updateParticles() {
    if (mpUpdateTail) {
        f32 step = valueOf(gTequilaParticleSystem.mStep);
        f32 drift = 0.2452f * mfGravityScalar * step;
        int scaled = 0;
        if (mfVelocityDamp != 1.0f && gTequilaParticleSystem.mFlag != 0) {
            scaled = 1;
        }
        f32 scale = scaled ? mfVelocityDamp : 1.0f;
        f32 invLength = 1.0f / (f32)mLife;
        sTequilaAxes* axes = gParticleInterface->getCameraAxesByRow();
        f32 axisX = axes->m[0][0];
        f32 axisZ = axes->m[0][2];
        sTequilaParticle* p = mpUpdateTail;
        do {
            f32 value = tequilaEvaluateParamOverDuration(&mRadius, p->mTimeLeft, (f32)mLife, p);
            sTequilaParticle* parent = p->mpParent;
            if (parent) {
                // the parent's node scales the size until the particle has ended once
                cTequilaPomPom* parentNode = static_cast<cTequilaPomPom*>(parent->mpOwner);   // mpParent is set only by the PomPom's slot 12
                f32 factor = 1.0f;
                if (p->mbFinished == 0) {
                    factor = valueAt(&parentNode->mPomPomRadius, parent, p->mParentPhase);
                }
                value *= factor;
            }
            p->mRadius = value + invLength * ((mfFinalRadius * value - value) * ((f32)mLife - p->mTimeLeft));
            p->mVelocityY -= drift;
            if (mpXImpulse) {
                f32 dt = gTequilaParticleSystem.mStep;
                f32 impulse = tequilaEvaluateParamOverDuration(mpXImpulse, p->mTimeLeft, (f32)mLife, p);
                f32 push = impulse * dt;
                p->mVelocityX += push * axisX;
                p->mVelocityZ += push * axisZ;
            }
            if (mpYImpulse) {
                f32 dt = gTequilaParticleSystem.mStep;
                f32 impulse = tequilaEvaluateParamOverDuration(mpYImpulse, p->mTimeLeft, (f32)mLife, p);
                p->mVelocityY += impulse * dt;
            }
            psScaleXyInPlace(&p->mVelocityX, scale);
            p->mVelocityZ *= scale;
            p = p->mpPrev;
        } while (p);
        if (mLength > 0.0f) {
            sTequilaParticle* q = mpUpdateTail;
            do {
                tequilaFoldParticleIntoBox(this, q);
                q = q->mpPrev;
            } while (q);
        }
        if (mpModifier) {
            sTequilaParticle* q = mpUpdateTail;
            do {
                mpModifier->modifyParticle(q);
                q = q->mpPrev;
            } while (q);
        }
        if (mAnimType != 3 && mAnimType != 0) {
            f32 advance = mfAnimSpeed * step;
            f32 last = (f32)(mEndFrame - mTextureNumber);
            p = mpUpdateTail;
            do {
                p->mAnimFrame += advance;
                if (p->mAnimFrame >= last) {
                    p->mAnimFrame = 0.0f;
                }
                p = p->mpPrev;
            } while (p);
        }
    }
}

cParticleInterface* tequilaGetParticleInterface() {
    return gParticleInterface;
}

// One axis of tequilaFoldParticleIntoBox: when the offset leaves [-length, length], the position moves back by whole periods of 2 * length
static inline void foldAxis(const f32& offset, const f32& length, f32* position) {
    if (offset < -length || offset > length) {
        f32 period = 2.0f * length;
        *position = *position - period * (f32)floor((offset + length) / period);
    }
}

// the offset from the emitter's frame
void tequilaFoldParticleIntoBox(cTequilaSimpleSprite* sprite, sTequilaParticle* particle) {
    cTequilaEmitter* emitter = 0;
    if (particle->mpListHolder && particle->mpListHolder->mpOwner && particle->mpListHolder->mpOwner->getType() == 2) {
        emitter = static_cast<cTequilaEmitter*>(particle->mpListHolder->mpOwner);
    }
    sVector4 local;
    if (emitter && emitter->mTransmitFoR == 0) {
        psSubVec3(&local, &particle->mPosition, &particle->mpListHolder->mpFrame->mTranslation);
    } else {
        psCopyVec4(&local, &particle->mPosition);
    }
    foldAxis(local.x, sprite->mLength, &particle->mPosition.x);
    foldAxis(local.y, sprite->mLength, &particle->mPosition.y);
    foldAxis(local.z, sprite->mLength, &particle->mPosition.z);
}

void tequilaCopyVec4Pairs(sVector4* a, const sVector4* b) {
    psCopyVec4HiFirst(a, b);
}

}

// how far the sprite's size moves in the particle's lifetime (the change of its y velocity)
f32 cTequilaSimpleSprite::getVelocityYChange(sTequilaParticle* particle) {
    f32 base = 0.2452f * mfGravityScalar;
    f32 step = gTequilaParticleSystem.mStep;
    f32 offset = base * step;
    int scaled = 0;
    if (mfVelocityDamp != 1.0f && gTequilaParticleSystem.mFlag != 0) {
        scaled = 1;
    }
    f32 scale = scaled ? mfVelocityDamp : 1.0f;
    f32 size = particle->mVelocityY;
    size -= offset;
    if (mpYImpulse) {
        size += tequilaEvaluateParamOverDuration(mpYImpulse, particle->mTimeLeft, (f32)mLife, particle);
    }
    size *= scale;
    return size - particle->mVelocityY;
}

const char* cTequilaEmitter::getTypeName() {
    return "Emitter";
}

const char* cTequilaEmitter::getTypeShortName() {
    return "EMIT";
}

// reads the emitter's properties; the count (mLife) is 1 unless the file gives another
int cTequilaEmitter::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0x23:
            tequilaReaderCopyParam(reader, value, &param, &mEmitPerTurn);
            break;
        case 0x24:
            mLife = value;
            break;
        case 0x25:
            tequilaReaderSetNodeSlot(reader, value, &mpParticleDescriptor);
            break;
        case 0x26:
            tequilaReaderCopyParam(reader, value, &param, &mInitialVelocityX);
            break;
        case 0x27:
            tequilaReaderCopyParam(reader, value, &param, &mInitialVelocityY);
            break;
        case 0x28:
            tequilaReaderCopyParam(reader, value, &param, &mInitialVelocityZ);
            break;
        case 0x29:
            tequilaReaderCopyParam(reader, value, &param, &mVelocityRandomness);
            break;
        case 0x2A:
            mTransmitLife = value;
            break;
        case 0x2B:
            mTransmitFoR = value;
            break;
        case 0x2C:
            tequilaReaderCopyParam(reader, value, &param, &mTransmitVelocity);
            break;
        case 0x2D:
            mInterpolatedEmission = value;
            break;
        case 0x2E:
            tequilaReaderCopyParam(reader, value, &param, &mTransmitFoRVelocity);
            break;
        case 0x2F:
            tequilaReaderSetNodeSlot(reader, value, &mpShape);
            break;
        case 0x30:
            mPassNumParticles = value;
            break;
        case 0x31:
            tequilaReaderCopyParam(reader, value, &param, &mOutwardVelocity);
            break;
        case 0x32:
            tequilaReaderSetNodeSlot(reader, value, &mpMover);
            break;
        case 0x33:
            mfEmitPerMetre = aux;
            break;
        case 0x34:
            mSnapToWater = value;
            break;
        }
    } while (tag != 6);
    if (mLife == 0) {
        mLife = 1;
    }
    return 1;
}

// writes the emitter's properties (the tags slot 9 reads)
void cTequilaEmitter::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 0x23, &mEmitPerTurn);
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteNodeName(writer, 0x25, mpParticleDescriptor);
    tequilaWriteParam(writer, 0x26, &mInitialVelocityX);
    tequilaWriteParam(writer, 0x27, &mInitialVelocityY);
    tequilaWriteParam(writer, 0x28, &mInitialVelocityZ);
    tequilaWriteParam(writer, 0x29, &mVelocityRandomness);
    tequilaWriteInt(writer, 0x2A, mTransmitLife);
    tequilaWriteInt(writer, 0x2B, mTransmitFoR);
    tequilaWriteParam(writer, 0x2C, &mTransmitVelocity);
    tequilaWriteInt(writer, 0x2D, mInterpolatedEmission);
    tequilaWriteParam(writer, 0x2E, &mTransmitFoRVelocity);
    tequilaWriteNodeName(writer, 0x2F, mpShape);
    tequilaWriteInt(writer, 0x30, mPassNumParticles);
    tequilaWriteParam(writer, 0x31, &mOutwardVelocity);
    tequilaWriteNodeName(writer, 0x32, mpMover);
    tequilaWriteFloat(writer, 0x33, mfEmitPerMetre);
    tequilaWriteInt(writer, 0x34, mSnapToWater);
}

// the emitter's particle starts with a random phase
void cTequilaEmitter::startParticle(sTequilaParticle* particle) {
    particle->mTimeLeft = (f32)mLife;
    particle->mAnimFrame = 0.0f;
    particle->mRadius = 1.0f;
    particle->mStep = (s16)(rand() % 20 - 20);
    particle->mBirthTime = gTequilaParticleSystem.mTime;
    if (mSnapToWater != 0) {
        particle->mPosition.y = gParticleInterface->getWaterLevel();
    }
}

// the particle's velocity as a vector
static inline sVector4* velocityOf(sTequilaParticle* particle) {
    return reinterpret_cast<sVector4*>(&particle->mVelocityX);
}

extern "C" {
f32 floorf(f32);                            // MSL's out-of-line floorf
}

// one step of an emitter particle: the particle template (mpParticleDescriptor, a selector is followed to a node) is instantiated
// as many times as the phase mLife has turned (or the shape's count), between the particle's last and present position
int cTequilaEmitter::updateParticle(sTequilaParticle* particle) {
    sTequilaFrame* frame;
    bool run = true;
    if (particle->mbFinished) {
        run = false;
        if (particle->mpOwner && particle->mpOwner->getType() == 2 && static_cast<cTequilaEmitter*>(particle->mpOwner)->mLife == 0 &&
            particle->mTimeLeft >= -1.0f) {
            run = true;
        }
    }
    if (!run) {
        return 0;
    }
    if (mpParticleDescriptor && tequilaSystemGetFlag(&gTequilaParticleSystem)) {
        sVector4 start;
        tequilaCopyVec4(&start, &particle->mPosition);
        if (mpMover) {
            mpMover->moveParticle(particle, 0.0f);
            if (mSnapToWater != 0) {
                particle->mPosition.y = tequilaGetParticleInterface()->getWaterLevel();
            }
        }
        f32 scale = tequilaEvaluateParamOverDuration(&mEmitPerTurn, particle->mTimeLeft, (f32)mLife, particle);
        if (--particle->mStep < 0) {
            particle->mStep += 20;
            particle->mRadius = 1.0f - 0.8f * tequilaComputeClampedFraction(tequilaFastSqrt(tequilaGetParticleDistanceSquared(&gTequilaParticleSystem, particle)), 300.0f, 1500.0f);
        }
        scale = scale * particle->mRadius;
        if (mfEmitPerMetre > 0.0f) {
            sTequilaFrame* frame = particle->mpFrame;
            sVector4 travel;
            vec4DefaultConstructTequila(&travel);
            if (static_cast<f32*>(tequilaFrameGetPreviousTranslation(frame))[2] == 10000.0f) {
                particle->mAnimFrame += mfEmitPerMetre * tequilaComputeVec3Length(velocityOf(particle));
            } else {
                tequilaVec3Sub(&travel, tequilaFrameGetTranslation(frame), static_cast<const sVector4*>(tequilaFrameGetPreviousTranslation(frame)));
                f32 travelled = tequilaComputeVec3Length(&travel);
                f32 speed = tequilaComputeVec3Length(velocityOf(particle));
                particle->mAnimFrame += mfEmitPerMetre * (speed + travelled);
            }
        } else {
            particle->mAnimFrame += scale;
        }
        int shapeCount;
        int count = (int)floorf(particle->mAnimFrame);
        particle->mAnimFrame = particle->mAnimFrame - (f32)count;
        shapeCount = -1;
        if (mPassNumParticles != 0) {
            shapeCount = count;
        }
        if (mpShape && mPassNumParticles == 0) {
            count = mpShape->getNumParticles();
        }
        sVector4 step;
        vec4DefaultConstructTequila(&step);
        tequilaClearVec4(&step);
        f32 fraction = 0.0f;
        f32 fractionStep = 0.0f;
        if (count > 1 && mInterpolatedEmission != 0) {
            tequilaVec3SubInPlace(&start, velocityOf(particle));
            frame = particle->mpFrame;
            if (frame) {
                sVector4 moved;
                vec4DefaultConstructTequila(&moved);
                tequilaVec3Sub(&moved, tequilaFrameGetTranslation(frame), static_cast<const sVector4*>(tequilaFrameGetPreviousTranslation(frame)));
                sVector4 inverse[3];
                tequilaRowsInvert(inverse, tequilaFrameGetRows(frame));
                tequilaRowsTransformVector(&moved, inverse, &moved);
                tequilaVec3SubInPlace(&start, &moved);
            }
            tequilaVec3Sub(&step, &particle->mPosition, &start);
            tequilaVec3DivideInPlace(&step, (f32)count);
            tequilaCopyVec4Pairs(&particle->mPosition, &start);
            fraction = 1.0f;
            fractionStep = 1.0f / (f32)count;
        }
        f32 frameStep = 0.0f;
        f32 time = 1.0f;
        if (count != 0) {
            time = 0.0f;
            if (mTransmitFoR == 0) {
                frameStep = tequilaEvaluateParam(&mTransmitFoRVelocity, particle, 0.0f);
            }
        }
        sTequilaParticle* born;
        for (int i = 0; i < count; i++) {
            tequilaVec3AddInPlace(&particle->mPosition, &step);
            fraction -= fractionStep;
            cTequilaNode* node = mpParticleDescriptor;
            while (node && node->getType() == 4) {
                node = node->pickChild();
            }
            int attach = 0;
            if (particle->mpFrame && (tequilaFrameGetFlags(particle->mpFrame) | 1)) {
                attach = 1;
            }
            born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
            if (born) {
                if (mpShape) {
                    mpShape->placeParticle(born, i, shapeCount, time);
                    f32 push = tequilaEvaluateParam(&mOutwardVelocity, particle, time);
                    if (push != 0.0f) {
                        sVector4 pushed;
                        vec4DefaultConstructTequila(&pushed);
                        tequilaRowsTransformVector(&pushed, particle->mRow, &born->mPosition);
                        tequilaVec3ScaleInPlace(&pushed, push);
                        tequilaVec3AddInPlace(velocityOf(born), &pushed);
                    }
                }
                tequilaRowsTransformVector(&born->mPosition, particle->mRow, &born->mPosition);
                tequilaCopyRows3(born->mRow, particle->mRow);
                tequilaVec3AddInPlace(&born->mPosition, &particle->mPosition);
                sVector4 speed;
                vec4DefaultConstructTequila(&speed);
                speed.x = tequilaEvaluateParam(&mInitialVelocityX, particle, time);
                speed.y = tequilaEvaluateParam(&mInitialVelocityY, particle, time);
                speed.z = tequilaEvaluateParam(&mInitialVelocityZ, particle, time);
                speed.w = 0.0f;
                f32 spread = tequilaEvaluateParam(&mVelocityRandomness, particle, time);
                born->mVelocityX += speed.x + tequilaRandomInRange(spread);
                born->mVelocityY += speed.y + tequilaRandomInRange(spread);
                born->mVelocityZ += speed.z + tequilaRandomInRange(spread);
                born->mVelocityW += speed.w;
                if (mTransmitLife != 0) {
                    born->mTimeLeft = born->mTimeLeft * particle->mTimeLeft / (f32)mLife;
                    if (born->mTimeLeft <= 0.0f) {
                        born->mTimeLeft = 0.01f;
                    }
                }
                f32 inherit = tequilaEvaluateParam(&mTransmitVelocity, particle, time);
                if (inherit != 0.0f) {
                    sVector4 carried;
                    vec4DefaultConstructTequila(&carried);
                    tequilaVec3Scale(&carried, velocityOf(particle), inherit);
                    tequilaVec3AddInPlace(velocityOf(born), &carried);
                }
                tequilaPlaceParticleInFrame(this, born, particle->mpFrame, mTransmitFoR, frameStep);
                tequilaStepParticle(&gTequilaParticleSystem, born);
                if (mSnapToWater != 0) {
                    born->mPosition.y = tequilaGetParticleInterface()->getWaterLevel();
                }
                born->mpOwner->cullParticle(born);
                if (mInterpolatedEmission != 0) {
                    sVector4 drift;
                    vec4DefaultConstructTequila(&drift);
                    tequilaVec3Scale(&drift, velocityOf(born), fraction * tequilaSystemGetStep(&gTequilaParticleSystem));
                    tequilaVec3AddInPlace(&born->mPosition, &drift);
                    f32 step = node->getVelocityYChange(born);
                    born->mVelocityY += step * fraction;
                    born->mTimeLeft -= fraction;
                }
            }
        }
    }
    return 0;
}

void cTequilaNode::moveParticle(sTequilaParticle*, f32) {
}

extern "C" {

f32 tequilaFastSqrt(f32 x) {
    return psSqrtNewton(x);
}

f32 tequilaComputeClampedFraction(f32 x, f32 lo, f32 hi) {
    f32 offset = x - lo;
    f32 range = hi - lo;
    f32 fraction = offset / range;
    if (fraction < 0.0f) {
        fraction = 0.0f;
    }
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    return fraction;
}

f32 tequilaComputeVec3Length(const sVector4* v) {
    return squareRoot(psLengthSq3(v));
}

}

int cTequilaNode::getNumParticles() {
    return 0;
}

extern "C" {

void tequilaClearVec4(sVector4* v) {
    psSplatVec4(v, 0.0f);
}

void tequilaVec3SubInPlace(sVector4* a, const sVector4* b) {
    psSubVec3From(a, b);
}

// a thunk of the matrix inverse
void tequilaRowsInvert(sVector4* out, const sVector4* in) {
    tequilaRowsInvert3x3(out, in);
}

void tequilaVec3DivideInPlace(sVector4* v, f32 s) {
    f32 inverse = 1.0f / s;
    psScaleVec3InPlace(v, inverse);
}

}

cTequilaNode* cTequilaNode::pickChild() {
    return 0;
}

extern "C" {

u16 tequilaFrameGetFlags(sTequilaFrame* frame) {
    return frame->mFlags;
}

}

void cTequilaNode::placeParticle(sTequilaParticle*, int, int, f32) {
}

extern "C" {

void tequilaCopyRows3(sVector4* dst, const sVector4* src) {
    psCopyVec4(&dst[0], &src[0]);
    psCopyVec4(&dst[1], &src[1]);
    psCopyVec4(&dst[2], &src[2]);
}

}

void cTequilaNode::cullParticle(sTequilaParticle*) {
}

f32 cTequilaNode::getVelocityYChange(sTequilaParticle*) {
    return 0.0f;
}

extern "C" {

void tequilaCopyVec4(sVector4* a, const sVector4* b) {
    *a = *b;
}

}

const char* cTequilaModifier::getTypeName() {
    return "Modifier";
}

const char* cTequilaModifier::getTypeShortName() {
    return "MOD";
}

// a modifier has no properties: the reader's lines are skipped up to the end of the node
int cTequilaModifier::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
    } while (tag != 6);
    return 1;
}

// nothing to write
void cTequilaModifier::writeProperties(sTequilaWriter*) {
}

// moves the particle's y velocity by a wobble of its y coordinate
void cTequilaModifier::modifyParticle(sTequilaParticle* particle) {
    f32 wobble = (f32)cos(10.0f * particle->mPosition.y);
    f32 step = gTequilaParticleSystem.mStep;
    particle->mVelocityY += (0.01f * wobble + 0.003f) * step;
}

const char* cTequilaSelector::getTypeName() {
    return "Selector";
}

const char* cTequilaSelector::getTypeShortName() {
    return "SEL";
}

u32 cTequilaSelector::getDrawFlags() {
    u32 flags = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mpChildren[i]) {
            flags |= mpChildren[i]->getDrawFlags();
        }
    }
    mDrawFlags |= flags;
    return mDrawFlags;
}

u32 cTequilaNode::getDrawFlags() {
    return mDrawFlags;
}

// reads the selector's properties: the four children and their weights
int cTequilaSelector::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0x35:
            tequilaReaderSetNodeSlot(reader, value, &mpChildren[0]);
            break;
        case 0x36:
            tequilaReaderSetNodeSlot(reader, value, &mpChildren[1]);
            break;
        case 0x37:
            tequilaReaderSetNodeSlot(reader, value, &mpChildren[2]);
            break;
        case 0x38:
            tequilaReaderSetNodeSlot(reader, value, &mpChildren[3]);
            break;
        case 0x39:
            mChildWeights[0] = value;
            break;
        case 0x3A:
            mChildWeights[1] = value;
            break;
        case 0x3B:
            mChildWeights[2] = value;
            break;
        case 0x3C:
            mChildWeights[3] = value;
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaSelector::writeProperties(sTequilaWriter* writer) {
    tequilaWriteNodeName(writer, 0x35, mpChildren[0]);
    tequilaWriteNodeName(writer, 0x36, mpChildren[1]);
    tequilaWriteNodeName(writer, 0x37, mpChildren[2]);
    tequilaWriteNodeName(writer, 0x38, mpChildren[3]);
    tequilaWriteInt(writer, 0x39, mChildWeights[0]);
    tequilaWriteInt(writer, 0x3A, mChildWeights[1]);
    tequilaWriteInt(writer, 0x3B, mChildWeights[2]);
    tequilaWriteInt(writer, 0x3C, mChildWeights[3]);
}

// picks one of the children by chance, in proportion to the weights mChildWeights (each child's upper bound is the previous
// bound plus its weight minus one, so the -1 builds up per child)
cTequilaNode* cTequilaSelector::pickChild() {
    int total = 0;
    for (int i = 0; i < 4; i++) {
        if (mChildWeights[i] > 0) {
            total += mChildWeights[i];
        }
    }
    int pick = rand() % total;
    int limit = 0;
    for (int i = 0; i < 4; i++) {
        if (mChildWeights[i] > 0) {
            limit = limit + mChildWeights[i] - 1;
            if (pick <= limit) {
                return mpChildren[i];
            }
        }
    }
    return 0;
}

const char* cTequilaColourRange::getTypeName() {
    return "ColourRange";
}

const char* cTequilaColourRange::getTypeShortName() {
    return "COL";
}

// reads the colour range's properties: the twelve channels of the three keys, the two driven-channel masks and the
// time of the middle key
int cTequilaColourRange::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0x3D:
            tequilaReaderCopyParam(reader, value, &param, &mKey0.mRed);
            break;
        case 0x3E:
            tequilaReaderCopyParam(reader, value, &param, &mKey0.mGreen);
            break;
        case 0x3F:
            tequilaReaderCopyParam(reader, value, &param, &mKey0.mBlue);
            break;
        case 0x40:
            tequilaReaderCopyParam(reader, value, &param, &mKey0.mAlpha);
            break;
        case 0x41:
            tequilaReaderCopyParam(reader, value, &param, &mKey1.mRed);
            break;
        case 0x42:
            tequilaReaderCopyParam(reader, value, &param, &mKey1.mGreen);
            break;
        case 0x43:
            tequilaReaderCopyParam(reader, value, &param, &mKey1.mBlue);
            break;
        case 0x44:
            tequilaReaderCopyParam(reader, value, &param, &mKey1.mAlpha);
            break;
        case 0x45:
            tequilaReaderCopyParam(reader, value, &param, &mKey2.mRed);
            break;
        case 0x46:
            tequilaReaderCopyParam(reader, value, &param, &mKey2.mGreen);
            break;
        case 0x47:
            tequilaReaderCopyParam(reader, value, &param, &mKey2.mBlue);
            break;
        case 0x48:
            tequilaReaderCopyParam(reader, value, &param, &mKey2.mAlpha);
            break;
        case 0x49:
            mUseEnd = value;
            break;
        case 0x4A:
            mUseTransition = value;
            break;
        case 0x4B:
            mfTransitionPoint = aux;
            break;
        }
    } while (tag != 6);
    return 1;
}

// writes the colour range's properties (the tags slot 9 reads)
void cTequilaColourRange::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 0x3D, &mKey0.mRed);
    tequilaWriteParam(writer, 0x3E, &mKey0.mGreen);
    tequilaWriteParam(writer, 0x3F, &mKey0.mBlue);
    tequilaWriteParam(writer, 0x40, &mKey0.mAlpha);
    tequilaWriteParam(writer, 0x41, &mKey1.mRed);
    tequilaWriteParam(writer, 0x42, &mKey1.mGreen);
    tequilaWriteParam(writer, 0x43, &mKey1.mBlue);
    tequilaWriteParam(writer, 0x44, &mKey1.mAlpha);
    tequilaWriteParam(writer, 0x45, &mKey2.mRed);
    tequilaWriteParam(writer, 0x46, &mKey2.mGreen);
    tequilaWriteParam(writer, 0x47, &mKey2.mBlue);
    tequilaWriteParam(writer, 0x48, &mKey2.mAlpha);
    tequilaWriteInt(writer, 0x49, mUseEnd);
    tequilaWriteInt(writer, 0x4A, mUseTransition);
    tequilaWriteFloat(writer, 0x4B, mfTransitionPoint);
}

const char* cTequilaTimeline::getTypeName() {
    return "Timeline";
}

const char* cTequilaTimeline::getTypeShortName() {
    return "TIME";
}

// reads the timeline's properties: the entries come as separate runs of node / time / mode lines (each run has its own
// index), then the property 0x4E flag (bit 0 of mSorted), the mode and the lead-in flag
int cTequilaTimeline::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    int nodes = 0;
    int times = 0;
    int modes = 0;
    for (int i = 0; i < 10; i++) {
        mEntries[i].mpNode = 0;
        mEntries[i].mTime = 0;
        mEntries[i].mTransmitFoR = 1;
    }
    mRenderInReflection = 0;
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0x4C:
            mCount = value;
            break;
        case 0x25:
            tequilaReaderSetNodeSlot(reader, value, &mEntries[nodes++].mpNode);
            break;
        case 0x4D:
            mEntries[times++].mTime = value;
            break;
        case 0x2B:
            mEntries[modes++].mTransmitFoR = value;
            break;
        case 0x4E:
            mSorted |= (value ? 1 : 0);
            break;
        case 0x4F:
            tequilaNodeSetMode(this, value);
            break;
        case 0xAD:
            mRenderInReflection = value != 0;
            break;
        }
    } while (tag != 6);
    return 1;
}

u32 cTequilaTimeline::getDrawFlags() {
    u32 flags = 0;
    for (u32 i = 0; i < mCount; i++) {
        if (mEntries[i].mpNode) {
            flags |= mEntries[i].mpNode->getDrawFlags();
        }
    }
    mDrawFlags |= flags;
    return mDrawFlags;
}

void cTequilaTimeline::writeProperties(sTequilaWriter* writer) {
    tequilaWriteInt(writer, 0x4C, mCount);
    tequilaWriteInt(writer, 0x4E, mSorted & 1);
    tequilaWriteInt(writer, 0x4F, mMode);
    if (mRenderInReflection) {
        tequilaWriteInt(writer, 0xAD, mRenderInReflection);
    }
    for (int i = 0; i < mCount; i++) {
        tequilaWriteNodeName(writer, 0x25, mEntries[i].mpNode);
        tequilaWriteInt(writer, 0x4D, mEntries[i].mTime);
        tequilaWriteInt(writer, 0x2B, mEntries[i].mTransmitFoR);
    }
}

void cTequilaTimeline::startParticle(sTequilaParticle* particle) {
    particle->mStep = 0;
    particle->mCount = 0;
    particle->mTimeLeft = 9999999.0f;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
}

// with a lead-in set the timeline starts over (slot 8)
void cTequilaTimeline::finishLoading() {
    if (mRenderInReflection) {
        markRenderInReflection();
    }
}

// one step of a timeline particle: while its age (mStep) is that of the next entry, the entry's node is started as a
// particle of its own (a selector is followed to a node); the age goes up while an entry is still to come, else the timeline ends
int cTequilaTimeline::updateParticle(sTequilaParticle* particle) {
    if (particle->mTimeLeft <= 0.0f) {
        return 1;
    }
    if (gTequilaParticleSystem.mFlag != 0) {
        while (particle->mStep == mEntries[particle->mCount].mTime && particle->mCount < mCount) {
            cTequilaNode* node = mEntries[particle->mCount].mpNode;
            while (node && node->getType() == 4) {
                node = node->pickChild();
            }
            if (node) {
                if (node->mDrawFlags != 0) {
                    for (sTequilaParticle* up = particle; up; up = up->mpListHolder) {
                        up->mpOwner->mDrawFlags |= node->mDrawFlags;
                    }
                }
                int attach = 0;
                if (particle->mpFrame && (particle->mpFrame->mFlags | 1)) {
                    attach = 1;
                }
                sTequilaParticle* born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
                if (born) {
                    psCopyVec4(&born->mPosition, &particle->mPosition);
                    tequilaPlaceParticleInFrame(this, born, particle->mpFrame, mEntries[particle->mCount].mTransmitFoR, 0.0f);
                    sumVec3(&born->mVelocityX, &born->mVelocityX, &particle->mVelocityX);
                    tequilaStepParticle(&gTequilaParticleSystem, born);
                    born->mpOwner->cullParticle(born);
                }
            }
            particle->mCount++;
        }
        if (particle->mCount >= mCount) {
            return 1;
        }
        particle->mStep++;
    }
    return 0;
}

const char* cTequilaShape::getTypeName() {
    return "Shape";
}

const char* cTequilaShape::getTypeShortName() {
    return "SHP";
}

// reads the shape's properties
int cTequilaShape::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0x50:
            mType = value;
            break;
        case 0x51:
            mRingAxis = value;
            break;
        case 0x52:
            mHemisphere = value;
            break;
        case 0x53:
            mNumParticles = value;
            break;
        case 7:
            tequilaReaderCopyParam(reader, value, &param, &mRadius);
            break;
        case 0x54:
            mHollow = value;
            break;
        case 0x55:
            mfRandomSX = aux;
            break;
        case 0x56:
            mfRandomSY = aux;
            break;
        case 0x57:
            mfRandomSZ = aux;
            break;
        case 0x7B:
            tequilaReaderCopyParam(reader, value, &param, &mPosX);
            break;
        case 0x7C:
            tequilaReaderCopyParam(reader, value, &param, &mPosY);
            break;
        case 0x7D:
            tequilaReaderCopyParam(reader, value, &param, &mPosZ);
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaShape::writeProperties(sTequilaWriter* writer) {
    tequilaWriteInt(writer, 0x50, mType);
    tequilaWriteInt(writer, 0x51, mRingAxis);
    tequilaWriteInt(writer, 0x52, mHemisphere);
    tequilaWriteInt(writer, 0x53, mNumParticles);
    tequilaWriteParam(writer, 7, &mRadius);
    tequilaWriteInt(writer, 0x54, mHollow);
    tequilaWriteFloat(writer, 0x55, mfRandomSX);
    tequilaWriteFloat(writer, 0x56, mfRandomSY);
    tequilaWriteFloat(writer, 0x57, mfRandomSZ);
    tequilaWriteParam(writer, 0x7B, &mPosX);
    tequilaWriteParam(writer, 0x7C, &mPosY);
    tequilaWriteParam(writer, 0x7D, &mPosZ);
}

// a vector from its four floats (tequilaVec4MakeXyz is an out-of-line copy for w 0)
static inline void setVector(sVector4* v, f32 x, f32 y, f32 z, f32 w) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

// places a new particle of the sphere: index of count (-1: the node's own count) on the ring (mType 0) in the plane
// mRingAxis, or at random in the ball (1, on its surface when mHollow is set, the upper half when mHemisphere is) or the box (2)
void cTequilaShape::placeParticle(sTequilaParticle* particle, int index, int count, f32 time) {
    if (count == -1) {
        count = mNumParticles;
    }
    f32 radius = valueAt(&mRadius, particle, time);
    switch (mType) {
    case 0: {
        f32 angle = 6.2831855f * (f32)index / (f32)count;
        f32 sine = mathSine(angle);
        f32 cosine = mathCosine(angle);
        switch (mRingAxis) {
        case 0:
            setVector(&particle->mPosition, 0.0f, sine * radius, -cosine * radius, 0.0f);
            break;
        case 1:
            setVector(&particle->mPosition, sine * radius, 0.0f, -cosine * radius, 0.0f);
            break;
        case 2:
            setVector(&particle->mPosition, sine * radius, -cosine * radius, 0.0f, 0.0f);
            break;
        }
        break;
    }
    case 1: {
        setVector(&particle->mPosition, randomIn(1.0f), randomIn(1.0f), randomIn(1.0f), 0.0f);
        f32 length = psSqrtNewtonHalfFirst(psLengthSq3(&particle->mPosition));
        if (length != 0.0f) {
            f32 inverse = 1.0f / length;
            psScaleXyInPlace(&particle->mPosition, inverse);
            particle->mPosition.z *= inverse;
        }
        if (mHollow != 0) {
            psScaleXyInPlace(&particle->mPosition, radius);
            particle->mPosition.z *= radius;
        } else {
            f32 scale = randomIn(radius);
            psScaleXyInPlace(&particle->mPosition, scale);
            particle->mPosition.z *= scale;
        }
        if (mHemisphere != 0) {
            particle->mPosition.y = __fabsf(particle->mPosition.y);
        }
        break;
    }
    case 2:
        setVector(&particle->mPosition, mfRandomSX * randomIn(radius), mfRandomSY * randomIn(radius), mfRandomSZ * randomIn(radius), 0.0f);
        break;
    case 3:     // no code
        break;
    }
    f32 offsetX = valueAt(&mPosX, particle, time);
    f32 offsetY = valueAt(&mPosY, particle, time);
    f32 offsetZ = valueAt(&mPosZ, particle, time);
    sVector4 offset(offsetX, offsetY, offsetZ, 0.0f);
    sumVec3(&particle->mPosition, &particle->mPosition, &offset);
}

extern "C" {

sVector4* tequilaVec4MakeXyz(sVector4* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = 0.0f;
    return v;
}

}

const char* cTequilaTrail::getTypeName() {
    return "Trail";
}

const char* cTequilaTrail::getTypeShortName() {
    return "TRL";
}

u32 cTequilaTrail::getDrawFlags() {
    u32 flags = 0;
    if (mpColourRange) {
        flags = mpColourRange->getDrawFlags();
    }
    if (mpImpactSpawnee) {
        flags |= mpImpactSpawnee->getDrawFlags();
    }
    mDrawFlags |= flags;
    return mDrawFlags;
}

extern sVector4 sZeroVec4Particles;      // the zero vector, defined with the unit's data below

// reads the trail's properties
int cTequilaTrail::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    mDrawFlags = 1;
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0xD:
            mpTexture = tequilaFindOrCreateSet(text, mBlendMode + 1);
            break;
        case 0xF:
            mBlendMode = value;
            break;
        case 0x58:
            mfWidth = aux;
            break;
        case 0x5A:
            mfStartWidth = aux;
            break;
        case 0x59:
            mNumPoints = value;
            break;
        case 0x12:
            tequilaReaderSetNodeSlot(reader, value, &mpColourRange);
            break;
        case 0x5B:
            mfWiggleFactor = aux;
            break;
        case 0x5C:
            mfDisperseRate = aux;
            break;
        case 9:
            mGravity = value;
            break;
        case 0x24:
            mLife = value;
            break;
        case 0x5D:
            mTaperStart = value;
            break;
        case 0x5E:
            mWidthWithLife = value;
            break;
        case 0x50:
            mType = value;
            break;
        case 0x8A:
            tequilaReaderSetNodeSlot(reader, value, &mpImpactSpawnee);
            break;
        case 0x2B:
            mTransmitFoR = value;
            break;
        case 0x5F:
            mFadePoint = value;
            break;
        case 0x60:
            mUseSegmentLength = value;
            break;
        case 0x61:
            mfSegmentLength = aux;
            break;
        case 0x62:
            mManualWiggleEnabled = value;
            break;
        case 0x63:
            tequilaReaderCopyParam(reader, value, &param, &mWiggleLength);
            break;
        case 0x64:
            tequilaReaderCopyParam(reader, value, &param, &mYawLength);
            break;
        case 0x65:
            mFlat = value;
            break;
        case 0x66:
            mFadeTail = value;
            break;
        case 0x67:
            mTrailTile = value;
            break;
        case 0x68:
            mXFrameNum = value;
            break;
        case 0x69:
            mXFrameStart = value;
            break;
        case 0x6A:
            mXFrameCount = value;
            break;
        case 0x6B:
            mYFrameNum = value;
            break;
        case 0x6C:
            mYFrameStart = value;
            break;
        case 0x6D:
            mYFrameCount = value;
            break;
        case 0x15:
            mfAnimSpeed = aux;
            break;
        case 0x4E:
            mSorted |= (value ? 1 : 0);
            break;
        case 0x4F:
            tequilaNodeSetMode(this, value);
            tequilaNodeSetDrawFlagsFromMode(this, value);
            break;
        case 0x10:
            if (value == -1) {
                mXFrameNum = 1;
                mYFrameNum = 1;
                mXFrameStart = 0;
                mYFrameStart = 0;
            } else {
                mXFrameStart = value % 4;
                mYFrameStart = value / 4;
            }
            break;
        }
    } while (tag != 6);
    tequilaTrailComputeRatios(this);
    return 1;
}

// writes the trail's properties (the tags slot 9 reads)
void cTequilaTrail::writeProperties(sTequilaWriter* writer) {
    tequilaWriteInt(writer, 0xF, mBlendMode);
    if (mpTexture) {
        tequilaWriteText(writer, 0xD, reinterpret_cast<const char*>(mpTexture));     // a list starts with its name
    }
    tequilaWriteFloat(writer, 0x58, mfWidth);
    tequilaWriteFloat(writer, 0x5A, mfStartWidth);
    tequilaWriteInt(writer, 0x59, mNumPoints);
    tequilaWriteNodeName(writer, 0x12, mpColourRange);
    tequilaWriteFloat(writer, 0x5B, mfWiggleFactor);
    tequilaWriteFloat(writer, 0x5C, mfDisperseRate);
    tequilaWriteInt(writer, 9, mGravity);
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteInt(writer, 0x5D, mTaperStart);
    tequilaWriteInt(writer, 0x5E, mWidthWithLife);
    tequilaWriteInt(writer, 0x50, mType);
    tequilaWriteNodeName(writer, 0x8A, mpImpactSpawnee);
    tequilaWriteInt(writer, 0x2B, mTransmitFoR);
    tequilaWriteInt(writer, 0x5F, mFadePoint);
    tequilaWriteInt(writer, 0x60, mUseSegmentLength);
    tequilaWriteFloat(writer, 0x61, mfSegmentLength);
    tequilaWriteInt(writer, 0x62, mManualWiggleEnabled);
    tequilaWriteParam(writer, 0x63, &mWiggleLength);
    tequilaWriteParam(writer, 0x64, &mYawLength);
    tequilaWriteInt(writer, 0x65, mFlat);
    tequilaWriteInt(writer, 0x66, mFadeTail);
    tequilaWriteInt(writer, 0x67, mTrailTile);
    tequilaWriteInt(writer, 0x68, mXFrameNum);
    tequilaWriteInt(writer, 0x69, mXFrameStart);
    tequilaWriteInt(writer, 0x6A, mXFrameCount);
    tequilaWriteInt(writer, 0x6B, mYFrameNum);
    tequilaWriteInt(writer, 0x6C, mYFrameStart);
    tequilaWriteInt(writer, 0x6D, mYFrameCount);
    tequilaWriteFloat(writer, 0x15, mfAnimSpeed);
    tequilaWriteInt(writer, 0x4E, mSorted & 1);
    tequilaWriteInt(writer, 0x4F, mMode);
}

void cTequilaTrail::startParticle(sTequilaParticle* particle) {
    particle->mTimeLeft = (f32)mLife;
    particle->mCount = 0;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
}

extern "C" {

// count: the node's, or (mUseSegmentLength) one per mfSegmentLength of the frame's distance from its mark, plus 3; the texture frame starts at mYFrameStart
static inline f32 zSquaredPlus(f32 z, f32 sum) {
    return z * z + sum;
}

static inline f32 lengthFromPair(const sVector4* offset, f32 dxy) {
    f32 sum = psPairSumSq(dxy);
    return squareRoot(zSquaredPlus(offset->z, sum));
}

void tequilaTrailAllocSegments(cTequilaTrail* trail, sTequilaParticle* particle) {
    if (trail->mType == 0) {
        particle->mCount = trail->mNumPoints;
    } else {
        sTequilaFrame* frame = particle->mpFrame;
        if (!frame) {
            return;
        }
        if (trail->mUseSegmentLength != 0) {
            sVector4 offset;
            f32 dxy = psSubVec3KeepXy(&offset, &frame->mTranslation, frame->mPosition);
            f32 distance = lengthFromPair(&offset, dxy);
            particle->mCount = (int)(distance / trail->mfSegmentLength) + 3;
        } else {
            particle->mCount = trail->mNumPoints;
        }
    }
    if (tequilaParticleAllocBuffer(particle, particle->mCount * 64 + 4)) {
        sTequilaTrailSegment* segment = trailSegments(particle);
        for (int i = 0; i < particle->mCount; i++) {
            segment->mActive = 0;
            segment->mfSize = 0.2f;
            segment++;
        }
        ((sTequilaTrailData*)particle->mpUserData)->mCount = 0;
        particle->mAnimFrame = (f32)trail->mYFrameStart;
    } else {
        particle->mCount = 0;
    }
}

u8* tequilaFrameGetPosition(sTequilaFrame* frame) {
    return frame->mPosition;
}

sTequilaTrailSegment* tequilaTrailGetSegments(cTequilaTrail* trail, sTequilaParticle* particle) {
    return trailSegments(particle);
}

}

// a vector made in place as a temporary
static inline const sVector4* madeVec4(f32 x, f32 y, f32 z, f32 w) {
    sVector4 v;
    return tequilaVec4Make(&v, x, y, z, w);
}

// a random offset, each axis within +-factor, made in place as a temporary
static inline const sVector4* scatterVec4(const f32& factor) {
    sVector4 v;
    return tequilaVec4Make(&v, tequilaRandomInRange(factor), tequilaRandomInRange(factor), tequilaRandomInRange(factor), 0.0f);
}

// one step of a trail particle: the segments drift, the texture frame advances. Mode 0 adds a point per step (one per
// key of the frame's path when the frame has one); mode 1 lays all the points out at once along the frame's last move. The
// result is 1 (the particle is done) in mode 1 once it has no frame.
int cTequilaTrail::updateParticle(sTequilaParticle* particle) {
    bool fresh = false;
    if (particle->mpUserData == 0) {
        tequilaTrailAllocSegments(this, particle);
        if (particle->mpUserData == 0) {
            return 0;
        }
        fresh = true;
    }
    if (mGravity != 0) {
        particle->mVelocityY = particle->mVelocityY - 0.2452f * tequilaSystemGetStep(&gTequilaParticleSystem);
    }
    if (mfDisperseRate != 0.0f) {
        sTequilaTrailSegment* segment;
        for (int i = 0; i < particle->mCount; i++) {
            segment = tequilaTrailGetSegments(this, particle) + i;
            if (segment->mActive) {
                sVector4 step;
                vec4DefaultConstructTequila(&step);
                tequilaVec3Scale(&step, &segment->mDrift, tequilaSystemGetStep(&gTequilaParticleSystem));
                tequilaVec3AddInPlace(&segment->mPosition, &step);
            }
        }
    }
    if (mfAnimSpeed > 0.0f) {
        particle->mAnimFrame += mfAnimSpeed * tequilaSystemGetStep(&gTequilaParticleSystem);
        if (particle->mAnimFrame >= (f32)(mYFrameStart + mYFrameCount)) {
            particle->mAnimFrame = (f32)mYFrameStart;
        }
    }
    switch (mType) {
    case 0:
        if (tequilaSystemGetFlag(&gTequilaParticleSystem)) {
            if (particle->mTimeLeft > 0.0f || particle->mTimeLeft < -1.0f) {
                if (particle->mpFrame && tequilaFrameGetSegments(particle->mpFrame)) {
                    if (tequilaFrameGetCount(particle->mpFrame) > 0 && !tequilaFrameIsStopping(particle->mpFrame)) {
                        int keys = tequilaFrameGetCount(particle->mpFrame);
                        sVector4 saved;
                        tequilaCopyVec4(&saved, tequilaFrameGetTranslation(particle->mpFrame));
                        sVector4 mark;
                        vec4DefaultConstructTequila(&mark);
                        for (int i = 0; i < keys; i++) {
                            u8* key = tequilaFrameGetSegment(particle->mpFrame, i);
                            tequilaCopyVec4Pairs(&mark, reinterpret_cast<const sVector4*>(key));
                            tequilaFrameSetTranslation(particle->mpFrame, &mark);
                            addPoint(particle, &particle->mPosition, reinterpret_cast<const sVector4*>(key + 0x10), particle->mRadius);
                        }
                        tequilaFrameSetTranslation(particle->mpFrame, &saved);
                    } else {
                        dropOldestPoint(particle);
                    }
                } else {
                    addPoint(particle, &particle->mPosition, 0, particle->mRadius);
                }
            } else {
                dropOldestPoint(particle);
            }
            if (particle->mTimeLeft > 0.0f) {
                int back = particle->mCount - (int)particle->mTimeLeft + 1;
                if (back > 0) {
                    tequilaTrailFreeReusedSegments(this, particle, back);
                }
            }
        }
        break;
    case 1:
        if (particle->mRadius > 0.001f) {
            if (particle->mTimeLeft < -1.0f || particle->mTimeLeft > (f32)mFadePoint) {
                if (particle->mpFrame) {
                    sVector4 position;
                    tequilaCopyVec4(&position, &particle->mPosition);
                    if (tequilaFrameIsRotationSet(particle->mpFrame)) {
                        tequilaRowsTransformVector(&position, tequilaFrameGetRows(particle->mpFrame), &position);
                    }
                    tequilaVec3AddInPlace(&position, tequilaFrameGetTranslation(particle->mpFrame));
                    sVector4 step;
                    vec4DefaultConstructTequila(&step);
                    tequilaVec3Sub(&step, reinterpret_cast<const sVector4*>(tequilaFrameGetPosition(particle->mpFrame)), &position);
                    tequilaVec3DivideInPlace(&step, (f32)(particle->mCount - 2));
                    int i;
                    sTequilaTrailSegment* segment = tequilaTrailGetSegments(this, particle);
                    sVector4 axisA;
                    vec4DefaultConstructTequila(&axisA);
                    sVector4 axisB;
                    vec4DefaultConstructTequila(&axisB);
                    if (mManualWiggleEnabled != 0) {
                        tequilaVec3Cross(&axisA, &step, madeVec4(0.0f, 0.0f, -1.0f, 0.0f));
                        f32 length = tequilaComputeVec3Length(&axisA);
                        if (length > 0.0001f) {
                            tequilaVec3DivideInPlace(&axisA, length);
                        } else {
                            tequilaVec4MakeXyz(&axisA, 1.0f, 0.0f, 0.0f);
                        }
                        tequilaVec3Cross(&axisB, &step, &axisA);
                        length = tequilaComputeVec3Length(&axisB);
                        if (length > 0.0001f) {
                            tequilaVec3DivideInPlace(&axisB, length);
                        } else {
                            tequilaVec4MakeXyz(&axisB, 0.0f, 1.0f, 0.0f);
                        }
                    }
                    particle->mStep = 0;
                    for (i = 0; i < particle->mCount; i++) {
                        sVector4 offset;
                        vec4DefaultConstructTequila(&offset);
                        if (mManualWiggleEnabled != 0) {
                            f32 along = (f32)i / (f32)(particle->mCount - 1);
                            f32 width = tequilaEvaluateParam(&mWiggleLength, particle, along);
                            f32 angle = tequilaEvaluateParam(&mYawLength, particle, along);
                            f32 sine;
                            f32 cosine;
                            tequilaLookupSinCos(&sine, &cosine, angle);
                            sVector4 side;
                            vec4DefaultConstructTequila(&side);
                            tequilaVec3Scale(&side, &axisB, sine * width);
                            tequilaVec3Scale(&offset, &axisA, cosine * width);
                            tequilaVec3AddInPlace(&offset, &side);
                        } else {
                            if (i == 1 || i == particle->mCount - 1) {
                                tequilaCopyVec4Pairs(&offset, &sZeroVec4Particles);
                            } else {
                                tequilaCopyVec4Pairs(&offset, scatterVec4(mfWiggleFactor));
                            }
                        }
                        segment->mActive = 1;
                        tequilaVec3Add(&segment->mPosition, &position, &offset);
                        segment->mfSize = particle->mRadius;
                        tequilaVec3Scale(&segment->mDrift, &offset, mfDisperseRate);
                        if (fresh) {
                            cTequilaNode* node = mpImpactSpawnee;
                            if (node && i > 1 && i < particle->mCount - 1) {
                                while (node && node->getType() == 4) {
                                    node = node->pickChild();
                                }
                                if (node) {
                                    bool attach = particle->mpFrame && (tequilaFrameGetFlags(particle->mpFrame) | 1);
                                    sTequilaParticle* born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
                                    if (born) {
                                        tequilaVec3Add(&born->mPosition, &position, &offset);
                                        tequilaStepParticle(&gTequilaParticleSystem, born);
                                        born->mpOwner->cullParticle(born);
                                    }
                                }
                            }
                        }
                        if (i != 0) {
                            tequilaVec3AddInPlace(&position, &step);
                        }
                        segment++;
                    }
                    particle->mStep = particle->mCount - 1;
                }
            }
        }
        break;
    }
    int done = 0;
    if (mType == 1 && particle->mpFrame == 0) {
        done = 1;
    }
    return done;
}

extern "C" {

u8* tequilaFrameGetSegments(sTequilaFrame* frame) {
    return frame->mpSegments;
}

s32 tequilaFrameGetCount(sTequilaFrame* frame) {
    return frame->mCount;
}

bool tequilaFrameIsStopping(sTequilaFrame* frame) {
    return frame->mStopRequest == 2;
}

u8* tequilaFrameGetSegment(sTequilaFrame* frame, int index) {
    return frame->mpSegments + index * 32;
}

// the engine stamps mTimeStamp with its time when it has one
void tequilaFrameSetTranslation(sTequilaFrame* frame, sVector4* position) {
    psCopyVec4Pairs(frame->mTranslation, position);
    if (-1.0f != frame->mTimeStamp) {
        frame->mTimeStamp = gParticleInterface->getTime();
    }
}

// the components computed x, y, z and stored x, z, y
void tequilaVec3Cross(sVector4* out, const sVector4* a, const sVector4* b) {
    f32 x = a->y * b->z - a->z * b->y;
    f32 y = a->z * b->x - a->x * b->z;
    f32 z = a->x * b->y - a->y * b->x;
    out->x = x;
    out->z = z;
    out->y = y;
}

void tequilaLookupSinCos(f32* sine, f32* cosine, f32 angle) {
    struct sEntry {
        f32 mSine;
        f32 mCosine;
    };
    sEntry* table = (sEntry*)((u8*)(0xE000 << 16) + 0xC00);
    u32 index = (u32)(81.48733f * angle) & 0x1FF;
    *sine = table[index].mSine;
    *cosine = table[index].mCosine;
}

}

// tequilaClearVec4 expanded
static inline void clearVec4(sVector4* v) {
    psSplatVec4(v, 0.0f);
}

// d.xyz = v.xyz * s
static inline void scaleVec3(sVector4* d, const sVector4* v, f32 s) {
    psScaleXy(d, v, s);
    d->z = v->z * s;
}

// a point copied by member, its z through a local: the value a rotation that follows reads back
static inline void copyPoint(sVector4* d, const sVector4* s) {
    d->x = s->x;
    d->y = s->y;
    f32 z = s->z;
    d->z = z;
    d->w = s->w;
}

static inline bool differs(const sVector4* a, const sVector4* b) {
    return a->x != b->x || a->y != b->y || a->z != b->z;
}

// adds a point to the ring of segments (mStep is the one last written): the position, in the frame's space, plus a
// random scatter of mfWiggleFactor once the ring has come round; nothing when it is where the last point is
void cTequilaTrail::addPoint(sTequilaParticle* particle, const sVector4* position, const sVector4* extra, f32 size) {
    sTequilaTrailSegment* segments = trailSegments(particle);
    if (segments) {
        s32 wasActive = segments[particle->mStep].mActive;
        sVector4 scatter;
        if (wasActive) {
            setVector(&scatter, randomIn(mfWiggleFactor), randomIn(mfWiggleFactor), randomIn(mfWiggleFactor), 0.0f);
        } else {
            clearVec4(&scatter);
        }
        sVector4 point;
        copyPoint(&point, position);
        sTequilaFrame* frame = particle->mpFrame;
        if (frame) {
            if (frame->mRotationSet) {
                psDotRows3Store(&point, frame->mRow, &point);
            }
            psAddVec3PairsTo(point, &particle->mpFrame->mTranslation);
        }
        sumVec3(&point, &point, &scatter);
        if (wasActive) {
            if (!differs(&point, &segments[particle->mStep].mPosition)) {
                return;
            }
        }
        particle->mStep++;
        if (particle->mStep >= particle->mCount) {
            particle->mStep = 0;
        }
        if (segments[particle->mStep].mActive == 0) {
            ((sTequilaTrailData*)particle->mpUserData)->mCount++;
        }
        segments[particle->mStep].mActive = 1;
        psCopyVec4(&segments[particle->mStep].mPosition, &point);
        segments[particle->mStep].mfSize = size;
        scaleVec3(&segments[particle->mStep].mDrift, &scatter, mfDisperseRate);
        if (extra) {
            psCopyVec4(&segments[particle->mStep].mSide, extra);
            segments[particle->mStep].mHasSide = 1;
        } else {
            segments[particle->mStep].mHasSide = 0;
        }
        particle->mHeadIndex = particle->mStep;
    }
}

extern "C" {

void tequilaTrailFreeSegment(cTequilaTrail* trail, sTequilaParticle* particle, int index) {
    sTequilaTrailSegment* segments = trailSegments(particle);
    if (segments) {
        sTequilaTrailSegment* segment = &segments[index];
        if (segment->mActive) {
            ((sTequilaTrailData*)particle->mpUserData)->mCount--;
            segment->mActive = 0;
        }
    }
}

// steps the particle's ring buffer and frees the segment it reaches
void cTequilaTrail::dropOldestPoint(sTequilaParticle* particle) {
    particle->mStep++;
    if (particle->mStep >= particle->mCount) {
        particle->mStep = 0;
    }
    tequilaTrailFreeSegment(this, particle, particle->mStep);
}

void tequilaTrailFreeReusedSegments(cTequilaTrail* trail, sTequilaParticle* particle, int back) {
    int index = particle->mStep - (particle->mCount - back);
    if (index < 0) {
        index += particle->mCount;
    }
    tequilaTrailFreeSegment(trail, particle, index);
    index++;
    if (index >= particle->mCount) {
        index = 0;
    }
    tequilaTrailFreeSegment(trail, particle, index);
}

void tequilaTrailComputeRatios(cTequilaTrail* trail) {
    if (trail->mXFrameCount < 1) {
        trail->mXFrameCount = 1;
    }
    if (trail->mYFrameCount < 1) {
        trail->mYFrameCount = 1;
    }
    trail->mfUStart = (f32)trail->mXFrameStart / (f32)trail->mXFrameNum;
    trail->mfUEnd = (f32)(trail->mXFrameStart + trail->mXFrameCount) / (f32)trail->mXFrameNum;
    trail->mfInvYFrameNum = 1.0f / (f32)trail->mYFrameNum;
}

}

void cTequilaTrail::stopParticle(sTequilaParticle* particle) {
    if (mType == 0) {
        sTequilaTrailData* data = (sTequilaTrailData*)particle->mpUserData;
        if (data) {
            particle->mTimeLeft = (f32)(data->mCount + 2);
        } else {
            particle->mTimeLeft = 0.0f;
        }
    } else {
        particle->mTimeLeft = (f32)mFadePoint;
    }
}

// how many segments the particle's trail holds
int cTequilaTrail::getPointCount(sTequilaParticle* particle) {
    int count = 0;
    if (particle) {
        sTequilaTrailData* data = (sTequilaTrailData*)particle->mpUserData;
        if (data) {
            count = data->mCount;
        }
    }
    return count;
}

const char* cTequilaMover::getTypeName() {
    return "Mover";
}

const char* cTequilaMover::getTypeShortName() {
    return "MOV";
}

// reads the mover's properties (tags 0x70-0x72 set a parameter's constant and clear its node, 0x73-0x75 take its node)
int cTequilaMover::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x6E:
            tequilaReaderCopyParam(reader, value, &param, &mGravityPC);
            break;
        case 0x6F:
            tequilaReaderCopyParam(reader, value, &param, &mMoverVelocityDamp);
            break;
        case 0x76:
            tequilaReaderCopyParam(reader, value, &param, &mYaw);
            break;
        case 0x77:
            tequilaReaderCopyParam(reader, value, &param, &mPitch);
            break;
        case 0x78:
            tequilaReaderCopyParam(reader, value, &param, &mRoll);
            break;
        case 0x79:
            mOrientationActive = value;
            break;
        case 0x7A:
            mOrientationAdd = value;
            break;
        case 0x7B:
            tequilaReaderCopyParam(reader, value, &param, &mPosX);
            break;
        case 0x7C:
            tequilaReaderCopyParam(reader, value, &param, &mPosY);
            break;
        case 0x7D:
            tequilaReaderCopyParam(reader, value, &param, &mPosZ);
            break;
        case 0x7E:
            mPosActive = value;
            break;
        case 0x70:
            mYaw.mfValue = aux;
            mYaw.mpNode = 0;
            break;
        case 0x71:
            mPitch.mfValue = aux;
            mPitch.mpNode = 0;
            break;
        case 0x72:
            mRoll.mfValue = aux;
            mRoll.mpNode = 0;
            break;
        case 0x73:
            tequilaReaderSetNodeSlot(reader, value, &mYaw.mpNode);
            break;
        case 0x74:
            tequilaReaderSetNodeSlot(reader, value, &mPitch.mpNode);
            break;
        case 0x75:
            tequilaReaderSetNodeSlot(reader, value, &mRoll.mpNode);
            break;
        case 6:
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaMover::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 0x6E, &mGravityPC);
    tequilaWriteParam(writer, 0x6F, &mMoverVelocityDamp);
    tequilaWriteInt(writer, 0x79, mOrientationActive);
    tequilaWriteInt(writer, 0x7A, mOrientationAdd);
    tequilaWriteParam(writer, 0x76, &mYaw);
    tequilaWriteParam(writer, 0x77, &mPitch);
    tequilaWriteParam(writer, 0x78, &mRoll);
    tequilaWriteInt(writer, 0x7E, mPosActive);
    tequilaWriteParam(writer, 0x7B, &mPosX);
    tequilaWriteParam(writer, 0x7C, &mPosY);
    tequilaWriteParam(writer, 0x7D, &mPosZ);
}

// one step of a mover particle: mGravityPC pulls on the velocity (gravity), mMoverVelocityDamp slows it (drag); mPosActive sets the
// position from the three position parameters; mOrientationActive turns the particle's axes by three angle parameters (mOrientationAdd: on top of
// the axes it has, else replacing them)
void cTequilaMover::moveParticle(sTequilaParticle* particle, f32 time) {
    particle->mVelocityY = particle->mVelocityY - 0.2452f * valueAt(&mGravityPC, particle, time) * valueOf(gTequilaParticleSystem.mStep);
    f32 drag = valueAt(&mMoverVelocityDamp, particle, time);
    f32 loss = 1.0f - drag;
    f32 step = gTequilaParticleSystem.mStep;
    psScaleXy(&particle->mVelocityX, &particle->mVelocityX, 1.0f - loss * step);
    particle->mVelocityZ *= 1.0f - loss * step;
    if (mPosActive) {
        f32 x = valueAt(&mPosX, particle, time);
        f32 y = valueAt(&mPosY, particle, time);
        f32 z = valueAt(&mPosZ, particle, time);
        particle->mPosition.x = x;
        particle->mPosition.y = y;
        particle->mPosition.z = z;
        particle->mPosition.w = 0.0f;
    }
    if (mOrientationActive) {
        if (mOrientationAdd) {
            f32 a = valueAt(&mYaw, particle, time);
            f32 b = valueAt(&mPitch, particle, time);
            f32 c = valueAt(&mRoll, particle, time);
            sTequilaAxes turn;
            tequilaAxesFromAngles(&turn, a, b, c);
            tequilaAxesMultiply(reinterpret_cast<sTequilaAxes*>(particle->mRow), reinterpret_cast<sTequilaAxes*>(particle->mRow), &turn);
        } else {
            f32 a = valueAt(&mYaw, particle, time);
            f32 b = valueAt(&mPitch, particle, time);
            f32 c = valueAt(&mRoll, particle, time);
            tequilaAxesFromAngles(reinterpret_cast<sTequilaAxes*>(particle->mRow), a, b, c);
        }
    }
}

const char* cTequilaFunction::getTypeName() {
    return "Function";
}

const char* cTequilaFunction::getTypeShortName() {
    return "FN";
}

// reads the function's properties
int cTequilaFunction::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x7F:
            tequilaReaderCopyParam(reader, value, &param, &mParamA);
            break;
        case 0x80:
            tequilaReaderCopyParam(reader, value, &param, &mParamB);
            break;
        case 0x81:
            tequilaReaderCopyParam(reader, value, &param, &mParamC);
            break;
        case 0x82:
            tequilaReaderCopyParam(reader, value, &param, &mParamD);
            break;
        case 0x83:
            mParamFunction = value;
            break;
        case 0x84:
            mClip = value;
            break;
        case 6:
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaFunction::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 0x7F, &mParamA);
    tequilaWriteParam(writer, 0x80, &mParamB);
    tequilaWriteParam(writer, 0x81, &mParamC);
    tequilaWriteParam(writer, 0x82, &mParamD);
    tequilaWriteInt(writer, 0x83, mParamFunction);
    tequilaWriteInt(writer, 0x84, mClip);
}

const char* cTequilaMesh::getTypeName() {
    return "Mesh";
}

const char* cTequilaMesh::getTypeShortName() {
    return "MESH";
}

// gives the engine back the mesh file object
cTequilaMesh::~cTequilaMesh() {
    gParticleInterface->destroyModel(mpMesh);
}

// reads the mesh's properties (the file name may carry a path: the part after the last backslash is the name)
int cTequilaMesh::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x24:
            mLife = value;
            break;
        case 9:
            mGravity = value;
            break;
        case 0xB:
            mBounce = value;
            break;
        case 0x89:
            mfAngularMomentum = aux;
            break;
        case 0x2B:
            mTransmitFoR = value;
            break;
        case 0x8B:
            mAutoCentre = value;
            break;
        case 0x88: {
            const char* separator = strrchr(text, '\\');
            if (separator) {
                mpMesh = gParticleInterface->createModel(separator + 1);
            } else {
                mpMesh = gParticleInterface->createModel(text);
            }
            break;
        }
        case 0x8A:
            tequilaReaderSetNodeSlot(reader, value, &mpImpactSpawnee);
            break;
        case 0x4E:
            mSorted |= (value ? 1 : 0);
            break;
        case 0x4F:
            tequilaNodeSetMode(this, value);
            tequilaNodeSetDrawFlagsFromMode(this, value);
            break;
        case 6:
        case 0xA:                          // read and ignored
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaMesh::writeProperties(sTequilaWriter* writer) {
    if (mpMesh) {
        tequilaWriteText(writer, 0x88, mpMesh->getName());
    }
    tequilaWriteInt(writer, 9, mGravity);
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteInt(writer, 0xB, mBounce);
    tequilaWriteFloat(writer, 0x89, mfAngularMomentum);
    tequilaWriteNodeName(writer, 0x8A, mpImpactSpawnee);
    tequilaWriteInt(writer, 0x2B, mTransmitFoR);
    tequilaWriteInt(writer, 0x8B, mAutoCentre);
    tequilaWriteInt(writer, 0x4E, mSorted & 1);
    tequilaWriteInt(writer, 0x4F, mMode);
}

// the engine's time read into a local
// starts a mesh particle: mTimeLeft is the length (mLife), the three angles are random numbers in (-mfAngularMomentum, mfAngularMomentum),
// mRadius is the size of the mesh resource, the light is half grey
void cTequilaMesh::startParticle(sTequilaParticle* particle) {
    particle->mTimeLeft = (f32)mLife;
    sVector4 angles(randomIn(mfAngularMomentum), randomIn(mfAngularMomentum), randomIn(mfAngularMomentum), 0.0f);
    particle->mSpriteV0 = angles.z;
    particle->mSpriteU1 = angles.y;
    particle->mStep = 0;
    particle->mSpriteU0 = angles.x;
    f32 time = gTequilaParticleSystem.mTime;
    particle->mBirthTime = time;
    if (mpMesh) {
        particle->mRadius = mpMesh->getSize();
    }
    particle->mLight.mChannel[2] = 0x80;
    particle->mLight.mChannel[1] = 0x80;
    particle->mLight.mChannel[0] = 0x80;
    particle->mLight.mChannel[3] = 0xFF;
}

// out = rows^T * v (the inverse of the rotation the rows make): the columns built z, y, x, copied into an axes block
// and run through the rows' dot
static inline void columnsDot(sVector4* out, const sVector4* rows, const sVector4* v) {
    psColumnsDotRows3(out, rows, v);
}

// one step of a mesh particle: it turns and falls until it lands. With mBounce set it is put on the terrain once (in the
// world, then back in its frame), stops moving and starts a particle of the child node (mpImpactSpawnee) in its place
int cTequilaMesh::updateParticle(sTequilaParticle* particle) {
    if (!(particle->mHeadIndex & 1)) {
        if (gTequilaParticleSystem.mFlag) {
            sTequilaAxes turn;
            f32 c = particle->mSpriteV0;
            f32 b = particle->mSpriteU1;
            f32 a = particle->mSpriteU0;
            tequilaAxesFromAngles(&turn, a, b, c);
            tequilaAxesMultiply(reinterpret_cast<sTequilaAxes*>(particle->mRow), reinterpret_cast<sTequilaAxes*>(particle->mRow), &turn);
        }
        if (mGravity) {
            f32 step = gTequilaParticleSystem.mStep;
            particle->mVelocityY = particle->mVelocityY - 0.2452f * step;
        }
    }
    if (mBounce && !(particle->mHeadIndex & 1)) {
        sVector4 landed;
        sVector4 position;
        psPointToFrameWorld(&position, &particle->mPosition, &particle->mpFrame);
        if (tequilaClampPointToTerrain(&gTequilaParticleSystem, particle->mRadius / 10.0f, &position, &landed)) {
            if (particle->mpFrame) {
                psSubVec3Fn(&landed, &landed, &particle->mpFrame->mTranslation);
                if (valueOf(particle->mpFrame)->mRotationSet) {
                    columnsDot(&landed, valueOf(particle->mpFrame)->mRow, &landed);
                }
            }
            psCopyVec4(&particle->mPosition, &landed);
            psCopyVec4(velocityOf(particle), &sZeroVec4Particles);
            particle->mHeadIndex |= 1;
            cTequilaNode* node = mpImpactSpawnee;
            while (node && node->getType() == 4) {
                node = node->pickChild();
            }
            if (node) {
                int attach = 0;
                if (particle->mpFrame && (particle->mpFrame->mFlags | 1)) {
                    attach = 1;
                }
                sTequilaParticle* born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
                if (born) {
                    psCopyVec4(&born->mPosition, &particle->mPosition);
                    tequilaPlaceParticleInFrame(this, born, particle->mpFrame, mTransmitFoR, 0.0f);
                    tequilaStepParticle(&gTequilaParticleSystem, born);
                    born->mpOwner->cullParticle(born);
                }
            }
        }
    }
    return 0;
}

const char* cTequilaFrameOfReference::getTypeName() {
    return "Frame of Reference";
}

const char* cTequilaFrameOfReference::getTypeShortName() {
    return "FoR";
}

u32 cTequilaFrameOfReference::getDrawFlags() {
    u32 flags = 0;
    if (mpInitial) {
        flags = mpInitial->getDrawFlags();
    }
    if (mpDeath) {
        flags |= mpDeath->getDrawFlags();
    }
    if (mpMover) {
        flags |= mpMover->getDrawFlags();
    }
    mDrawFlags = flags;
    return flags;
}

int cTequilaFrameOfReference::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x8C:
            tequilaReaderSetNodeSlot(reader, value, &mpInitial);
            break;
        case 0x8D:
            tequilaReaderSetNodeSlot(reader, value, &mpDeath);
            break;
        case 0x32:
            tequilaReaderSetNodeSlot(reader, value, &mpMover);
            break;
        case 6:
            break;
        }
    } while (tag != 6);
    return 1;
}

void cTequilaFrameOfReference::writeProperties(sTequilaWriter* writer) {
    tequilaWriteNodeName(writer, 0x8C, mpInitial);
    tequilaWriteNodeName(writer, 0x8D, mpDeath);
    tequilaWriteNodeName(writer, 0x32, mpMover);
}

void cTequilaFrameOfReference::startParticle(sTequilaParticle* particle) {
    particle->mStep = 0;
    particle->mTimeLeft = -2.0f;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
    particle->mpLinked = 0;
}

// one step of a frame-of-reference particle. The first step makes the particle's handle (mpUserData) and starts the
// child mpInitial on it; every step hands the particle's place to the handle. When the handle's effect is over the particle ends
// (result 1) and the child mpDeath is born with its position and axes
int cTequilaFrameOfReference::updateParticle(sTequilaParticle* particle) {
    int result = 0;
    if (particle->mpFrame && particle->mpUserData) {
        effectHandleSetFrameFlags(static_cast<cHandleBase*>(particle->mpUserData), particle->mpFrame->mFlags);
    }
    if (mpMover) {
        mpMover->moveParticle(particle, 1.0f);
    }
    if (particle->mStep == 0) {
        particle->mStep = 1;
        particle->mpUserData = new cHandleBase;
        if (!particle->mpUserData) {
            return 0;
        }
        cHandleBase* made = static_cast<cHandleBase*>(particle->mpUserData);
        cTequilaNode* node = mpInitial;
        while (node && node->getType() == 4) {
            node = node->pickChild();
        }
        if (node) {
            int attach = 0;
            if (particle->mpFrame && (particle->mpFrame->mFlags | 1)) {
                attach = 1;
            }
            particle->mpLinked = tequilaStartParticle(&gTequilaParticleSystem, node, static_cast<cEffectHandle*>(made), &sZeroVec4Particles, 0, attach, 0);
        }
    }
    cHandleBase* handle = static_cast<cHandleBase*>(particle->mpUserData);
    if (!handle) {
        return 1;
    }
    tequilaApplyParticleToHandle(this, particle, particle->mpFrame, handle);
    if (particle->mpFrame) {
        effectHandleSetTimeStamp(handle, particle->mpFrame->mTimeStamp);
    }
    if (!handle->isActive()) {
        result = 1;
        cTequilaNode* node = mpDeath;
        while (node && node->getType() == 4) {
            node = node->pickChild();
        }
        if (node) {
            int attach = 0;
            if (particle->mpFrame && (particle->mpFrame->mFlags | 1)) {
                attach = 1;
            }
            sTequilaParticle* born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
            if (born) {
                psCopyVec4(&born->mPosition, &particle->mPosition);
                psCopyVec4HiFirst(&born->mRow[0], &particle->mRow[0]);
                psCopyVec4HiFirst(&born->mRow[1], &particle->mRow[1]);
                psCopyVec4HiFirst(&born->mRow[2], &particle->mRow[2]);
                particle->mpLinked = born;
                tequilaPlaceParticleInFrame(this, born, particle->mpFrame, 1, 0.0f);
            } else {
                particle->mpLinked = 0;
                result = 0;
            }
        }
    }
    return result;
}

// stops the particle's effect and frees its handle
int cTequilaFrameOfReference::releaseUserData(sTequilaParticle* particle) {
    cHandleBase* handle = (cHandleBase*)particle->mpUserData;
    if (handle) {
        handle->stop(1);
        delete handle;
    }
    return 0;
}

const char* cTequilaProcMesh::getTypeName() {
    return "Proc. Mesh";
}

const char* cTequilaProcMesh::getTypeShortName() {
    return "PMESH";
}

// reads the procedural mesh's properties
int cTequilaProcMesh::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    mDrawFlags = 1;
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x50:
            mType = value;
            break;
        case 0x24:
            mLife = value;
            break;
        case 0xF:
            mBlendMode = value;
            break;
        case 0xD:
            mpTexture = tequilaFindOrCreateSet(text, mBlendMode + 1);
            break;
        case 0x12:
            tequilaReaderSetNodeSlot(reader, value, &mpColourRange);
            break;
        case 0x98:
            tequilaReaderSetNodeSlot(reader, value, &mpColourRange2);
            break;
        case 0x8E:
            tequilaReaderCopyParam(reader, value, &param, &mTileU);
            break;
        case 0x8F:
            tequilaReaderCopyParam(reader, value, &param, &mTileV);
            break;
        case 0x90:
            tequilaReaderCopyParam(reader, value, &param, &mScrollU);
            break;
        case 0x91:
            tequilaReaderCopyParam(reader, value, &param, &mScrollV);
            break;
        case 0x92:
            mCylinderNumPtsAxial = value;
            break;
        case 0x93:
            mCylinderNumPtsRadial = value;
            break;
        case 0x94:
            tequilaReaderCopyParam(reader, value, &param, &mCylinderRadius);
            break;
        case 0x95:
            tequilaReaderCopyParam(reader, value, &param, &mCylinderRadius2);
            break;
        case 0x96:
            tequilaReaderCopyParam(reader, value, &param, &mCylinderLength);
            break;
        case 0x97:
            mCylinderCentre = value;
            break;
        case 0x99:
            mSphereNumPtsAx = value;
            break;
        case 0x9A:
            mSphereNumPtsRad = value;
            break;
        case 0x9B:
            tequilaReaderCopyParam(reader, value, &param, &mSphereRadiusTime);
            break;
        case 0x9C:
            tequilaReaderCopyParam(reader, value, &param, &mSphereLatitudeStart);
            break;
        case 0x9D:
            tequilaReaderCopyParam(reader, value, &param, &mSphereLatitudeEnd);
            break;
        case 0x9E:
            tequilaReaderCopyParam(reader, value, &param, &mSphereLongitudeStart);
            break;
        case 0x9F:
            tequilaReaderCopyParam(reader, value, &param, &mSphereLongitudeEnd);
            break;
        case 0x4E:
            mSorted |= (value ? 1 : 0);
            break;
        case 0x4F:
            tequilaNodeSetMode(this, value);
            tequilaNodeSetDrawFlagsFromMode(this, value);
            break;
        case 6:
        case 0xE:                          // read and ignored
            break;
        }
    } while (tag != 6);
    return 1;
}

// writes the procedural mesh's properties (the tags slot 9 reads)
void cTequilaProcMesh::writeProperties(sTequilaWriter* writer) {
    tequilaWriteInt(writer, 0x50, mType);
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteInt(writer, 0xF, mBlendMode);
    if (mpTexture) {
        tequilaWriteText(writer, 0xD, mpTexture->mName);
    }
    tequilaWriteNodeName(writer, 0x12, mpColourRange);
    tequilaWriteNodeName(writer, 0x98, mpColourRange2);
    tequilaWriteParam(writer, 0x8E, &mTileU);
    tequilaWriteParam(writer, 0x8F, &mTileV);
    tequilaWriteParam(writer, 0x90, &mScrollU);
    tequilaWriteParam(writer, 0x91, &mScrollV);
    tequilaWriteInt(writer, 0x92, mCylinderNumPtsAxial);
    tequilaWriteInt(writer, 0x93, mCylinderNumPtsRadial);
    tequilaWriteParam(writer, 0x94, &mCylinderRadius);
    tequilaWriteParam(writer, 0x95, &mCylinderRadius2);
    tequilaWriteParam(writer, 0x96, &mCylinderLength);
    tequilaWriteInt(writer, 0x97, mCylinderCentre);
    tequilaWriteInt(writer, 0x99, mSphereNumPtsAx);
    tequilaWriteInt(writer, 0x9A, mSphereNumPtsRad);
    tequilaWriteParam(writer, 0x9B, &mSphereRadiusTime);
    tequilaWriteParam(writer, 0x9C, &mSphereLatitudeStart);
    tequilaWriteParam(writer, 0x9D, &mSphereLatitudeEnd);
    tequilaWriteParam(writer, 0x9E, &mSphereLongitudeStart);
    tequilaWriteParam(writer, 0x9F, &mSphereLongitudeEnd);
    tequilaWriteInt(writer, 0x4E, mSorted & 1);
    tequilaWriteInt(writer, 0x4F, mMode);
}

void cTequilaProcMesh::startParticle(sTequilaParticle* particle) {
    particle->mTimeLeft = (f32)mLife;
    particle->mRadius = 1.0f;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
}

// counts the frames (wrapping at 0x4000)
int cTequilaProcMesh::updateParticle(sTequilaParticle*) {
    mSeed++;
    if (mSeed > 0x4000) {
        mSeed -= 0x4000;
    }
    return 0;
}

int cTequilaProcMesh::getPointCount(sTequilaParticle*) {
    return 0;
}

const char* cTequilaCommand::getTypeName() {
    return "Command";
}

const char* cTequilaCommand::getTypeShortName() {
    return "COM";
}

int cTequilaCommand::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 0x24:
            mLife = value;
            break;
        case 0xA0:
            strncpy(mText, text, 0x100);
            mCommand = gParticleInterface->findCommand(mText);
            break;
        }
    } while (tag != 6);
    return 1;
}

// the root's slot 38 (the default finds nothing)
int cParticleInterface::findCommand(const char*) {
    return -1;
}

void cTequilaCommand::writeProperties(sTequilaWriter* writer) {
    tequilaWriteInt(writer, 0x24, mLife);
    tequilaWriteText(writer, 0xA0, mText);
}

void cTequilaCommand::startParticle(sTequilaParticle* particle) {
    particle->mStep = 0;
    particle->mBirthTime = gTequilaParticleSystem.mTime;
}

// the axes as three rows; copying it moves the rows one float at a time, as the by-value rotation argument of slots 39 and 40 does
struct sAxesRows {
    sVector4 mRow[3];
};

// the translation add stores z separately, so mpFrame is loaded again for tequilaAxesMultiply
// state 0 calls the root's slot 40 (by id mCommand) or slot 39 (by name) with the particle's position and axes (through its
// frame) and keeps the result in mCount; state 1 passes mCount to slot 41 once mbFinished is set
int cTequilaCommand::updateParticle(sTequilaParticle* particle) {
    switch (particle->mStep) {
    case 0: {
        sVector4 position;
        sAxesRows axes;
        if (particle->mpFrame) {
            rowsDot(&position, particle->mpFrame->mRow, &particle->mPosition);
            psAddVec3StoreZ(&position, &position, &particle->mpFrame->mTranslation);
            tequilaAxesMultiply(reinterpret_cast<sTequilaAxes*>(&axes), reinterpret_cast<sTequilaAxes*>(particle->mRow),
                                reinterpret_cast<sTequilaAxes*>(particle->mpFrame->mRow));
        } else {
            psCopyVec4(&position, &particle->mPosition);
            psCopyVec4HiFirst(&axes.mRow[0], &particle->mRow[0]);
            psCopyVec4HiFirst(&axes.mRow[1], &particle->mRow[1]);
            psCopyVec4HiFirst(&axes.mRow[2], &particle->mRow[2]);
        }
        if (mCommand != -1) {
            sAxesRows rotation = axes;
            particle->mCount = gParticleInterface->startCommand(reinterpret_cast<void*>(mCommand), &position, reinterpret_cast<sTequilaAxes*>(&rotation));
        } else {
            sAxesRows rotation = axes;
            particle->mCount = gParticleInterface->startNamedCommand(mText, &position, reinterpret_cast<sTequilaAxes*>(&rotation));
        }
        particle->mStep = 1;
        break;
    }
    case 1:
        if (particle->mbFinished) {
            gParticleInterface->stopCommand(particle->mCount);
            particle->mStep = 2;
        }
        break;
    }
    return 0;
}

int cParticleInterface::startCommand(void*, const sVector4*, const sTequilaAxes*) {
    return 0;
}

int cParticleInterface::startNamedCommand(void*, const sVector4*, const sTequilaAxes*) {
    return 0;
}

void cParticleInterface::stopCommand(int) {
}

const char* cTequilaPomPom::getTypeName() {
    return "PomPom";
}

const char* cTequilaPomPom::getTypeShortName() {
    return "POM";
}

void cTequilaPomPom::startParticle(sTequilaParticle* particle) {
    particle->mBirthTime = -1.0f;
    particle->mTimeLeft = -2.0f;
}

// while the particle's mBirthTime is below 0, spawns mPomPomNumParticles children in a row (mPomPomLen long, along axis mPomPomAxis) and counts them there
int cTequilaPomPom::updateParticle(sTequilaParticle* particle) {
    cTequilaNode* node = mpPomPomSpawnPd;
    if (!node) {
        return 1;
    }
    if (particle->mBirthTime > 0.0f) {
        return 0;
    }
    if (particle->mBirthTime == 0.0f) {
        return 1;
    }
    particle->mTimeLeft = -2.0f;
    sVector4 step;
    sVector4 position;
    psCopyVec4HiFirst(&position, &particle->mPosition);
    switch (mPomPomAxis) {
    case 0:
        step.x = 1.0f;
        step.y = 0.0f;
        step.z = 0.0f;
        step.w = 0.0f;
        break;
    case 1:
        step.x = 0.0f;
        step.y = 1.0f;
        step.z = 0.0f;
        step.w = 0.0f;
        break;
    case 2:
        step.x = 0.0f;
        step.y = 0.0f;
        step.z = 1.0f;
        step.w = 0.0f;
        break;
    }
    particle->mBirthTime = 0.0f;
    f32 length = valueAt(&mPomPomLen, particle, particle->mTimeLeft);
    f32 spacing = length / (f32)(mPomPomNumParticles - 1);
    f32 count = (f32)mPomPomNumParticles;
    psScaleXyInPlace(&step, spacing);
    step.z *= spacing;
    for (int i = 0; i < mPomPomNumParticles; i++) {
        while (node && node->getType() == 4) {
            node = node->pickChild();
        }
        int attach = 0;
        if (particle->mpFrame && (particle->mpFrame->mFlags | 1)) {
            attach = 1;
        }
        sTequilaParticle* born = tequilaAcquireParticle(&gTequilaParticleSystem, node, attach, particle);
        if (born) {
            particle->mBirthTime += 1.0f;
            psCopyVec4HiFirst(&born->mPosition, &position);
            psAddVec3StoreZ(&position, &position, &step);
            f32& time = born->mParentPhase;
            time = (f32)i / (f32)mPomPomNumParticles;
            born->mpParent = particle;
            f32 scale = valueAt(&mPomPomRadius, born->mpParent, time);
            born->mRadius *= scale;
            born->mpFrame = particle->mpFrame;
            born->mTimeLeft = -2.0f;
        }
    }
    return 0;
}

void cTequilaPomPom::drawParticle(sTequilaParticle*) {
}

int cTequilaPomPom::readProperties(sTequilaReader* reader) {
    int value;
    f32 aux;
    int tag;
    sTequilaParam param;
    char text[1000];
    do {
        tequilaReadParameterLine(reader, &tag, &value, &aux, text, &param);
        switch (tag) {
        case 6:
            break;
        case 0xA1:
            tequilaReaderCopyParam(reader, value, &param, &mPomPomLen);
            break;
        case 0xA2:
            mPomPomNumParticles = value;
            break;
        case 0xA3:
            tequilaReaderCopyParam(reader, value, &param, &mPomPomRadius);
            break;
        case 0xA4:
            mPomPomAxis = value;
            break;
        case 0xA5:
            mPomPomLife = value;
            break;
        case 0xA6:
            tequilaReaderSetNodeSlot(reader, value, &mpPomPomColourRange);
            break;
        case 0xA7:
            tequilaReaderSetNodeSlot(reader, value, &mpPomPomSpawnPd);
            break;
        }
    } while (tag != 6);
    return 1;
}

// takes the mode of the node it drives
void cTequilaPomPom::finishLoading() {
    cTequilaNode* node = mpPomPomSpawnPd;
    if (node) {
        cTequilaNode* found = node;
        if (node->getType() == 4) {
            cTequilaSelector* selector = (cTequilaSelector*)node;
            found = 0;
            for (int i = 0; i < 4; i++) {
                found = selector->mpChildren[i];
                if (found) {
                    break;
                }
            }
        }
        if (found) {
            int mode = mpPomPomSpawnPd->mMode;
            tequilaNodeSetMode(this, mode);
            tequilaNodeSetDrawFlagsFromMode(this, mode);
        }
    }
}

void cTequilaPomPom::writeProperties(sTequilaWriter* writer) {
    tequilaWriteParam(writer, 0xA1, &mPomPomLen);
    tequilaWriteParam(writer, 0xA3, &mPomPomRadius);
    tequilaWriteInt(writer, 0xA2, mPomPomNumParticles);
    tequilaWriteInt(writer, 0xA4, mPomPomAxis);
    tequilaWriteInt(writer, 0xA5, mPomPomLife);
    tequilaWriteNodeName(writer, 0xA6, mpPomPomColourRange);
    tequilaWriteNodeName(writer, 0xA7, mpPomPomSpawnPd);
}

inline cTequilaNode* cTequilaProcMesh::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpColourRange);
    nodes.add(mpColourRange2);
    nodes.add(mTileU.mpNode);
    nodes.add(mTileV.mpNode);
    nodes.add(mScrollU.mpNode);
    nodes.add(mScrollV.mpNode);
    nodes.add(mCylinderRadius.mpNode);
    nodes.add(mCylinderRadius2.mpNode);
    nodes.add(mCylinderLength.mpNode);
    nodes.add(mSphereLatitudeStart.mpNode);
    nodes.add(mSphereLatitudeEnd.mpNode);
    nodes.add(mSphereLongitudeStart.mpNode);
    nodes.add(mSphereLongitudeEnd.mpNode);
    nodes.add(mSphereRadiusTime.mpNode);
    return nodes.get(index);
}

inline void cTequilaProcMesh::removeReferenceTo(cTequilaNode* child) {
    if (mpColourRange == child) {
        mpColourRange = 0;
    }
    if (mpColourRange2 == child) {
        mpColourRange2 = 0;
    }
    if (mTileU.mpNode == child) {
        mTileU.mpNode = 0;
    }
    if (mTileV.mpNode == child) {
        mTileV.mpNode = 0;
    }
    if (mScrollU.mpNode == child) {
        mScrollU.mpNode = 0;
    }
    if (mScrollV.mpNode == child) {
        mScrollV.mpNode = 0;
    }
    if (mCylinderRadius.mpNode == child) {
        mCylinderRadius.mpNode = 0;
    }
    if (mCylinderRadius2.mpNode == child) {
        mCylinderRadius2.mpNode = 0;
    }
    if (mCylinderLength.mpNode == child) {
        mCylinderLength.mpNode = 0;
    }
    if (mSphereLatitudeStart.mpNode == child) {
        mSphereLatitudeStart.mpNode = 0;
    }
    if (mSphereLatitudeEnd.mpNode == child) {
        mSphereLatitudeEnd.mpNode = 0;
    }
    if (mSphereLongitudeStart.mpNode == child) {
        mSphereLongitudeStart.mpNode = 0;
    }
    if (mSphereLongitudeEnd.mpNode == child) {
        mSphereLongitudeEnd.mpNode = 0;
    }
    if (mSphereRadiusTime.mpNode == child) {
        mSphereRadiusTime.mpNode = 0;
    }
}

inline cTequilaNode* cTequilaFrameOfReference::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpInitial);
    nodes.add(mpDeath);
    nodes.add(mpMover);
    return nodes.get(index);
}

inline void cTequilaFrameOfReference::removeReferenceTo(cTequilaNode* child) {
    if (mpInitial == child) {
        mpInitial = 0;
    }
    if (mpDeath == child) {
        mpDeath = 0;
    }
    if (mpMover == child) {
        mpMover = 0;
    }
}

inline cTequilaNode* cTequilaMesh::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpImpactSpawnee);
    return nodes.get(index);
}

inline void cTequilaMesh::removeReferenceTo(cTequilaNode* child) {
    if (mpImpactSpawnee == child) {
        mpImpactSpawnee = 0;
    }
}

inline cTequilaNode* cTequilaFunction::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mParamA.mpNode);
    nodes.add(mParamB.mpNode);
    nodes.add(mParamC.mpNode);
    nodes.add(mParamD.mpNode);
    return nodes.get(index);
}

inline void cTequilaFunction::removeReferenceTo(cTequilaNode* child) {
    if (mParamA.mpNode == child) {
        mParamA.mpNode = 0;
    }
    if (mParamB.mpNode == child) {
        mParamB.mpNode = 0;
    }
    if (mParamC.mpNode == child) {
        mParamC.mpNode = 0;
    }
    if (mParamD.mpNode == child) {
        mParamD.mpNode = 0;
    }
}

inline cTequilaNode* cTequilaMover::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mGravityPC.mpNode);
    nodes.add(mMoverVelocityDamp.mpNode);
    nodes.add(mYaw.mpNode);
    nodes.add(mPitch.mpNode);
    nodes.add(mRoll.mpNode);
    nodes.add(mPosX.mpNode);
    nodes.add(mPosY.mpNode);
    nodes.add(mPosZ.mpNode);
    return nodes.get(index);
}

inline void cTequilaMover::removeReferenceTo(cTequilaNode* child) {
    if (mGravityPC.mpNode == child) {
        mGravityPC.mpNode = 0;
    }
    if (mMoverVelocityDamp.mpNode == child) {
        mMoverVelocityDamp.mpNode = 0;
    }
    if (mYaw.mpNode == child) {
        mYaw.mpNode = 0;
    }
    if (mPitch.mpNode == child) {
        mPitch.mpNode = 0;
    }
    if (mRoll.mpNode == child) {
        mRoll.mpNode = 0;
    }
    if (mPosX.mpNode == child) {
        mPosX.mpNode = 0;
    }
    if (mPosY.mpNode == child) {
        mPosY.mpNode = 0;
    }
    if (mPosZ.mpNode == child) {
        mPosZ.mpNode = 0;
    }
}

inline cTequilaNode* cTequilaTrail::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpColourRange);
    nodes.add(mpImpactSpawnee);
    nodes.add(mWiggleLength.mpNode);
    nodes.add(mYawLength.mpNode);
    return nodes.get(index);
}

inline void cTequilaTrail::removeReferenceTo(cTequilaNode* child) {
    if (mpColourRange == child) {
        mpColourRange = 0;
    }
    if (mpImpactSpawnee == child) {
        mpImpactSpawnee = 0;
    }
    if (mWiggleLength.mpNode == child) {
        mWiggleLength.mpNode = 0;
    }
    if (mYawLength.mpNode == child) {
        mYawLength.mpNode = 0;
    }
}

inline cTequilaNode* cTequilaPomPom::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mPomPomRadius.mpNode);
    nodes.add(mpPomPomColourRange);
    nodes.add(mpPomPomSpawnPd);
    nodes.add(mPomPomLen.mpNode);
    return nodes.get(index);
}

inline void cTequilaPomPom::removeReferenceTo(cTequilaNode* child) {
    if (mPomPomRadius.mpNode == child) {
        mPomPomRadius.mpNode = 0;
    }
    if (mPomPomLen.mpNode == child) {
        mPomPomLen.mpNode = 0;
    }
    mpPomPomSpawnPd->removeReferenceTo(child);
}

// the two directions swap (1 and 2 exchange places)
// a swap that loses y: z assigned to itself
inline void cTequilaShape::convertFromVersion1() {
    mfRandomSY = -mfRandomSZ;
    mfRandomSZ = mfRandomSZ;
    if (mRingAxis == 1) {
        mRingAxis = 2;
    } else if (mRingAxis == 2) {
        mRingAxis = 1;
    }
}

inline cTequilaNode* cTequilaShape::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mRadius.mpNode);
    nodes.add(mPosX.mpNode);
    nodes.add(mPosY.mpNode);
    nodes.add(mPosZ.mpNode);
    return nodes.get(index);
}

inline void cTequilaShape::removeReferenceTo(cTequilaNode* child) {
    if (mRadius.mpNode == child) {
        mRadius.mpNode = 0;
    }
    if (mPosX.mpNode == child) {
        mPosX.mpNode = 0;
    }
    if (mPosY.mpNode == child) {
        mPosY.mpNode = 0;
    }
    if (mPosZ.mpNode == child) {
        mPosZ.mpNode = 0;
    }
}

inline cTequilaNode* cTequilaTimeline::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    for (int i = 0; i < mCount; i++) {
        nodes.add(mEntries[i].mpNode);
    }
    return nodes.get(index);
}

inline void cTequilaTimeline::removeReferenceTo(cTequilaNode* child) {
    for (int i = 0; i < mCount; i++) {
        if (mEntries[i].mpNode == child) {
            mEntries[i].mpNode = 0;
        }
    }
}

// the key's colour as bytes while none of its channels is driven by a node (u8 channels, scale 2^8)
static inline void addColourKeyNodes(sTequilaNodeArray& nodes, const sTequilaColourKey& key) {
    sTequilaNodeArray* list = &nodes;
    list->add(key.mRed.mpNode);
    list->add(key.mGreen.mpNode);
    list->add(key.mBlue.mpNode);
    list->add(key.mAlpha.mpNode);
}

static inline void updateColourKey(sTequilaColourKey& key) {
    if (key.mRed.mpNode || key.mGreen.mpNode || key.mBlue.mpNode || key.mAlpha.mpNode) {
        key.mUsed = 0;
    } else {
        f32 channels[4];
        channels[0] = key.mRed.mfValue;
        channels[1] = key.mGreen.mfValue;
        channels[2] = key.mBlue.mfValue;
        channels[3] = key.mAlpha.mfValue;
        psPackU8x4(&key.mColour, channels);
        key.mUsed = 1;
    }
}

// the keys' colours, and the mode (1 one constant colour, 2 first and last key, 3 three keys) when no key is driven
inline void cTequilaColourRange::finishLoading() {
    updateColourKey(mKey0);
    updateColourKey(mKey1);
    updateColourKey(mKey2);
    mColourMode = 0;
    if (mKey0.mUsed && mKey1.mUsed && mKey2.mUsed) {
        if (mUseTransition == 0) {
            if (mUseEnd == 0) {
                mConstantColour = mKey0.mColour;
                mColourMode = 1;
            } else {
                mColourMode = 2;
            }
        } else {
            mColourMode = 3;
        }
    }
}

// the key's nodes, then the key's packed colour brought up to date
static inline void addColourKey(sTequilaNodeArray& nodes, sTequilaColourKey& key) {
    addColourKeyNodes(nodes, key);
    updateColourKey(key);
}

inline cTequilaNode* cTequilaColourRange::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    addColourKey(nodes, mKey0);
    addColourKey(nodes, mKey1);
    addColourKey(nodes, mKey2);
    return nodes.get(index);
}

inline void cTequilaColourRange::removeReferenceTo(cTequilaNode* child) {
    if (mKey0.mRed.mpNode == child) {
        mKey0.mRed.mpNode = 0;
    }
    if (mKey0.mGreen.mpNode == child) {
        mKey0.mGreen.mpNode = 0;
    }
    if (mKey0.mBlue.mpNode == child) {
        mKey0.mBlue.mpNode = 0;
    }
    if (mKey0.mAlpha.mpNode == child) {
        mKey0.mAlpha.mpNode = 0;
    }
    updateColourKey(mKey0);
    if (mKey1.mRed.mpNode == child) {
        mKey1.mRed.mpNode = 0;
    }
    if (mKey1.mGreen.mpNode == child) {
        mKey1.mGreen.mpNode = 0;
    }
    if (mKey1.mBlue.mpNode == child) {
        mKey1.mBlue.mpNode = 0;
    }
    if (mKey1.mAlpha.mpNode == child) {
        mKey1.mAlpha.mpNode = 0;
    }
    updateColourKey(mKey1);
    if (mKey2.mRed.mpNode == child) {
        mKey2.mRed.mpNode = 0;
    }
    if (mKey2.mGreen.mpNode == child) {
        mKey2.mGreen.mpNode = 0;
    }
    if (mKey2.mBlue.mpNode == child) {
        mKey2.mBlue.mpNode = 0;
    }
    if (mKey2.mAlpha.mpNode == child) {
        mKey2.mAlpha.mpNode = 0;
    }
    updateColourKey(mKey2);
}

inline cTequilaNode* cTequilaSelector::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpChildren[0]);
    nodes.add(mpChildren[1]);
    nodes.add(mpChildren[2]);
    nodes.add(mpChildren[3]);
    return nodes.get(index);
}

inline void cTequilaSelector::removeReferenceTo(cTequilaNode* child) {
    for (u32 i = 0; i < 4; i++) {
        if (mpChildren[i] == child) {
            mpChildren[i] = 0;
            mChildWeights[i] = 0;
        }
    }
}

// the two blocks at 0xB0 and 0xD0 swap places, the first turned round
inline void cTequilaEmitter::convertFromVersion1() {
    sTequilaParam saved = mInitialVelocityY;
    mInitialVelocityY = mInitialVelocityZ;
    mInitialVelocityY.mfValue = -mInitialVelocityY.mfValue;
    mInitialVelocityZ = saved;
}

inline u32 cTequilaEmitter::getDrawFlags() {
    if (mpParticleDescriptor == 0) {
        return 0;
    }
    mDrawFlags |= mpParticleDescriptor->getDrawFlags();
    return mDrawFlags;
}

inline cTequilaNode* cTequilaEmitter::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpParticleDescriptor);
    nodes.add(mpShape);
    nodes.add(mpMover);
    nodes.add(mEmitPerTurn.mpNode);
    nodes.add(mInitialVelocityX.mpNode);
    nodes.add(mInitialVelocityY.mpNode);
    nodes.add(mInitialVelocityZ.mpNode);
    nodes.add(mVelocityRandomness.mpNode);
    nodes.add(mTransmitVelocity.mpNode);
    nodes.add(mOutwardVelocity.mpNode);
    nodes.add(mTransmitFoRVelocity.mpNode);
    return nodes.get(index);
}

inline void cTequilaEmitter::removeReferenceTo(cTequilaNode* child) {
    if (mpParticleDescriptor == child) {
        mpParticleDescriptor = 0;
    }
    if (mpShape == child) {
        mpShape = 0;
    }
    if (mpMover == child) {
        mpMover = 0;
    }
    if (mEmitPerTurn.mpNode == child) {
        mEmitPerTurn.mpNode = 0;
    }
    if (mInitialVelocityX.mpNode == child) {
        mInitialVelocityX.mpNode = 0;
    }
    if (mInitialVelocityY.mpNode == child) {
        mInitialVelocityY.mpNode = 0;
    }
    if (mInitialVelocityZ.mpNode == child) {
        mInitialVelocityZ.mpNode = 0;
    }
    if (mVelocityRandomness.mpNode == child) {
        mVelocityRandomness.mpNode = 0;
    }
    if (mTransmitVelocity.mpNode == child) {
        mTransmitVelocity.mpNode = 0;
    }
    if (mOutwardVelocity.mpNode == child) {
        mOutwardVelocity.mpNode = 0;
    }
    if (mTransmitFoRVelocity.mpNode == child) {
        mTransmitFoRVelocity.mpNode = 0;
    }
}

inline void cTequilaSimpleSprite::convertFromVersion1() {
    if (mAxisAligned == 2) {
        mAxisAligned = 1;
    } else if (mAxisAligned == 1) {
        mAxisAligned = 2;
    }
}

inline cTequilaNode* cTequilaSimpleSprite::getReferencedNode(int index) {
    sTequilaNodeArray nodes;
    nodes.add(mpModifier);
    nodes.add(mpColourRange);
    nodes.add(mRadius.mpNode);
    nodes.add(mRotation.mpNode);
    if (mpXImpulse) {
        nodes.add(mpXImpulse->mpNode);
    }
    if (mpYImpulse) {
        nodes.add(mpYImpulse->mpNode);
    }
    return nodes.get(index);
}

inline void cTequilaSimpleSprite::removeReferenceTo(cTequilaNode* child) {
    if (mpModifier == child) {
        mpModifier = 0;
    }
    if (mpColourRange == child) {
        mpColourRange = 0;
    }
    if (mRadius.mpNode == child) {
        mRadius.mpNode = 0;
    }
    if (mRotation.mpNode == child) {
        mRotation.mpNode = 0;
    }
    if (mpXImpulse && mpXImpulse->mpNode == child) {
        mpXImpulse->mpNode = 0;
    }
    if (mpYImpulse && mpYImpulse->mpNode == child) {
        mpYImpulse->mpNode = 0;
    }
}

// the unit's static initialiser
sVector4 sZeroVec4Particles(0.0f, 0.0f, 0.0f, 0.0f);
