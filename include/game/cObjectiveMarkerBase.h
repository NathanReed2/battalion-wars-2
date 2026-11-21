// The shared settings of objective markers.
#ifndef GAME_COBJECTIVEMARKERBASE_H
#define GAME_COBJECTIVEMARKERBASE_H

#include "game/cBase.h"
#include "game/sU8Color.h"
#include "game/cObjectCreateArgs.h"

class cTequilaEffect;
class cNodeHierarchy;
class cTypeList;

class cObjectiveMarkerBase : public cBase {
public:
    REFLECT_DECLARE(cObjectiveMarkerBase)
    virtual ~cObjectiveMarkerBase();

    cObjectiveMarkerBase() {
        mStartEffect = 0;
        mRunningEffect = 0;
        mEndEffect = 0;
        mModel = 0;
        mRadarColour.r = 255;
        mRadarColour.g = 255;
        mRadarColour.b = 255;
        mRadarColour.a = 255;
        mRunningEffectStartTime = 2.0f;
    }
    virtual void onLevelLoaded();                                          // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;

  cTequilaEffect* mStartEffect;            // plays when the marker is shown
  cTequilaEffect* mRunningEffect;          // plays from mRunningEffectStartTime on
  cTequilaEffect* mEndEffect;              // plays when the marker is hidden
  cNodeHierarchy* mModel;
  sU8Color mRadarColour;                   // the marker's radar colour
  f32 mRunningEffectStartTime;             // seconds after the marker is shown
};

#endif
