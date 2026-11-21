// The handle to a running effect (cHandleBase): construction and destruction, and the setters that write the position, the
// rotation and the intensity into the effect's frame.
#include "game/cHandleBase.h"
#include "game/sTequilaFrame.h"
#include "game/sVector4.h"
#include "game/kuju_ps.h"
#include "game/cParticleInterface.h"
#include "game/tequilaDelete.h"

extern cParticleInterface* gParticleInterface;      // the particle interface

cHandleBase::cHandleBase() {
    mpEffect = 0;
    mpNext = 0;
    effectHandlePushOnList(this);
}

cHandleBase::~cHandleBase() {
    effectHandleRemoveFromList(this);
}

extern "C" {

void handleBaseRemoveFromList(cHandleBase* handle) {
    effectHandleRemoveFromList(handle);
}

void effectHandleSetFrame(cHandleBase* handle, void* effect) {
    handle->mpEffect = (sTequilaFrame*)effect;
}

void effectHandleClearFrame(cHandleBase* handle) {
    handle->mpEffect = 0;
}

// the motion's copies
static inline void motionStart(sTequilaMotion* motion, sVector4* position) {
    psCopyVec4Twice(motion->mRender, motion->mPrevious, position);
}

static inline void motionKeep(sTequilaMotion* motion, const sVector4* translation) {
    psCopyVec4(motion->mPrevious, translation);
}

// position is not const (as rows below): it is reloaded for the translation
void effectHandleSetPosition(cHandleBase* handle, sVector4* position) {
    sTequilaFrame* frame = handle->mpEffect;
    if (frame) {
        if (frame->mMotion.mPrevious[2] == 10000.0f) {
            motionStart(&frame->mMotion, position);
            psCopyVec4(&frame->mTranslation, position);
            if (frame->mTimeStamp != -1.0f) {
                frame->mTimeStamp = gParticleInterface->getTime();
            }
        } else {
            motionKeep(&frame->mMotion, &frame->mTranslation);
            psCopyVec4(&frame->mTranslation, position);
            if (frame->mTimeStamp != -1.0f) {
                frame->mTimeStamp = gParticleInterface->getTime();
            }
        }
    }
}

// rows is not const: each row is loaded after the previous row's stores
void effectHandleSetRotationRows(cHandleBase* handle, sVector4* rows) {
    sTequilaFrame* frame = handle->mpEffect;
    if (frame) {
        psCopyVec4HiFirst(&frame->mRow[0], &rows[0]);
        psCopyVec4HiFirst(&frame->mRow[1], &rows[1]);
        psCopyVec4HiFirst(&frame->mRow[2], &rows[2]);
        frame->mRotationSet = 1;
    }
}

// rows is not const: each float is loaded after the store before it
void effectHandleSetRotationRowsTransposed(cHandleBase* handle, sVector4* rows) {
    sTequilaFrame* frame = handle->mpEffect;
    if (frame) {
        frame->mRow[0].x = rows[0].x;
        frame->mRow[0].y = rows[1].x;
        frame->mRow[0].z = rows[2].x;
        frame->mRow[1].x = rows[0].y;
        frame->mRow[1].y = rows[1].y;
        frame->mRow[1].z = rows[2].y;
        frame->mRow[2].x = rows[0].z;
        frame->mRow[2].y = rows[1].z;
        frame->mRow[2].z = rows[2].z;
        frame->mRotationSet = 1;
    }
}

}

int cHandleBase::isActive() const {
    return mpEffect != 0;
}

extern "C" {

void effectHandleSetTimeStamp(cHandleBase* handle, f32 value) {
    sTequilaFrame* frame = handle->mpEffect;
    if (frame) {
        frame->mTimeStamp = value;
    }
}

void effectHandleSetFrameFlags(cHandleBase* handle, int value) {
    sTequilaFrame* frame = handle->mpEffect;
    if (frame) {
        frame->mFlags = value;
    }
}

}

// the channel number travels in a pointer-typed member of the callers (cImpactTableTaggedEffectBase::mExternalChannel)
void cHandleBase::setIntensity(const void* channel, f32 value) {
    sTequilaFrame* frame = mpEffect;
    if (frame) {
        frame->mIntensity[(unsigned long)channel] = value;
    }
}

// the base interface hands the request on to its timed variant
void* cParticleInterface::allocDynamic(u32 size) {
    return alloc(size);
}

static sVector4 sZero4(0.0f, 0.0f, 0.0f, 0.0f);     // set by the unit's static initialiser
