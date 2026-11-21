// Reflected class.
// The three phases (attack, sustain, release) of an advanced weapon's power envelope; the phases are cPhase objects.
#ifndef GAME_CATTACKSUSTAINRELEASEENVELOPE_H
#define GAME_CATTACKSUSTAINRELEASEENVELOPE_H

#include "game/cEntity.h"
#include "game/cObjectCreateArgs.h"
#include "game/cTypeList.h"

class cPhase;

class cAttackSustainReleaseEnvelope : public cEntity {
public:
    REFLECT_DECLARE(cAttackSustainReleaseEnvelope)
    static cTypeList sBaseTypes;

    cAttackSustainReleaseEnvelope();
    virtual ~cAttackSustainReleaseEnvelope();
    cPhase* getPhase(u32 index);                                    // 0 beyond 2

    static cReflect* create(const cObjectCreateArgs* args);
    static int getPool();
    static void endCreate();

  cPhase* mPhases[3];                                  // reflected "mPhases", 3 elements of type cPhase
};

#endif
