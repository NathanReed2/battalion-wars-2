// The camera data of a unit (a secondary base of cUnit).
// Each override returns a member of the type data (cSurfaceVehicleBase's mCamPos, mCamLookPos, mCamPos2, mCamLookPos2,
// the focus offset and mPivotOffset); the multiplayer copies are used when two local views run.
#ifndef GAME_CUNITPARTB4_H
#define GAME_CUNITPARTB4_H

#include "game/gtypes.h"

struct sVector4Copy;

class cUnitPartB4 {
public:
    virtual sVector4Copy* getCamPos() = 0;
    virtual sVector4Copy* getCamLookPos() = 0;
    virtual sVector4Copy* getCamPos2() = 0;
    virtual sVector4Copy* getCamLookPos2() = 0;
    virtual sVector4Copy* getCamFocusOffset() const = 0;      // the type data's focus offset
    virtual sVector4Copy* getPivotOffset() = 0;
};

#endif
