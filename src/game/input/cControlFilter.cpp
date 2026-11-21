// Controller input filters: a sample smoother with its three weight kernels, and the operation chain that turns an input reading
// into a control's value.
#include "game/cSmoothingFilter.h"
#include "game/cControlFilter.h"
#include "game/net/libc.h"
#include "game/scalar_ops.h"
#include "game/cHardwarePad.h"

struct sKernelSpec {
    u32 mTaps;
    f32 mWidth;
};

// {taps, width}: taps are capped at 32; the peak tap is (taps - 1) / width
static sKernelSpec sKernelSpecs[3] = {{16, 50.0f}, {16, 50.0f}, {16, 50.0f}};
static f32 sKernelWeights[3][32];
static u8 sKernelsBuilt;

cSmoothingFilter::cSmoothingFilter() : mbEnabled(1) {
    reset();
    buildKernels();
}

void cSmoothingFilter::reset() {
    memset(mSamples, 0, sizeof(mSamples));
    mOutput = 0.0f;
}

void cSmoothingFilter::buildKernels() {
    if (sKernelsBuilt) {
        return;
    }
    for (u32 t = 0; t < 3; t++) {
        u32 taps = sKernelSpecs[t].mTaps < 32 ? sKernelSpecs[t].mTaps : 32;
        f32 step = 1.0f / ((f32)taps / 2.0f);
        f32 peak = (f32)(taps - 1) * (1.0f / sKernelSpecs[t].mWidth);
        f32 rightStep = step / (f32)(taps - (u32)peak - 1);   // decrement of the ramp right of the peak
        f32 leftStep = step / peak;                           // decrement of the ramp left of the peak
        f32* weights = sKernelWeights[t];
        memset(weights, 0, sizeof(sKernelWeights[t]));
        f32 w = step;
        u32 k = (u32)peak;
        f32* p = weights + k;
        // ramp down from the peak to the last tap, then ramp down from the peak to tap 0
        for (int i = k; i < taps; i++) {
            *p++ = w;
            w -= rightStep;
        }
        w = step - leftStep;
        int j = (int)(peak - 1.0f);
        f32* q = weights + j;
        while (j >= 0) {
            *q-- = w;
            j--;
            w -= leftStep;
        }
    }
    sKernelsBuilt = 1;
}

cControlFilter::cControlFilter() {
}

cControlFilter::~cControlFilter() {
}

void cControlFilter::begin(void* controller, sControlSlot* slot, int input) {
    mpController = controller;
    mpSlot = slot;
    mbRequireRelease = 0;
    mLow = 0.0f;
    mHigh = 100.0f;
    mValue = padReadInput(controller, input);
}

void cControlFilter::end() {
    if (mValue > 0.0f) {
        mpSlot->mFlags |= sControlSlot::WAS_DOWN;
    } else {
        mpSlot->mFlags &= (u8)~sControlSlot::WAS_DOWN;
    }
    mpController = 0;
    mpSlot = 0;
}

f32 cControlFilter::normalised() {
    f32 x = 0.01f * mValue;
    if (x <= 0.0f) {
        x = 0.0f;
        mpSlot->mFlags &= (u8)~sControlSlot::HELD_OFF;
    } else if (mpSlot->mFlags & sControlSlot::HELD_OFF) {
        mpSlot->mFlags |= sControlSlot::HELD_OFF;       // sets the bit it just tested
        x = 0.0f;
    }
    if (mbRequireRelease && (mpSlot->mFlags & sControlSlot::WAS_DOWN)) {
        x = 0.0f;
    }
    return x;
}

// the unary operations flag the slot when the value differs from its last output
inline void cControlFilter::markChanged(f32 x) {
    if (mpSlot->mOutput == x) {
        mpSlot->mFlags &= (u8)~sControlSlot::CHANGED;
    } else {
        mpSlot->mFlags |= sControlSlot::CHANGED;
    }
}

// x as a percentage of range, clamped to 0 .. 100
static inline f32 percentOf(f32 x, f32 range) {
    x /= range;
    x *= 100.0f;
    return clampInPlace(x, 0.0f, 100.0f);
}

void cControlFilter::toAmount() {
    f32 x = normalised();
    markChanged(x);
    mpSlot->mOutput = x;
}

void cControlFilter::toInverseAmount() {
    f32 x = 1.0f - normalised();
    markChanged(x);
    mpSlot->mOutput = x;
}

void cControlFilter::toSquare() {
    f32 x = normalised();
    markChanged(x);
    mpSlot->mOutput = x * x;
    mpSlot->mOutput = clampInPlace(mpSlot->mOutput, 0.0f, 1.0f);
}

void cControlFilter::toCube() {
    f32 x = normalised();
    markChanged(x);
    mpSlot->mOutput = x * x * x;
    mpSlot->mOutput = clampInPlace(mpSlot->mOutput, 0.0f, 1.0f);
}

void cControlFilter::toInverseSquare() {
    f32 x = 1.0f - normalised();
    markChanged(x);
    mpSlot->mOutput = x * x;
    mpSlot->mOutput = clampInPlace(mpSlot->mOutput, 0.0f, 1.0f);
}

void cControlFilter::maxIfInputAbove(int input) {
    if (padReadInput(mpController, input) > 50.0f) {
        mValue = mHigh;
    }
}

void cControlFilter::setIfInputZero(int input, f32 value) {
    if (padReadInput(mpController, input) <= 0.0f) {
        mValue = value;
    }
}

void cControlFilter::setOneIfInputBelow(int input) {
    if (padReadInput(mpController, input) < 50.0f) {
        mValue = 1.0f;       // 1.0, not mLow
    }
}

void cControlFilter::setIfInputAbove(int input, f32 value) {
    if (padReadInput(mpController, input) > 0.0f) {
        mValue = value;
    }
}

void cControlFilter::average(int input) {
    mValue = 0.5f * (mValue + padReadInput(mpController, input));
}

void cControlFilter::takeMax(int input) {
    f32 other = padReadInput(mpController, input);
    f32 value = mValue;
    f32 diff = value - other;
    mValue = (diff >= 0.0f) ? value : other;
}

void cControlFilter::takeMin(int input) {
    f32 other = padReadInput(mpController, input);
    f32 value = mValue;
    f32 diff = other - value;
    mValue = (diff >= 0.0f) ? value : other;
}

void cControlFilter::multiply(int input) {
    mValue *= 0.01f * padReadInput(mpController, input);
}

void cControlFilter::multiplyInverse(int input) {
    mValue *= 0.01f * (100.0f - padReadInput(mpController, input));
}

void cControlFilter::setRange(f32 low, f32 high) {
    f32 value = mValue;
    mLow = low;
    mHigh = high;
    if (value < mLow || value > mHigh) {
        mValue = 0.0f;
    }
}

// the value as a percentage of low .. high
void cControlFilter::rescale(f32 low, f32 high) {
    mValue = percentOf(mValue - low, high - low);
}

void cControlFilter::requireRelease() {
    mbRequireRelease = 1;
}

cControlFilter gControlFilter;
