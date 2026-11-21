#ifndef GAME_SRADIOID_H
#define GAME_SRADIOID_H

#include "game/gtypes.h"
#include "game/cObjectId.h"

extern s32 gNoObject[2];                // word 0 is the id of no object (cProbeHit.h)

// An object id as the radio code holds it. The default is the id of no object; the copy is member by member.
// Compared as a signed int.
// Not in cObjectId: a constructor there breaks the brace initialiser of scriptBindings.cpp (sOutOfBoundsSpeaker).
struct sRadioId : public cObjectId {
    sRadioId() { mValue = gNoObject[0]; }
    sRadioId& operator=(const sRadioId& other) {
        mValue = other.mValue;
        return *this;
    }
};

#endif
