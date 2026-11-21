// One phase (attack, sustain or release) of an advanced weapon's power envelope: how long it lasts and its level.
#ifndef GAME_CPHASE_H
#define GAME_CPHASE_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

// ePhase
enum {
    PHASE_ATTACK = 0,
    PHASE_SUSTAIN = 1,
    PHASE_RELEASE = 2,
};

class cPhase : public cEntity {
public:
    REFLECT_DECLARE(cPhase)
    static cTypeList sBaseTypes;

    cPhase();
    virtual ~cPhase();
    f32 getTime();
    f32 getLevel(f32 time);                                         // the level at a time since the phase began

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  s32 mPhase;                                          // ePhase; 3 at the constructor
  f32 mTime;                                           // the phase's length
  f32 mValue;                                          // its level
};

#endif
