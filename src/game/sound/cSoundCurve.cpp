// cSoundCurve: a curve of up to 10 points that the sound code reads (soundCurveEvaluate); and its static initialiser.
#include "game/cSoundCurve.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/cSVectorXZPropertyDef.h"

REFLECT_REGISTER_PROPERTY(cSoundCurve)
REFLECT_SAVE(cSoundCurve)
REFLECT_CREATE(cSoundCurve)
REFLECT_ISKINDOF(cSoundCurve, cBase)
REFLECT_RESOLVE(cSoundCurve, cBase)

REFLECT_GET_CLASS(cSoundCurve)
REFLECT_PROPERTIES(cSoundCurve, cBase)

cSoundCurve::cSoundCurve() {
    mCount = 0;
    for (int i = 0; i < 10; i++) {
        mCurve[i].x = 0.0f;
        mCurve[i].z = 0.0f;
    }
}

int cSoundCurve::getPool() {
    return 0;
}

void cSoundCurve::endCreate() {
}

// The last point is the first one after the first whose input is 0 (the curve is open-ended: unused points stay 0).
void cSoundCurve::onLevelLoaded() {
    int found = 0;
    if (0.0f == mCurve[0].x && 0.0f == mCurve[1].x) {
        return;
    }
    u32 i = 0;
    for (; i < 10 && !found; i++) {
        if (i != 0 && 0.0f == mCurve[i].x) {
            found = 1;
        }
    }
    mCount = i - 1;
}

extern "C" f32 soundCurveEvaluate(cSoundCurve* curve, f32 input) {
    int count = curve->mCount;
    if (count == 0) {
        return 1.0f;
    }
    if (input <= curve->mCurve[0].x) {
        return curve->mCurve[0].z;
    }
    for (u32 i = 1; i < count; i++) {
        if (input <= curve->mCurve[i].x) {
            sVectorXZ* point = &curve->mCurve[i];
            if (point[-1].x == point[0].x) {
                return point[0].z;
            }
            if (input == point[-1].x) {
                return point[-1].z;
            }
            if (input == point[0].x) {
                return point[0].z;
            }
            return point[-1].z + (point[0].z - point[-1].z) * ((input - point[-1].x) / (point[0].x - point[-1].x));
        }
    }
    sVectorXZ* end = &curve->mCurve[count];
    if (input >= end[-1].x) {
        return end[-1].z;
    }
    return 0.0f;
}

cSoundCurve::~cSoundCurve() {
}

REFLECT_STATICS(cSoundCurve, cBase, cSoundCurve::create, cTypeLink(0))

REFLECT_REGISTRAR(cSoundCurveRegistrar, sSoundCurveProperties)

inline cSoundCurveRegistrar::cSoundCurveRegistrar() {
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cSoundCurve, "sVectorXZ", mCurve, 10, sizeof(sVectorXZ));
}
