// A look area of the player's controller (four of them in cPlayerController): the screen edges,
// upper and lower, the look input scrolls past.
#ifndef GAME_CREVCONSCROLLREGIONBASE_H
#define GAME_CREVCONSCROLLREGIONBASE_H

#include "game/cBase.h"

class cTypeList;
struct cObjectCreateArgs;

class cRevConScrollRegionBase : public cBase {
public:
    REFLECT_DECLARE(cRevConScrollRegionBase)

    cRevConScrollRegionBase();
    virtual ~cRevConScrollRegionBase();
    virtual void onLevelLoaded();                                         // empty

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();                                       // empty

    static cTypeList sBaseTypes;

  f32 mLookAreaUpperTop;
  f32 mLookAreaUpperBottom;
  f32 mLookAreaUpperLeft;
  f32 mLookAreaUpperRight;
  f32 mLookAreaLowerLeft;
  f32 mLookAreaLowerRight;
  f32 mLookAreaLowerTop;
  f32 mLookAreaLowerBottom;
};

#endif
