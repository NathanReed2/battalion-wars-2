#ifndef GAME_CSOUNDCURVE_H
#define GAME_CSOUNDCURVE_H

#include "game/cBase.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"
#include "game/sVectorXZ.h"

// A piecewise-linear curve of up to 10 points: x is the input, z the value.
class cSoundCurve : public cBase {
public:
    REFLECT_DECLARE(cSoundCurve)
    cSoundCurve();
    virtual ~cSoundCurve();
    virtual void onLevelLoaded();                                          // counts the points into mCount
    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();
    static cTypeList sBaseTypes;

  sVectorXZ mCurve[10];
  int mCount;                                           // number of points; 0 = no curve
};

extern "C" f32 soundCurveEvaluate(cSoundCurve* curve, f32 input);

#endif
