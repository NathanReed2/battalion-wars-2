// Reflected class (cDestroyableObject). A cover position of a destroyable
// object (sDestroyBase::mCoverPointBase holds four).
#ifndef GAME_CCOVERPOINTBASE_H
#define GAME_CCOVERPOINTBASE_H

#include "game/cBase.h"

struct cObjectCreateArgs;

class cTypeList;
class cCoverPointBase : public cBase {
public:
    REFLECT_DECLARE(cCoverPointBase)

    cCoverPointBase();                                              // inlined into create

    static cReflect* create(const cObjectCreateArgs*);
    static int getPool();
    static void endCreate();

    static cTypeList sBaseTypes;                    // no base types

  s32 mTagIndex;                       // eCoverTagList; 0 in the constructor; signed: compares two with cmpw
  f32 mArcOfFire;                      // pi/4; replaces it by cos(it * pi/180) when mTagIndex != 0
  f32 mArcOfProtection;                // pi/2; replaces it by cos(it * pi/180) when mTagIndex != 0
  f32 mFlankingRadius;
  u8 mbDistanceOnly;                           // nonzero: measure the distance only
  u32 mHighCover;                      // eHighLow; 0
};

#endif
